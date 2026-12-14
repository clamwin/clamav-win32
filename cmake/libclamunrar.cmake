set(UNRAR_DIR ${3RDPARTY_DIR}/unrar)
set(UNRAR_DEFINES
    CLAMAV
    RARDLL
    RAR_NOCRYPT
    _FILE_OFFSET_BITS=64
    ${CLAMWIN_WINNT_VERSION}
    ${UNICODE_DEFINES}
)
set(UNRAR_INCLUDES ${UNRAR_DIR} ${CLAMWIN_DIR}/resources)

file(GLOB libclamunrar_headers ${UNRAR_DIR}/*.hpp)
file(GLOB libclamunrar_win32_sources ${CLAMWIN_DIR}/src/unrar/*.cpp)
if(ENABLE_LEGACY)
    list(APPEND libclamunrar_win32_sources
        ${CLAMWIN_DIR}/src/unrar/forward.S
        ${CLAMWIN_DIR}/src/unrar/legacy.c
    )
endif()

set(libclamunrar_sources
    archive.cpp arcread.cpp blake2s.cpp
    cmddata.cpp consio.cpp crc.cpp crypt.cpp
    dll.cpp encname.cpp errhnd.cpp extract.cpp
    filcreat.cpp file.cpp filefn.cpp filestr.cpp
    find.cpp getbits.cpp global.cpp hash.cpp
    headers.cpp largepage.cpp match.cpp motw.cpp
    options.cpp pathfn.cpp qopen.cpp rar.cpp rarpch.cpp
    rarvm.cpp rawread.cpp rdwrfn.cpp rijndael.cpp
    scantree.cpp secpassword.cpp sha1.cpp
    sha256.cpp smallfn.cpp strfn.cpp strlist.cpp
    threadpool.cpp timefn.cpp ui.cpp unicode.cpp
    unpack.cpp volume.cpp)
list(TRANSFORM libclamunrar_sources PREPEND ${UNRAR_DIR}/)

list(APPEND libclamunrar_win32_sources ${CLAMWIN_DIR}/resources/libclamunrar.rc)
source_group("Win32 Files" FILES ${libclamunrar_win32_sources})

add_library(libclamunrar SHARED
    ${libclamunrar_headers}
    ${libclamunrar_sources}
    ${libclamunrar_win32_sources}
    ${CLAMWIN_DIR}/libclamunrar.def
)

target_compile_options(libclamunrar PRIVATE
    $<$<COMPILE_LANG_AND_ID:CXX,Clang,GNU>:-Wno-dangling-else>
    $<$<COMPILE_LANG_AND_ID:CXX,Clang,GNU>:-Wno-switch>
    $<$<COMPILE_LANG_AND_ID:CXX,Clang>:-Wno-logical-not-parentheses>
)

if(CLAMAV_ARCH STREQUAL "aarch64")
    target_compile_options(libclamunrar PRIVATE
        $<$<COMPILE_LANG_AND_ID:CXX,Clang>:-march=armv8-a+crc+crypto>
    )
endif()

target_link_options(libclamunrar PRIVATE $<$<C_COMPILER_ID:GNU>:-Wl,--enable-stdcall-fixup>)
set_target_properties(libclamunrar PROPERTIES DEFINE_SYMBOL "" PREFIX "" OUTPUT_NAME libclamunrar)
target_include_directories(libclamunrar PRIVATE ${UNRAR_INCLUDES} ${CLAMWIN_DIR}/include)
target_compile_definitions(libclamunrar PRIVATE ${UNRAR_DEFINES})

if(ENABLE_LEGACY)
    target_link_options(libclamunrar PRIVATE
        $<$<C_COMPILER_ID:MSVC>:/FORCE:MULTIPLE>
        $<$<C_COMPILER_ID:GNU>:-Wl,--allow-multiple-definition>
    )
else()
    target_link_libraries(libclamunrar PRIVATE bcrypt)
endif()

# libclamunrar_iface
add_library(libclamunrar_iface SHARED
    ${CLAMAV_DIR}/libclamunrar_iface/unrar_iface.cpp
    ${CLAMWIN_DIR}/resources/libclamunrar_iface.rc
    ${CLAMWIN_DIR}/libclamunrar_iface.def
)

set_target_properties(libclamunrar_iface PROPERTIES DEFINE_SYMBOL "" PREFIX "" DEBUG_POSTFIX "" OUTPUT_NAME libclamunrar_iface)
target_include_directories(libclamunrar_iface PRIVATE ${UNRAR_INCLUDES} ${CLAMWIN_DIR}/include)
target_compile_definitions(libclamunrar_iface PRIVATE ${UNRAR_DEFINES})
target_link_libraries(libclamunrar_iface PRIVATE libclamunrar)

list(APPEND CLAMAV_INSTALL_TARGETS libclamunrar libclamunrar_iface)

install(FILES ${UNRAR_DIR}/license.txt DESTINATION ${CMAKE_INSTALL_PREFIX}/copyright RENAME UnRAR.txt)
