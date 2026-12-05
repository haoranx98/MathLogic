cmake_minimum_required(VERSION 3.16)
project(MathLogic LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)

BISON_TARGET(
    FormulaParser
    ${CMAKE_CURRENT_SOURCE_DIR}/parser.y
    ${CMAKE_CURRENT_BINARY_DIR}/parser.cpp
    DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/parser.hpp
)

FLEX_TARGET(
    FormulaLexer
    ${CMAKE_CURRENT_SOURCE_DIR}/lexer.l
    ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp
)

ADD_FLEX_BISON_DEPENDENCY(FormulaLexer FormulaParser)

add_library(tseitin_core STATIC
    tseitin.cpp
    tseitin.h
    ${BISON_FormulaParser_OUTPUTS}
    ${FLEX_FormulaLexer_OUTPUTS}
)
target_include_directories(tseitin_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)

add_executable(MathLogic main.cpp)
target_link_libraries(MathLogic PRIVATE tseitin_core)

enable_testing()
add_executable(test_tseitin tests/test_tseitin.cpp)
target_link_libraries(test_tseitin PRIVATE tseitin_core)
target_compile_definitions(test_tseitin PRIVATE
    MATHLOGIC_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
add_test(NAME tseitin_equisat_tests COMMAND test_tseitin)
