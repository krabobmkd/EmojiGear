cmake_minimum_required(VERSION 3.10)

project(EmojiGear C)
set(CMAKE_C_STANDARD 11)



option(UTF8RASTPORT_SHARED "link utf8rastport as amiga shared lib"  ON)
option(UNITEXTEDITOR_SHARED "link utf8rastport as amiga shared lib"  ON)


# Assembler output for debug; picked up by gadget sub-projects via scope
list(APPEND AMIGA_COMPILER_OPTIONS -save-temps -Wall)
list(APPEND AMIGA_COMPILER_OPTIONS -mcpu=68020 -O2 )


set(EMOJIGEAR_SOURCES
#    bdbprintf.c
    boopsimessage.c
    emojigear.c
    boopsimainwindow.c
    closebutton.c
    emojigearsettings.c
    borderscrollers.c
    egmenu.c
    egaction.c
    egpipeinput.c
    eglocale.c
    egsettingsview.c
    egfontsview.c
    tooltypepref.c
    unicodeset.c
    emojibox.c
    egsearchbox.c
    egtabs.c
    egnotify.c
    egappwindow.c
    egkeys.c
    egemojisearch.c
    egstatusbar.c
    egencodings.c
    # charset tables of keymapcodes.library, linked in for load/save
    ../KeymapCodes/kmc_core.c
    ../KeymapCodes/kmc_tables.c
#    egtabs_safe.c
#    egtabs_fallbackclass.c
)

# ---- Sub-libraries -------------------------------------------------------
# Order matters: utf8rastport first, then unitexteditor (uses utf8rastport),
# then unibutton (uses unitexteditor).  AMIGA_COMPILER_OPTIONS is inherited
# by each subdirectory's scope so gadgets pick up the correct CPU flags.
#
# utf8rastport.c includes "bdbprintf.h" which lives in UniTextEditorGadget/.
# That subdirectory is not a cmake target yet when libutf8rastport is
# configured, so we add it as a global directory-scope include.
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../sdk/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../KeymapCodes)


add_subdirectory(../libutf8rastport    ${CMAKE_CURRENT_BINARY_DIR}/libutf8rastport)

add_subdirectory(../UniTextEditorGadget ${CMAKE_CURRENT_BINARY_DIR}/UniTextEditorGadget)
add_subdirectory(../UniButtonGadget    ${CMAKE_CURRENT_BINARY_DIR}/UniButtonGadget)
add_subdirectory(../KClickTabGadget    ${CMAKE_CURRENT_BINARY_DIR}/KClickTabGadget)
# keymap charset detection + 8-bit <-> Unicode, optional at runtime
add_subdirectory(../KeymapCodes        ${CMAKE_CURRENT_BINARY_DIR}/KeymapCodes)

# emoji search by name, for egemojisearch.c
add_subdirectory(../EmojiNames         ${CMAKE_CURRENT_BINARY_DIR}/EmojiNames)

add_subdirectory(../sdk/examples   ${CMAKE_CURRENT_BINARY_DIR}/examples)
#add_subdirectory(../MUImojiGear    ${CMAKE_CURRENT_BINARY_DIR}/MUImojiGear)


# ---- EmojiGear executable ------------------------------------------------

add_executable(EmojiGear ${EMOJIGEAR_SOURCES})

install(TARGETS EmojiGear ARCHIVE DESTINATION bin)

# USE_STATIC_UNITEXTEDITOR and USE_STATIC_UNIBUTTON propagate automatically
# from the gadget targets' PUBLIC compile definitions via link, so they do
# not need to be set here manually.

target_compile_options(EmojiGear PRIVATE
    ${AMIGA_COMPILER_OPTIONS}
)

target_link_libraries(EmojiGear PRIVATE emojinames)

# unitexteditor and unibutton bring utf8rastport transitively, or not is shared
if(NOT UNITEXTEDITOR_SHARED)
 target_link_libraries(EmojiGear PRIVATE unitexteditor unibutton)
endif()

# target_compile_definitions(EmojiGear PRIVATE USE_DEBUG_BDBPRINT=1)
