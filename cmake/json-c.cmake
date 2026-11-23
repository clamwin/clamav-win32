set(JSONC_DIR ${3RDPARTY_DIR}/json-c)

set(BUILD_APPS OFF)
set(BUILD_TESTING OFF)

message(STATUS "==== Adding subproject json-c ====")
function(add_jsonc_subdirectory)
    # Preserve the C string escapes in json-c's GNU assembler probe.
    set(CMAKE_POLICY_DEFAULT_CMP0219 NEW)
    add_subdirectory(${JSONC_DIR} EXCLUDE_FROM_ALL)
endfunction()
add_jsonc_subdirectory()

target_compile_options(json-c PRIVATE $<$<C_COMPILER_ID:MSVC>:/wd4244 /wd4267>)

list(APPEND CLAMWIN_INCLUDES ${JSONC_DIR} ${json-c_BINARY_DIR})
list(APPEND CLAMWIN_LIBRARIES json-c)

install(FILES ${JSONC_DIR}/COPYING DESTINATION ${CMAKE_INSTALL_PREFIX}/copyright RENAME json-c.txt)
