cmake_minimum_required(VERSION 3.16)

# Qt Creator 的 vcpkg 自动配置会把 ANDROID_NDK_HOME 原样写进生成的 toolchain 文件，
# 反斜杠路径会被 CMake 当成非法转义而报错。改由本文件自己引入 vcpkg。
set(QT_CREATOR_SKIP_VCPKG_SETUP ON CACHE BOOL "" FORCE)

# 原生数学渲染：由 vcpkg 的 jkqtplotter feature 提供（该 port 用本机 Qt 编译，见
# vcpkg-ports/jkqtplotter）。本工程本身就是 Qt 工程，默认开启；需要退回纯文本渲染时
# 传 -DMARKQML_ENABLE_MATH=OFF。
option(MARKQML_ENABLE_MATH "Native math rendering via JKQTMathText" ON)
if(MARKQML_ENABLE_MATH AND NOT DEFINED VCPKG_MANIFEST_FEATURES)
    set(VCPKG_MANIFEST_FEATURES "math" CACHE STRING "vcpkg manifest features enabled by MarkQml")
endif()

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
    if(NOT _markqml_vcpkg_toolchain STREQUAL "")
        message(STATUS "MarkQml: using vcpkg toolchain at ${_markqml_vcpkg_toolchain}")
        include("${_markqml_vcpkg_toolchain}")
    else()
        message(STATUS "MarkQml: vcpkg toolchain not found; relying on system packages")
    endif()
endif()

project(MarkQml VERSION 1.1.0 LANGUAGES CXX)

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

# Optional: build against the CJK-friendly cmark-gfm fork installed at this
# prefix (for example cmark-gfm-cjk). When empty, the normal vcpkg/system
# cmark-gfm package is used.
set(CMARK_GFM_CJK_ROOT "" CACHE PATH "Install prefix of a CJK-friendly cmark-gfm fork")
if(CMARK_GFM_CJK_ROOT)
    find_path(CMARK_GFM_CJK_INCLUDE_DIR
        NAMES cmark-gfm.h
        PATHS "${CMARK_GFM_CJK_ROOT}/include"
        NO_DEFAULT_PATH)
    find_library(CMARK_GFM_CJK_LIBRARY
        NAMES cmark-gfm
        PATHS "${CMARK_GFM_CJK_ROOT}/lib" "${CMARK_GFM_CJK_ROOT}/lib64"
        NO_DEFAULT_PATH)
    find_library(CMARK_GFM_CJK_EXT_LIBRARY
        NAMES cmark-gfm-extensions
        PATHS "${CMARK_GFM_CJK_ROOT}/lib" "${CMARK_GFM_CJK_ROOT}/lib64"
        NO_DEFAULT_PATH)
    if(NOT CMARK_GFM_CJK_INCLUDE_DIR OR NOT CMARK_GFM_CJK_LIBRARY
       OR NOT CMARK_GFM_CJK_EXT_LIBRARY)
        message(FATAL_ERROR
            "CMARK_GFM_CJK_ROOT must contain include/cmark-gfm.h and "
            "lib(cmark-gfm, cmark-gfm-extensions)")
    endif()
    if(WIN32 AND EXISTS "${CMARK_GFM_CJK_ROOT}/bin/cmark-gfm.dll")
        # Windows 共享库：IMPORTED_LOCATION 指运行时 DLL，链接用 IMPORTED_IMPLIB。
        add_library(libcmark-gfm SHARED IMPORTED)
        set_target_properties(libcmark-gfm PROPERTIES
            IMPORTED_IMPLIB "${CMARK_GFM_CJK_LIBRARY}"
            IMPORTED_LOCATION "${CMARK_GFM_CJK_ROOT}/bin/cmark-gfm.dll"
            INTERFACE_INCLUDE_DIRECTORIES "${CMARK_GFM_CJK_INCLUDE_DIR}")
        add_library(libcmark-gfm-extensions SHARED IMPORTED)
        set_target_properties(libcmark-gfm-extensions PROPERTIES
            IMPORTED_IMPLIB "${CMARK_GFM_CJK_EXT_LIBRARY}"
            IMPORTED_LOCATION "${CMARK_GFM_CJK_ROOT}/bin/cmark-gfm-extensions.dll"
            INTERFACE_INCLUDE_DIRECTORIES "${CMARK_GFM_CJK_INCLUDE_DIR}"
            INTERFACE_LINK_LIBRARIES libcmark-gfm)
    elseif(WIN32)
        # Windows 静态库：cmark 头文件默认按 dllimport 声明，消费方需要静态宏。
        add_library(libcmark-gfm STATIC IMPORTED)
        set_target_properties(libcmark-gfm PROPERTIES
            IMPORTED_LOCATION "${CMARK_GFM_CJK_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${CMARK_GFM_CJK_INCLUDE_DIR}"
            INTERFACE_COMPILE_DEFINITIONS "CMARK_GFM_STATIC_DEFINE")
        add_library(libcmark-gfm-extensions STATIC IMPORTED)
        set_target_properties(libcmark-gfm-extensions PROPERTIES
            IMPORTED_LOCATION "${CMARK_GFM_CJK_EXT_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${CMARK_GFM_CJK_INCLUDE_DIR}"
            INTERFACE_COMPILE_DEFINITIONS
                "CMARK_GFM_STATIC_DEFINE;CMARK_GFM_EXTENSIONS_STATIC_DEFINE"
            INTERFACE_LINK_LIBRARIES libcmark-gfm)
    else()
        add_library(libcmark-gfm SHARED IMPORTED)
        set_target_properties(libcmark-gfm PROPERTIES
            IMPORTED_LOCATION "${CMARK_GFM_CJK_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${CMARK_GFM_CJK_INCLUDE_DIR}")
        add_library(libcmark-gfm-extensions SHARED IMPORTED)
        set_target_properties(libcmark-gfm-extensions PROPERTIES
            IMPORTED_LOCATION "${CMARK_GFM_CJK_EXT_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${CMARK_GFM_CJK_INCLUDE_DIR}"
            INTERFACE_LINK_LIBRARIES libcmark-gfm)
    endif()
else()
    find_package(cmark-gfm CONFIG REQUIRED)
    find_package(cmark-gfm-extensions CONFIG REQUIRED)
endif()

qt_standard_project_setup(REQUIRES 6.8)

add_subdirectory(RenderMark)

include(GNUInstallDirs)

qt_add_executable(appMarkQml main.cpp)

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

# 运行时 DLL 跟随链接目标自动部署。只部署 vcpkg 提供的 JKQT/cmark 库：Qt 的 DLL 不拷，
# 否则 Qt6Core.dll 落到可执行目录会改变 Qt 的安装前缀推导，导致 platform/qml 插件找不到。
set(_markqml_runtime_deps "")
if(RENDERMARK_ENABLE_MATH_TEXT)
    list(APPEND _markqml_runtime_deps
        $<TARGET_FILE:JKQTPlotter6::JKQTCommon6>
        $<TARGET_FILE:JKQTPlotter6::JKQTMathText6>)
endif()
foreach(_dep libcmark-gfm libcmark-gfm-extensions)
    get_target_property(_dep_type ${_dep} TYPE)
    if(_dep_type STREQUAL "SHARED_LIBRARY")
        list(APPEND _markqml_runtime_deps $<TARGET_FILE:${_dep}>)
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
