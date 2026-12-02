file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

add_library(act_driver ${sources})

target_link_libraries(act_driver PUBLIC
        act_common
        act_hir
        act_lexer
        act_lir
        act_parser
        act_source_prep
)