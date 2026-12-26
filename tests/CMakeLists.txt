add_library(act_test STATIC
        framework/act_test.cpp
)

target_include_directories(act_test PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/framework
)

target_link_libraries(act_test PUBLIC
        act_common
)

# Collect all unit test files
file(GLOB_RECURSE UNIT_TEST_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/unit/*.cpp
)

add_executable(act_unit_tests
        main.cpp
        ${UNIT_TEST_SOURCES}
)

target_link_libraries(act_unit_tests PRIVATE
        act_test
        act_driver
        act_hir
        act_lexer
        act_lib
        act_lir
        act_parser
        act_source_prep
        act_utils
)

add_test(NAME unit_tests COMMAND act_unit_tests)