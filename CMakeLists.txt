cmake_minimum_required(VERSION 3.14)
project(clamav-win32 VERSION "1.5.5")

set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CLAMWIN_DIR ${CMAKE_SOURCE_DIR})
set(CLAMAV_DIR ${CLAMWIN_DIR}/clamav)
set(3RDPARTY_DIR ${CLAMWIN_DIR}/3rdparty)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "Do not build shared libraries" FORCE)
set(BUILD_STATIC_LIBS ON CACHE BOOL "Build static libraries" FORCE)

option(ENABLE_LLVM "Enable JIT using LLVM Engine" OFF)
set(ENABLE_LEGACY OFF CACHE BOOL "Enable support for legacy Windows Versions")

option(ENABLE_TEST_TOOLS "Enable Test Tools" OFF)

# Visual Studio can target a different architecture from the host processor.
if(MSVC_C_ARCHITECTURE_ID)
    string(TOLOWER "${MSVC_C_ARCHITECTURE_ID}" CLAMAV_PROCESSOR)
else()
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" CLAMAV_PROCESSOR)
endif()

if(ENABLE_LEGACY)
    if(CLAMAV_PROCESSOR MATCHES "^(arm|aarch64)")
        message(FATAL_ERROR "ENABLE_LEGACY is not supported on ARM. Configure with -DENABLE_LEGACY=OFF.")
    endif()

    enable_language(ASM)
    set(CLAMWIN_WINDOWS_VERSION 0x0501)
    set(CLAMWIN_WINNT_VERSION _WIN32_WINNT=_WIN32_WINNT_WINXP)
else()
    set(CLAMWIN_WINDOWS_VERSION 0x0600)
    set(CLAMWIN_WINNT_VERSION _WIN32_WINNT=_WIN32_WINNT_VISTA)
endif()

set(UNICODE_DEFINES UNICODE _UNICODE)

if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND CLAMAV_PROCESSOR MATCHES "^(aarch64|arm64)$")
    set(CLAMAV_ARCH aarch64)
    if(MSVC AND NOT RUST_COMPILER_TARGET)
        set(RUST_COMPILER_TARGET aarch64-pc-windows-msvc)
    endif()
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CLAMAV_ARCH x64)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(CLAMAV_ARCH x86)
else()
    message(FATAL_ERROR "WTF")
endif()

include(${CLAMAV_DIR}/cmake/Version.cmake)

set(PACKAGE_NAME "${PROJECT_NAME}")
set(PACKAGE_VERSION "${PROJECT_VERSION}")
set(PACKAGE_STRING "${PROJECT_NAME} ${PROJECT_VERSION}${VERSION_SUFFIX}")
set(PACKAGE_BUGREPORT "https://github.com/clamwin/clamav-win32")
set(PACKAGE_URL "https://oss.netfarm.it/clamav/")
HexVersion(PACKAGE_VERSION_NUM ${PROJECT_VERSION_MAJOR} ${PROJECT_VERSION_MINOR} ${PROJECT_VERSION_PATCH})

set(LIBCLAMAV_CURRENT 13)
set(LIBCLAMAV_REVISION 0)
set(LIBCLAMAV_AGE 1)

math(EXPR LIBCLAMAV_SOVERSION "${LIBCLAMAV_CURRENT} - ${LIBCLAMAV_AGE}")
set(LIBCLAMAV_VERSION "${LIBCLAMAV_SOVERSION}.${LIBCLAMAV_AGE}.${LIBCLAMAV_REVISION}")
HexVersion(LIBCLAMAV_VERSION_NUM ${LIBCLAMAV_CURRENT} ${LIBCLAMAV_REVISION} ${LIBCLAMAV_AGE})

set(LIBFRESHCLAM_CURRENT 4)
set(LIBFRESHCLAM_REVISION 0)
set(LIBFRESHCLAM_AGE 0)

math(EXPR LIBFRESHCLAM_SOVERSION "${LIBFRESHCLAM_CURRENT} - ${LIBFRESHCLAM_AGE}")
set(LIBFRESHCLAM_VERSION "${LIBFRESHCLAM_SOVERSION}.${LIBFRESHCLAM_AGE}.${LIBFRESHCLAM_REVISION}")
HexVersion(LIBFRESHCLAM_VERSION_NUM ${LIBFRESHCLAM_CURRENT} ${LIBFRESHCLAM_REVISION} ${LIBFRESHCLAM_AGE})

add_custom_command(
    OUTPUT libclamav.dev
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/genversion.py
    ${CMAKE_CURRENT_BINARY_DIR}/viewer_version.hpp
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/genversion.py ${GIT_HEAD} ${BUILD_GRADLE}
)

set(CLAMWIN_LIBRARIES)

set(CLAMWIN_INCLUDES
    ${CMAKE_BINARY_DIR}
    ${CLAMWIN_DIR}/include
    ${CLAMAV_DIR}/common
    ${CLAMAV_DIR}/win32/compat
    ${CLAMAV_DIR}/libclamav
    ${CLAMAV_DIR}/libclamav_rust
    ${CLAMAV_DIR}/libclamunrar_iface
    ${CLAMAV_DIR}/libclammspack/mspack
)

set(CLAMWIN_DEFINES
    CLAMWIN
    HAVE_CONFIG_H
    WIN32_LEAN_AND_MEAN
    PCRE2_STATIC
    LIBXML_STATIC
)

configure_file(libclamav.def ${CMAKE_BINARY_DIR}/libclamav.def @ONLY)

