file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

add_library(act_parser ${sources})

target_link_libraries(act_parser PUBLIC
        act_common
        act_utils
        act_lexer
)