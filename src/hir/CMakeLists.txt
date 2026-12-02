file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

add_library(act_hir ${sources})

target_link_libraries(act_hir PUBLIC
        act_common
        act_utils
)