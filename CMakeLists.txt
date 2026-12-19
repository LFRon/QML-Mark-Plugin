cmake_minimum_required(VERSION 3.16)

# Qt Creator 的 vcpkg 自动配置会把 ANDROID_NDK_HOME 原样写进生成的 toolchain 文件，
# 反斜杠路径会被 CMake 当成非法转义而报错。改由本文件自己引入 vcpkg。
set(QT_CREATOR_SKIP_VCPKG_SETUP ON CACHE BOOL "" FORCE)

# Android 判定必须在 project() 之前完成：那时 NDK toolchain 还没加载，ANDROID 与
# CMAKE_SYSTEM_PROCESSOR 都还是宿主机信息，只能看 -DANDROID_ABI 与工具链文件名。
set(_markqml_building_android FALSE)
if(ANDROID OR DEFINED ANDROID_ABI OR CMAKE_TOOLCHAIN_FILE MATCHES "[Aa]ndroid")
    set(_markqml_building_android TRUE)
endif()

# Android 的 vcpkg 三元组无法自动推导（会回退到宿主机 x64-windows），必须显式指定。
if(_markqml_building_android AND NOT VCPKG_TARGET_TRIPLET)
    if(ANDROID_ABI STREQUAL "arm64-v8a")
        set(_markqml_android_triplet "arm64-android")
    elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
        set(_markqml_android_triplet "arm-neon-android")
    elseif(ANDROID_ABI STREQUAL "x86")
        set(_markqml_android_triplet "x86-android")
    elseif(ANDROID_ABI STREQUAL "x86_64")
        set(_markqml_android_triplet "x64-android")
    else()
        message(FATAL_ERROR
            "MarkQml: unsupported ANDROID_ABI='${ANDROID_ABI}'; set VCPKG_TARGET_TRIPLET explicitly")
    endif()
    set(VCPKG_TARGET_TRIPLET "${_markqml_android_triplet}" CACHE STRING "vcpkg target triplet" FORCE)
endif()

# 依赖选择：cmark-gfm 用上游 port 还是仓库内的 CJK fork（两者互斥，安装的是同名包），
# 以及是否启用原生数学渲染。选择结果通过 vcpkg manifest feature 传给 vcpkg。
option(MARKQML_USE_CMARK_CJK "Use the CJK-friendly cmark-gfm fork (overlay port) instead of upstream" ON)
# 数学后端由 jkqtplotter overlay port 构建：桌面用本机 Qt，Android 用 Android Qt。
option(MARKQML_ENABLE_MATH "Native math rendering via JKQTMathText" ON)
# 旧版本 Android 构建强制关闭数学渲染，缓存里会留下 OFF；对已有构建目录做一次性迁移。
if(_markqml_building_android AND NOT MARKQML_MATH_ANDROID_MIGRATED)
    if(NOT MARKQML_ENABLE_MATH)
        set(MARKQML_ENABLE_MATH ON CACHE BOOL "Native math rendering via JKQTMathText" FORCE)
    endif()
    set(MARKQML_MATH_ANDROID_MIGRATED ON CACHE INTERNAL "Android math default migration")
endif()
if(MARKQML_USE_CMARK_CJK)
    set(_markqml_manifest_features cmark-cjk)
else()
    set(_markqml_manifest_features cmark)
endif()
if(MARKQML_ENABLE_MATH)
    list(APPEND _markqml_manifest_features math)
endif()
# 以 option 为准：切换 option 后重新配置即可生效，不需要清缓存。
set(VCPKG_MANIFEST_FEATURES "${_markqml_manifest_features}"
    CACHE STRING "vcpkg manifest features selected by MarkQml" FORCE)

# vcpkg 路径因机器而异：已由 toolchain 启用时直接复用，否则只在文件实际存在时引入；
# 都找不到就交给系统 find_package 解析依赖。Qt 自带实例排在最前：VS 的 vcvars64.bat
# 会把 VCPKG_ROOT 覆盖成 VS 捆绑的 vcpkg，而那份实例要求 manifest 带 baseline。
if(NOT VCPKG_TOOLCHAIN)
    set(_markqml_vcpkg_toolchain "")
    foreach(_candidate
        "C:/Qt/Tools/vcpkg/scripts/buildsystems/vcpkg.cmake"
        "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        "C:/vcpkg/scripts/buildsystems/vcpkg.cmake"
        "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake"
        "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/vcpkg/scripts/buildsystems/vcpkg.cmake")
        if(EXISTS "${_candidate}")
            set(_markqml_vcpkg_toolchain "${_candidate}")
            break()
        endif()
    endforeach()
