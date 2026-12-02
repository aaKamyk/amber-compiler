file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

add_library(act_lir ${sources})

target_link_libraries(act_lir PUBLIC
        act_common
        act_utils
        act_hir
)