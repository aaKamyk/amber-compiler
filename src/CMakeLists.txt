option(BUILD_SHARED_LIBS "Build internal modules as shared libraries" ON)

include(FetchContent)

# Fetch fmt
FetchContent_Declare(
        fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt
        GIT_TAG 11.0.2
)
FetchContent_MakeAvailable(fmt)

# Define a common library
add_library(act_common INTERFACE)
target_include_directories(act_common INTERFACE ${PROJECT_SOURCE_DIR}/src)
target_compile_definitions(act_common INTERFACE $<$<CONFIG:Debug>:ACT_DEBUG>)
target_link_libraries(act_common INTERFACE fmt::fmt)
target_link_options(act_common INTERFACE $<$<PLATFORM_ID:Linux>:-Wl,--no-undefined>)

# Build all modules
add_subdirectory(driver)
add_subdirectory(source-prep)
add_subdirectory(lexer)
add_subdirectory(parser)
add_subdirectory(hir)
add_subdirectory(utils)
add_subdirectory(lir)

# Declare main library
add_library(act_lib INTERFACE)
target_include_directories(act_lib INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(act_lib INTERFACE
        act_common
        act_driver
        act_source_prep
        act_lexer
        act_parser
        act_hir
        act_utils
        act_lir
)

# Declare main executable
add_executable(act main.cpp)
target_link_libraries(act PRIVATE
        act_lib
)