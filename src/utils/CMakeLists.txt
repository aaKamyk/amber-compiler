file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

add_library(act_utils ${sources})

target_link_libraries(act_utils PUBLIC
        act_common
        act_source_prep
)