if(TRUE)
    set(WITH_WINPTHREADS TRUE)
    set(WINPTHREADS_DIR ${3RDPARTY_DIR}/mingw-w64/mingw-w64-libraries/winpthreads)
    list(APPEND CLAMWIN_INCLUDES ${WINPTHREADS_DIR}/include)
    file(READ winpthreads.def WINPTHREADS_CONTENT)
    file(APPEND ${CMAKE_BINARY_DIR}/libclamav.def "\n${WINPTHREADS_CONTENT}")
endif()

list(APPEND CLAMWIN_DEFINES ${CLAMWIN_WINNT_VERSION})

configure_file(${CLAMAV_DIR}/clamav-version.h.in ${CMAKE_BINARY_DIR}/clamav-version.h)

if(MINGW)
    link_libraries("-static")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mno-ms-bitfields")
    add_link_options($<$<CONFIG:Release>:LINKER:-s>)
    set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -g3 -ggdb")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g3 -ggdb")
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wno-register>)

    include(CheckCCompilerFlag)
    include(CheckCXXCompilerFlag)
    if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
        check_c_compiler_flag(-Wdeprecated-non-prototype HAVE_WDEPRECATED_NON_PROTOTYPE)
        if(HAVE_WDEPRECATED_NON_PROTOTYPE)
            add_compile_options($<$<COMPILE_LANGUAGE:C>:-Wno-deprecated-non-prototype>)
        endif()
        check_c_compiler_flag(-Wunused-but-set-global HAVE_WUNUSED_BUT_SET_GLOBAL)
        if(HAVE_WUNUSED_BUT_SET_GLOBAL)
            add_compile_options($<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:-Wno-unused-but-set-global>)
        endif()
        set(CLAMWIN_ENUM_WARNING implicit-enum-enum-cast)
    elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        set(CLAMWIN_ENUM_WARNING enum-conversion)
    endif()

    # GCC can silently accept unknown -Wno-* options, so test the positive form.
    if(CLAMWIN_ENUM_WARNING)
        check_c_compiler_flag(-W${CLAMWIN_ENUM_WARNING} HAVE_C_WENUM_CONVERSION)
        check_cxx_compiler_flag(-W${CLAMWIN_ENUM_WARNING} HAVE_CXX_WENUM_CONVERSION)
        if(HAVE_C_WENUM_CONVERSION)
            set(CLAMWIN_C_ENUM_OPTION $<$<COMPILE_LANGUAGE:C>:-Wno-${CLAMWIN_ENUM_WARNING}>)
            add_compile_options(${CLAMWIN_C_ENUM_OPTION})
        endif()
        if(HAVE_CXX_WENUM_CONVERSION)
            add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wno-${CLAMWIN_ENUM_WARNING}>)
        endif()
    endif()

    check_c_compiler_flag(-Wmacro-redefined HAVE_WMACRO_REDEFINED)
    if(HAVE_WMACRO_REDEFINED)
        add_compile_options($<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:-Wno-macro-redefined>)
    endif()
elseif(MSVC)
    set(CMAKE_BUILD_TYPE "RelWithDebInfo")
    set(CMAKE_DEBUG_POSTFIX d)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
    add_compile_options(
        $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/wd4005>
        $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/wd4267>
        $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/wd4333>
        $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/wd4334>
        $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/wd4820>
        $<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:/wd4996>
    )
    add_link_options(/ignore:4099)
endif()

if(ENABLE_LLVM)
    message(STATUS "LLVM is ENABLED")
    include(cmake/llvm.cmake)
else()
    message(STATUS "LLVM is DISABLED")
endif()

include(cmake/openssl.cmake)
include(cmake/zlib.cmake)
include(cmake/bzip2.cmake)
include(cmake/pcre2.cmake)
include(cmake/json-c.cmake)
include(cmake/libxml2.cmake)
include(cmake/libclammspack.cmake)
include(cmake/libclamav.cmake)
include(cmake/libclamav_common.cmake)
include(cmake/clambc.cmake)
include(cmake/clamscan.cmake)
include(cmake/freshclam.cmake)
include(cmake/sigtool.cmake)
include(cmake/libclamunrar.cmake)
include(cmake/clamd.cmake)
include(cmake/clamdscan.cmake)
include(cmake/pdcurses.cmake)
include(cmake/clamdtop.cmake)

if(ENABLE_TEST_TOOLS)
    include(cmake/tools.cmake)
endif()

set_source_files_properties(${CLAMWIN_DIR}/src/helpers/cw_main.c
    PROPERTIES COMPILE_DEFINITIONS "${UNICODE_DEFINES}"
)

include(${CLAMAV_DIR}/cmake/FindRust.cmake)
add_subdirectory(${CLAMAV_DIR}/libclamav_rust EXCLUDE_FROM_ALL)

if(ENABLE_LEGACY)
    message(STATUS "WIN32: Legacy support enabled")

    if(MSVC)
        message(WARNING "Compatibility layer makes only sense on MinGW")
    endif()

    include(cmake/legacy.cmake)
endif()

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT clamscan)

install(TARGETS ${CLAMAV_INSTALL_TARGETS}
    RUNTIME DESTINATION ${CMAKE_INSTALL_PREFIX}
    LIBRARY DESTINATION ${CMAKE_INSTALL_PREFIX}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_PREFIX}
)

set(DIST_FILES README.md freshclam.conf clamav.reg)

list(APPEND DIST_FILES clamd.conf)

file(GLOB COPYRIGHT_FILES ${CLAMAV}/COPYING*)
install(FILES ${COPYRIGHT_FILES} DESTINATION ${CMAKE_INSTALL_PREFIX}/copyright)

install(FILES ${DIST_FILES} DESTINATION ${CMAKE_INSTALL_PREFIX})
