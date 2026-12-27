cmake_minimum_required(VERSION 3.10)

project(UniTests C)

set(CMAKE_C_STANDARD 11)

list(APPEND AMIGA_COMPILER_OPTIONS -save-temps -mcpu=68020 -O2 )

add_executable(TestUtf8DrawText testutf8drawtext.c )
target_include_directories(TestUtf8DrawText PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../include)
target_compile_options(TestUtf8DrawText PRIVATE ${AMIGA_COMPILER_OPTIONS} )


# add_executable(testgadget testgadget.c )
# target_include_directories(testgadget PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../include)
# target_compile_options(testgadget PRIVATE ${AMIGA_COMPILER_OPTIONS} )

# add_executable(testoffscreenbm
#     testoffscreenbm.c
#     ${CMAKE_CURRENT_SOURCE_DIR}/../../UniButtonGadget/offscreenbm.c
# )
# target_include_directories(testoffscreenbm PUBLIC
#     ${CMAKE_CURRENT_SOURCE_DIR}
#     ${CMAKE_CURRENT_SOURCE_DIR}/../include
# )
# target_compile_options(testoffscreenbm PRIVATE ${AMIGA_COMPILER_OPTIONS} )

add_executable(testunibutton testunibutton.c)
target_include_directories(testunibutton PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)
target_compile_options(testunibutton PRIVATE ${AMIGA_COMPILER_OPTIONS} )

add_executable(testkclicktab testkclicktab.c)
target_include_directories(testkclicktab PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)
target_compile_options(testkclicktab PRIVATE ${AMIGA_COMPILER_OPTIONS} )

add_executable(testkclicktabpages testkclicktabpages.c)
target_include_directories(testkclicktabpages PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
)
target_compile_options(testkclicktabpages PRIVATE ${AMIGA_COMPILER_OPTIONS} -Wall)

# prints what the system tells about the MapRawKey() 8-bit charset
add_executable(testcharsetprobe testcharsetprobe.c)
target_compile_options(testcharsetprobe PRIVATE ${AMIGA_COMPILER_OPTIONS} -Wall)


# MUI SDK path – adjust if your MUI headers are elsewhere
set(MUI_INCLUDE_DIR "/home/krabob/Code/Amiga/MUI-5.0-20210831-os3/SDK/MUI/C/include"
    CACHE PATH "Path to MUI 5.0 C include directory")

add_executable(testMUIUniTextEditor testMUIUniTextEditor.c)
target_include_directories(testMUIUniTextEditor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${MUI_INCLUDE_DIR}
)
target_compile_options(testMUIUniTextEditor PRIVATE ${AMIGA_COMPILER_OPTIONS} )


# ogles2.library SDK (OpenGL ES 2 for PiStorm + Pi 4). Without it, the example is skipped.
set(OGLES2_SDK "${CMAKE_CURRENT_SOURCE_DIR}/../../../amigacommonlibs/extrasdk/ogles2"
    CACHE PATH "Path to the ogles2.library SDK")

if(EXISTS "${OGLES2_SDK}/include/proto/ogles2.h")
    add_executable(testogles2christmas testogles2christmas.c)
    target_include_directories(testogles2christmas PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
        ${OGLES2_SDK}/include
    )
    # ogles2 needs a PiStorm, so there is always a fast CPU and a FPU.
    # -fbbb=... without "e": that pass of gcc 6.5 breaks float to int conversions.
    # -fno-builtin-...: else gcc merges sinf+cosf in cexpf, missing in the libc.
    target_compile_options(testogles2christmas PRIVATE -m68060 -mhard-float -O2
        -fbbb=abcfhilmnprsz0 -fno-builtin-sinf -fno-builtin-cosf -Wall)
    target_link_options(testogles2christmas PRIVATE -m68060 -mhard-float)
    target_link_libraries(testogles2christmas PRIVATE -L${OGLES2_SDK}/lib ogles2 m)
else()
    message(STATUS "ogles2 SDK not found in ${OGLES2_SDK}: testogles2christmas is not built")
endif()
