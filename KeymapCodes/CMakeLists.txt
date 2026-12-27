cmake_minimum_required(VERSION 3.10)

enable_language( VASM )
project(KeymapCodes C)

set(CMAKE_C_STANDARD 11)

# keymapcodes.library: which 8-bit charset MapRawKey() returns, and its
# conversion to Unicode. Optional for UniTextEditor and EmojiGear.
#
# kmc_tables.c is generated: python3 -I tools/mktables.py >kmc_tables.c
# Host test of the tables: see tests/testkmccore.c

set(LIBNAME "keymapcodes.library")

add_executable(${LIBNAME}
    libinit.s
    keymapcodes_lib.c
    keymapcodes.c
    kmc_core.c
    kmc_tables.c
)

# No C runtime: the code calls no libc function. -fno-builtin and
# -fno-tree-loop-distribute-patterns keep GCC from turning loops into
# memset/memcpy calls, which would not link.
target_link_options(${LIBNAME} PRIVATE
    -nostdlib -ffreestanding -nostartfiles -Wl,-e,__start
    -Wl,-T,${CMAKE_CURRENT_SOURCE_DIR}/amiga_library.ld)

target_include_directories(${LIBNAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../sdk/include)

target_compile_options(${LIBNAME} PRIVATE
    -save-temps -Wall -mcpu=68020 -O2
    -fomit-frame-pointer -fno-builtin -fno-tree-loop-distribute-patterns)