endif()

# vcpkg 的 port 构建读不到父工程的 CMake 变量，也不继承自定义环境变量（实测被清空），
# 唯一可靠通道是 overlay triplet。这里把 kit 传入的 Qt 前缀写进构建目录的 triplet：
# 叠加在对应平台的内置三元组之上，port 里用 ${LOCAL_QT_PREFIX} 取。换机器 / 换 Qt 只改 kit。
# Android 同样需要：jkqtplotter 用 Android Qt 前缀交叉编译。
# 旧缓存里由宿主构建生成的 overlay triplet 要清掉，避免被宿主的 x64-windows 三元组遮蔽。
if(_markqml_building_android AND VCPKG_OVERLAY_TRIPLETS MATCHES "/vcpkg-triplets$")
    unset(VCPKG_OVERLAY_TRIPLETS CACHE)
endif()

if(NOT VCPKG_OVERLAY_TRIPLETS
   AND NOT _markqml_vcpkg_toolchain STREQUAL "")
    set(_markqml_qt_prefix "")
    foreach(_candidate_prefix IN LISTS CMAKE_PREFIX_PATH)
        file(TO_CMAKE_PATH "${_candidate_prefix}" _candidate_prefix)
        if(EXISTS "${_candidate_prefix}/lib/cmake/Qt6/Qt6Config.cmake")
            set(_markqml_qt_prefix "${_candidate_prefix}")
            break()
        endif()
    endforeach()

    # 三元组名：显式指定优先，否则按平台 / 架构推导（与 vcpkg 内置命名一致）
    if(VCPKG_TARGET_TRIPLET)
        set(_markqml_triplet_name "${VCPKG_TARGET_TRIPLET}")
    elseif(APPLE)
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64)")
            set(_markqml_triplet_name "arm64-osx")
        else()
            set(_markqml_triplet_name "x64-osx")
        endif()
    elseif(WIN32)
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM64|arm64)")
            set(_markqml_triplet_name "arm64-windows")
        else()
            set(_markqml_triplet_name "x64-windows")
        endif()
    else()
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)")
            set(_markqml_triplet_name "arm64-linux")
        else()
            set(_markqml_triplet_name "x64-linux")
        endif()
    endif()

    get_filename_component(_markqml_vcpkg_root "${_markqml_vcpkg_toolchain}" DIRECTORY)
    get_filename_component(_markqml_vcpkg_root "${_markqml_vcpkg_root}" DIRECTORY)
    get_filename_component(_markqml_vcpkg_root "${_markqml_vcpkg_root}" DIRECTORY)

    if(NOT _markqml_qt_prefix STREQUAL ""
       AND EXISTS "${_markqml_vcpkg_root}/triplets/${_markqml_triplet_name}.cmake")
        set(_markqml_triplet_dir "${CMAKE_BINARY_DIR}/vcpkg-triplets")
        file(WRITE "${_markqml_triplet_dir}/${_markqml_triplet_name}.cmake"
"# 由 MarkQml 的 CMakeLists 生成：叠加本机 Qt 前缀，其余沿用该 vcpkg 实例的三元组定义。
include(\"${_markqml_vcpkg_root}/triplets/${_markqml_triplet_name}.cmake\")
set(LOCAL_QT_PREFIX \"${_markqml_qt_prefix}\")
")
        set(VCPKG_OVERLAY_TRIPLETS "${_markqml_triplet_dir}"
            CACHE STRING "vcpkg overlay triplets generated by MarkQml" FORCE)
    else()
        message(STATUS "MarkQml: overlay triplet not generated "
            "(qt prefix='${_markqml_qt_prefix}', triplet='${_markqml_triplet_name}'); "
            "vcpkg ports will use their built-in Qt prefix fallback")
    endif()
endif()

if(NOT VCPKG_TOOLCHAIN)
    if(NOT _markqml_vcpkg_toolchain STREQUAL "")
        message(STATUS "MarkQml: using vcpkg toolchain at ${_markqml_vcpkg_toolchain}")
        include("${_markqml_vcpkg_toolchain}")
    else()
        message(STATUS "MarkQml: vcpkg toolchain not found; relying on system packages")
    endif()
endif()

project(MarkQml VERSION 2.0.0 LANGUAGES CXX)

# NDK 工具链把 find_package 限制在 CMAKE_FIND_ROOT_PATH 内。Qt Creator 会传这个变量，
# 命令行/构建档案不会；补上 kit 的 Qt 前缀，保证独立 configure 也能找到 Qt6。
if(_markqml_building_android)
    foreach(_candidate_prefix IN LISTS CMAKE_PREFIX_PATH)
        file(TO_CMAKE_PATH "${_candidate_prefix}" _candidate_prefix)
        if(EXISTS "${_candidate_prefix}/lib/cmake/Qt6/Qt6Config.cmake")
            list(APPEND CMAKE_FIND_ROOT_PATH "${_candidate_prefix}")
        endif()
    endforeach()
endif()

find_package(Qt6 REQUIRED COMPONENTS Quick)

# Optional native math renderer: JKQTMathText, provided by the jkqtplotter port
# (vcpkg-ports/jkqtplotter) which is built against the local Qt installation.
set(RENDERMARK_ENABLE_MATH_TEXT OFF)
if(MARKQML_ENABLE_MATH)
    find_package(JKQTMathText6 CONFIG QUIET)
endif()
if(TARGET JKQTPlotter::JKQTMathText)
    set(RENDERMARK_ENABLE_MATH_TEXT ON)
    message(STATUS "RenderMark: JKQTMathText enabled")
else()
    message(STATUS "RenderMark: JKQTMathText not found; math formulas will use the text fallback")
endif()

# cmark-gfm 优先使用 CONFIG 包（vcpkg 或发行版提供）。启用 MARKQML_USE_CMARK_CJK 时，
# 仓库内的 overlay port 会把 CJK fork 以同名的 cmark-gfm 包安装，这里无需区分实现来源。
# GNU/Linux 上若只安装了源码构建或发行版开发包（旧导出文件名不叫 *Config.cmake，或
# 没有 CMake 包），回退到 pkg-config / find_path + find_library，生成同名 IMPORTED 目标，
# 让 GCC / Clang 无需 vcpkg 也能直接构建。
set(CMARK_GFM_ROOT "" CACHE PATH "Optional cmark-gfm install prefix used by the GNU/Linux fallback")
find_package(cmark-gfm CONFIG QUIET)
find_package(cmark-gfm-extensions CONFIG QUIET)
if(NOT TARGET libcmark-gfm OR NOT TARGET libcmark-gfm-extensions)
    if(WIN32)
        message(FATAL_ERROR
            "cmark-gfm CMake package not found. Install it with vcpkg "
            "(MARKQML_USE_CMARK_CJK selects the in-repo overlay port).")
    endif()

    set(_cmark_gfm_hints "")
    if(CMARK_GFM_ROOT)
        list(APPEND _cmark_gfm_hints "${CMARK_GFM_ROOT}")
    endif()
    # Debian/Ubuntu multiarch layouts place libraries in lib/<arch>-linux-gnu;
    # CMake normally searches them implicitly, but list them explicitly so a
    # custom CMARK_GFM_ROOT or a minimal toolchain behaves the same way.
    set(_cmark_gfm_lib_suffixes lib lib64)
    if(CMAKE_LIBRARY_ARCHITECTURE)
        list(PREPEND _cmark_gfm_lib_suffixes "lib/${CMAKE_LIBRARY_ARCHITECTURE}")
    endif()
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(CMARK_GFM QUIET libcmark-gfm)
        pkg_check_modules(CMARK_GFM_EXTENSIONS QUIET libcmark-gfm-extensions)
    endif()

    if(NOT TARGET libcmark-gfm)
        find_path(CMARK_GFM_INCLUDE_DIR
            NAMES cmark-gfm.h
            HINTS ${_cmark_gfm_hints} ${CMARK_GFM_INCLUDE_DIRS}
            PATH_SUFFIXES include)
        find_library(CMARK_GFM_LIBRARY
            NAMES cmark-gfm libcmark-gfm
            HINTS ${_cmark_gfm_hints} ${CMARK_GFM_LIBRARY_DIRS}
            PATH_SUFFIXES ${_cmark_gfm_lib_suffixes})
        if(NOT CMARK_GFM_INCLUDE_DIR OR NOT CMARK_GFM_LIBRARY)
            message(FATAL_ERROR
                "cmark-gfm not found. Install the cmark-gfm development package, "
                "pass -Dcmark-gfm_DIR=..., or set CMARK_GFM_ROOT to an install prefix.")
        endif()
        if(CMARK_GFM_LIBRARY MATCHES "\\.a$")
            set(_cmark_gfm_type STATIC)
        elseif(CMARK_GFM_LIBRARY MATCHES "\\.(so|dylib)(\\..*)?$")
            set(_cmark_gfm_type SHARED)
        else()
            set(_cmark_gfm_type UNKNOWN)
        endif()
        add_library(libcmark-gfm ${_cmark_gfm_type} IMPORTED GLOBAL)
        set_target_properties(libcmark-gfm PROPERTIES
            IMPORTED_LOCATION "${CMARK_GFM_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${CMARK_GFM_INCLUDE_DIR}")
        message(STATUS "RenderMark: using cmark-gfm at ${CMARK_GFM_LIBRARY}")
    endif()

    if(NOT TARGET libcmark-gfm-extensions)
        if(NOT CMARK_GFM_INCLUDE_DIR)
            find_path(CMARK_GFM_INCLUDE_DIR
                NAMES cmark-gfm.h
                HINTS ${_cmark_gfm_hints} ${CMARK_GFM_EXTENSIONS_INCLUDE_DIRS}
                PATH_SUFFIXES include)
        endif()
        if(NOT CMARK_GFM_INCLUDE_DIR)
            message(FATAL_ERROR
                "cmark-gfm header not found. Install the cmark-gfm development package, "
                "pass -Dcmark-gfm_DIR=..., or set CMARK_GFM_ROOT.")
        endif()
        find_library(CMARK_GFM_EXT_LIBRARY
            NAMES cmark-gfm-extensions libcmark-gfm-extensions
            HINTS ${_cmark_gfm_hints} ${CMARK_GFM_EXTENSIONS_LIBRARY_DIRS}
            PATH_SUFFIXES ${_cmark_gfm_lib_suffixes})
        if(NOT CMARK_GFM_EXT_LIBRARY)
            message(FATAL_ERROR
                "cmark-gfm-extensions not found. Install the cmark-gfm development package, "
                "pass -Dcmark-gfm-extensions_DIR=..., or set CMARK_GFM_ROOT.")
        endif()
        if(CMARK_GFM_EXT_LIBRARY MATCHES "\\.a$")
            set(_cmark_gfm_ext_type STATIC)
        elseif(CMARK_GFM_EXT_LIBRARY MATCHES "\\.(so|dylib)(\\..*)?$")
            set(_cmark_gfm_ext_type SHARED)
        else()
            set(_cmark_gfm_ext_type UNKNOWN)
        endif()
        add_library(libcmark-gfm-extensions ${_cmark_gfm_ext_type} IMPORTED GLOBAL)
        set_target_properties(libcmark-gfm-extensions PROPERTIES
            IMPORTED_LOCATION "${CMARK_GFM_EXT_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${CMARK_GFM_INCLUDE_DIR}"
            INTERFACE_LINK_LIBRARIES libcmark-gfm)
    endif()
endif()

qt_standard_project_setup(REQUIRES 6.8)

add_subdirectory(RenderMark)

include(GNUInstallDirs)

qt_add_executable(appMarkQml
    main.cpp
    AndroidFilePicker.cpp
    AndroidFilePicker.h
)

qt_add_qml_module(appMarkQml
    URI MarkQml
    QML_FILES Main.qml
)

set_target_properties(appMarkQml PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appMarkQml PRIVATE Qt6::Quick RenderMark)

# QtAndroidPrivate（activity result 监听）来自 Qt Core 的私有头。
if(ANDROID)
    target_link_libraries(appMarkQml PRIVATE Qt6::CorePrivate)
endif()

# 运行时 DLL 跟随链接目标自动部署。只部署 vcpkg 提供的 JKQT/cmark 库：Qt 的 DLL 不拷，
# 否则 Qt6Core.dll 落到可执行目录会改变 Qt 的安装前缀推导，导致 platform/qml 插件找不到。
set(_markqml_runtime_deps "")
# Android 三元组默认静态链接，JKQT/cmark 已并入 app 的 .so，无需再拷贝到输出目录。
if(RENDERMARK_ENABLE_MATH_TEXT AND NOT ANDROID)
    list(APPEND _markqml_runtime_deps
        $<TARGET_FILE:JKQTPlotter6::JKQTCommon6>
        $<TARGET_FILE:JKQTPlotter6::JKQTMathText6>)
endif()
foreach(_dep libcmark-gfm libcmark-gfm-extensions
              libcmark-gfm_static libcmark-gfm-extensions_static)
    # Android 等静态三元组只导出 *_static 目标，部署阶段只关心共享库。
    if(TARGET ${_dep})
        get_target_property(_dep_type ${_dep} TYPE)
        if(_dep_type STREQUAL "SHARED_LIBRARY")
            list(APPEND _markqml_runtime_deps $<TARGET_FILE:${_dep}>)
        endif()
    endif()
endforeach()

if(_markqml_runtime_deps)
    add_custom_command(TARGET appMarkQml POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${_markqml_runtime_deps}
                $<TARGET_FILE_DIR:appMarkQml>)
endif()

install(TARGETS appMarkQml
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

# QML 回归测试接入 CTest：有 qmltestrunner 时注册测试，不改变默认构建产物。
option(MARKQML_ENABLE_TESTS "Register RenderMark QML tests with CTest when qmltestrunner is available" ON)
if(MARKQML_ENABLE_TESTS)
    enable_testing()
    find_package(Qt6 QUIET COMPONENTS QmlTools)
    set(_markqml_qmltestrunner "")
    if(TARGET Qt6::qmltestrunner)
        set(_markqml_qmltestrunner "$<TARGET_FILE:Qt6::qmltestrunner>")
    else()
        find_program(QMLTESTRUNNER_EXECUTABLE NAMES qmltestrunner qmltestrunner.exe)
        if(QMLTESTRUNNER_EXECUTABLE)
            set(_markqml_qmltestrunner "${QMLTESTRUNNER_EXECUTABLE}")
        endif()
    endif()

    if(_markqml_qmltestrunner)
        set(_markqml_test_lib_dirs "${CMAKE_BINARY_DIR}/RenderMark" "${CMAKE_BINARY_DIR}")
        foreach(_markqml_target libcmark-gfm libcmark-gfm-extensions)
            if(TARGET ${_markqml_target})
                foreach(_markqml_prop
                        IMPORTED_LOCATION IMPORTED_LOCATION_RELEASE
                        IMPORTED_LOCATION_DEBUG IMPORTED_IMPLIB_RELEASE)
                    get_target_property(_markqml_location ${_markqml_target} ${_markqml_prop})
                    if(_markqml_location AND NOT _markqml_location MATCHES "NOTFOUND$")
                        get_filename_component(_markqml_dir "${_markqml_location}" DIRECTORY)
                        list(APPEND _markqml_test_lib_dirs "${_markqml_dir}")
                    endif()
                endforeach()
            endif()
        endforeach()
        list(REMOVE_DUPLICATES _markqml_test_lib_dirs)

        if(WIN32)
            set(_markqml_lib_var "PATH")
            set(_markqml_path_sep ";")
            set(_markqml_loader "$ENV{PATH}")
        elseif(APPLE)
            set(_markqml_lib_var "DYLD_LIBRARY_PATH")
            set(_markqml_path_sep ":")
            set(_markqml_loader "$ENV{DYLD_LIBRARY_PATH}")
        else()
            set(_markqml_lib_var "LD_LIBRARY_PATH")
            set(_markqml_path_sep ":")
            set(_markqml_loader "$ENV{LD_LIBRARY_PATH}")
        endif()
        string(JOIN "${_markqml_path_sep}" _markqml_lib_path ${_markqml_test_lib_dirs})
        set(_markqml_test_lib_env "${_markqml_lib_var}=${_markqml_lib_path}${_markqml_path_sep}${_markqml_loader}")

        set(_markqml_test_platform_env "")
        if(NOT WIN32)
            set(_markqml_test_platform_env "QT_QPA_PLATFORM=offscreen")
        endif()
        add_test(NAME RenderMarkQmlTests
            COMMAND ${CMAKE_COMMAND} -E env
                ${_markqml_test_platform_env}
                "QML2_IMPORT_PATH=${CMAKE_BINARY_DIR}"
                "${_markqml_test_lib_env}"
                ${_markqml_qmltestrunner}
                -import ${CMAKE_BINARY_DIR}
                -input ${CMAKE_SOURCE_DIR}/tests
        )
        set_tests_properties(RenderMarkQmlTests PROPERTIES
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        )
        message(STATUS "MarkQml: QML tests registered with CTest (ctest --test-dir <build>)")
    else()
        message(STATUS "MarkQml: qmltestrunner not found; QML tests are not registered with CTest")
    endif()
endif()
