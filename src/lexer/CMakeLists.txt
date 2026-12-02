file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

add_library(act_lexer ${sources})

target_link_libraries(act_lexer PUBLIC
        act_common
        act_utils
)