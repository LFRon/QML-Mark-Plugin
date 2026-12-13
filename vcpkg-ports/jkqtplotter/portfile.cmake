# 本 port 刻意不依赖 vcpkg 的 qtbase/qtsvg：同一进程只能加载一份 Qt，而本工程链接的是
# 本机安装的 Qt 6.8.3（msvc2022_64）。构建时通过 CMAKE_PREFIX_PATH 让 find_package(Qt6)
# 命中该前缀（JKQtPlotter 用的是 find_package(QT NAMES Qt6 Qt5)，不认 Qt6_DIR）。
set(LOCAL_QT_PREFIX "C:/Qt/6.8.3/msvc2022_64" CACHE PATH "Qt prefix this port builds against")
if(NOT EXISTS "${LOCAL_QT_PREFIX}/lib/cmake/Qt6/Qt6Config.cmake")
    message(FATAL_ERROR
        "jkqtplotter: no Qt found at LOCAL_QT_PREFIX=${LOCAL_QT_PREFIX}. "
        "This port builds against a local Qt installation by design; point "
        "LOCAL_QT_PREFIX at your Qt msvc2022_64 prefix.")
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

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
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
