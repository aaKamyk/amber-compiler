file(GLOB sources CONFIGURE_DEPENDS "*.cpp")

add_library(act_source_prep ${sources})

target_link_libraries(act_source_prep PUBLIC act_common)