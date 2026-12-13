# MSVC 专属：源码含 UTF-8 字符，默认按本地代码页解析会触发 C4819（/WX 下变成错误）。
# 扩展库与核心库共用 CMARK_GFM_EXPORT，导出开关是 libcmark_gfm_EXPORTS；上游给扩展库
# 设的 DEFINE_SYMBOL 是无效的 "cmark-gfm"，不补这个宏，tasklist.c 等会按 dllimport
# 编译并报 C4273。非 MSVC（Linux/Android clang）两个开关都不存在，必须跳过。
if(VCPKG_TARGET_IS_WINDOWS AND NOT VCPKG_TARGET_IS_MINGW)
    string(APPEND VCPKG_C_FLAGS " /utf-8 /Dlibcmark_gfm_EXPORTS")
    # vcpkg 要求 VCPKG_C_FLAGS 与 VCPKG_CXX_FLAGS 同时设置或同时不设。
    string(APPEND VCPKG_CXX_FLAGS " /utf-8")
endif()

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO LFRon/cmark-gfm-cjk
    REF a49f76776b86a815347e4b357a96bebc680aefcf
    SHA512 4e6220186405a9fbde686fcf129a70cc6c9a157306a770e9df9747ce7bd8c3bea2cf422f5d4b2a9ea8247562bf1031731024aabf4685d197cb733ae0c7deadb9
    HEAD_REF master
)

string(COMPARE EQUAL "${VCPKG_LIBRARY_LINKAGE}" "static" CMARK_STATIC)
string(COMPARE EQUAL "${VCPKG_LIBRARY_LINKAGE}" "dynamic" CMARK_SHARED)

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DCMARK_TESTS=OFF
        -DCMARK_SHARED=${CMARK_SHARED}
        -DCMARK_STATIC=${CMARK_STATIC}
)
vcpkg_cmake_install()

# 安装出来的 CMake 包名保持 cmark-gfm / cmark-gfm-extensions，消费者不必区分实现来源。
vcpkg_cmake_config_fixup(PACKAGE_NAME cmark-gfm CONFIG_PATH lib/cmake)
vcpkg_cmake_config_fixup(PACKAGE_NAME cmark-gfm-extensions CONFIG_PATH lib/cmake-gfm-extensions)
vcpkg_fixup_pkgconfig()

# 这套导出（0.29.0.gfm.14）把命令行程序也导出了，且 fixup 把它的路径改写成
# tools/<port>/；用 copy_tools 把 exe 移过去，否则 find_package 会因导入文件缺失报错。
vcpkg_copy_tools(TOOL_NAMES cmark-gfm AUTO_CLEAN)

# 上游导出文件名是 cmark-gfm.cmake / cmark-gfm-extensions.cmake，而 find_package 只认
# <name>Config.cmake 或 <name>-config.cmake。用薄包装转发；文件名刻意不带连字符，
# 免得落进导出文件自己的 cmark-gfm-*.cmake glob 里被重复 include。老式导出不带头文件
# 目录，这里补上，消费者才能直接用 include。
file(WRITE "${CURRENT_PACKAGES_DIR}/share/cmark-gfm/cmark-gfmConfig.cmake" [=[
include("${CMAKE_CURRENT_LIST_DIR}/cmark-gfm.cmake")
get_filename_component(_cmark_gfm_prefix "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
foreach(_cmark_gfm_target libcmark-gfm libcmark-gfm_static)
    if(TARGET ${_cmark_gfm_target})
        set_target_properties(${_cmark_gfm_target} PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${_cmark_gfm_prefix}/include")
    endif()
endforeach()
unset(_cmark_gfm_target)
unset(_cmark_gfm_prefix)
]=])
file(WRITE "${CURRENT_PACKAGES_DIR}/share/cmark-gfm-extensions/cmark-gfm-extensionsConfig.cmake" [=[
include("${CMAKE_CURRENT_LIST_DIR}/cmark-gfm-extensions.cmake")
get_filename_component(_cmark_gfm_ext_prefix "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
foreach(_cmark_gfm_ext_target libcmark-gfm-extensions libcmark-gfm-extensions_static)
    if(TARGET ${_cmark_gfm_ext_target})
        set_target_properties(${_cmark_gfm_ext_target} PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${_cmark_gfm_ext_prefix}/include")
    endif()
endforeach()
unset(_cmark_gfm_ext_target)
unset(_cmark_gfm_ext_prefix)
]=])

file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include" "${CURRENT_PACKAGES_DIR}/debug/share")

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/COPYING")
