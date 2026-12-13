# 前缀来源：overlay triplet 的 LOCAL_QT_PREFIX（父工程生成，推荐）→ cache 变量 →
# 本机默认值。vcpkg 的 port 构建不继承自定义环境变量，triplet 是唯一的跨进程通道。
if(NOT LOCAL_QT_PREFIX)
    set(LOCAL_QT_PREFIX "C:/Qt/6.8.3/msvc2022_64" CACHE PATH "Qt prefix this port builds against")
endif()
if(NOT EXISTS "${LOCAL_QT_PREFIX}/lib/cmake/Qt6/Qt6Config.cmake")
    message(FATAL_ERROR
        "jkqtplotter: no Qt6 found at LOCAL_QT_PREFIX=${LOCAL_QT_PREFIX}.\n"
        "This port builds against a local Qt by design. Set the prefix via:\n"
        "  1. an overlay triplet: set(LOCAL_QT_PREFIX \"<qt prefix>\") "
        "(and pass --overlay-triplets / VCPKG_OVERLAY_TRIPLETS)\n"
        "  2. a cache variable with the same name\n"
        "  3. the default value inside this portfile")
endif()

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO jkriege2/JKQtPlotter
    REF 9e9f0af8b140192e3de7ff866a0013e7da5e1e93
    SHA512 3905bfc1bb8260ccc1a038ee5b45f79f8ec915796af551488f272570ef7a7d16027b1ff24b6fbc74a6fff4e79619987f59bb3bdfa4e7c8a70d38395bc6494cb4
    HEAD_REF master
)

# 不设置 VCPKG_BUILD_TYPE：x64-windows 默认同时准备 release 与 debug，
# 消费工程按自身配置链接对应的一份。

# NDK 工具链把 find_package 限制在 CMAKE_FIND_ROOT_PATH 内；Android 目标必须把
# 本地 Qt 前缀显式加进根路径，否则 CMAKE_PREFIX_PATH 里的 Qt 不会被搜索。
set(_jkqtplotter_android_qt_root "")
if(VCPKG_TARGET_IS_ANDROID)
    set(_jkqtplotter_android_qt_root "-DCMAKE_FIND_ROOT_PATH=${LOCAL_QT_PREFIX}")
endif()

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        ${_jkqtplotter_android_qt_root}
        -DCMAKE_PREFIX_PATH=${LOCAL_QT_PREFIX}
        -DJKQtPlotter_BUILD_LIB_JKQTPLOTTER=OFF
        -DJKQtPlotter_BUILD_LIB_JKQTFASTPLOTTER=OFF
        -DJKQtPlotter_BUILD_DECORATE_LIBNAMES_WITH_BUILDTYPE=OFF
        -DJKQtPlotter_BUILD_EXAMPLES=OFF
        -DJKQtPlotter_BUILD_TOOLS=OFF
        -DJKQtPlotter_BUILD_TESTS=OFF
)
vcpkg_cmake_install()

# 5.0.0 把三个库的 config 一起装到 lib/cmake/JKQTPlotter6，而包名分别是
# JKQTCommon6 / JKQTMath6 / JKQTMathText6。目录名必须与包名一致，默认搜索路径
# 才能命中 find_package(JKQTMathText6)；三个 config 仍在同一目录内互相引用。
vcpkg_cmake_config_fixup(CONFIG_PATH lib/cmake/JKQTPlotter6 PACKAGE_NAME JKQTMathText6)

# 只清 debug 下的头文件/CMake 残留，保留 debug/lib、debug/bin 供 Debug 构建链接。
file(REMOVE_RECURSE
    "${CURRENT_PACKAGES_DIR}/debug/include"
    "${CURRENT_PACKAGES_DIR}/debug/share"
)

vcpkg_copy_pdbs()
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
