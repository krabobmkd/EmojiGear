cmake_minimum_required(VERSION 3.10)
project(emojinames C)
set(CMAKE_C_STANDARD 11)

# Static library: emoji suggestions from typed letters, and emoji names.
add_library(emojinames STATIC emojinames.c)
target_include_directories(emojinames PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(emojinames PRIVATE -Wall -O2)
if(AMIGA)
    target_compile_options(emojinames PRIVATE -mcpu=68020)
endif()

# Shell tool to try an index: testemojinames en.emojidx hear
add_executable(testemojinames tests/testemojinames.c)
target_link_libraries(testemojinames PRIVATE emojinames)
