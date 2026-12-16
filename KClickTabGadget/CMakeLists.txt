cmake_minimum_required(VERSION 3.10)

enable_language( VASM )
project(KClickTabGadget C)

set(CMAKE_C_STANDARD 11)

list(APPEND AMIGA_COMPILER_OPTIONS -save-temps -Wall)
list(APPEND AMIGA_COMPILER_OPTIONS -mcpu=68020 -O2 )

set(LIBNAME "kclicktab.gadget")

add_executable(${LIBNAME}
    libinit.s
    class_kclicktab_lib.c
    class_kclicktab_dispatch.c
    class_kclicktab_nodes.c
    class_kclicktab_attribs.c
    class_kclicktab_layout.c
    class_kclicktab_bevel.c
    class_kclicktab_render.c
    class_kclicktab_input.c
    class_kclicktab_chooser.c
    class_kclicktab_page.c
)

target_link_options(${LIBNAME} PRIVATE -ffreestanding -nostartfiles -Wl,-e,__start
    -Wl,-T,${CMAKE_CURRENT_SOURCE_DIR}/amiga_library.ld)

target_include_directories(${LIBNAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../sdk/include)

target_compile_options(${LIBNAME} PRIVATE -fomit-frame-pointer ${AMIGA_COMPILER_OPTIONS})
