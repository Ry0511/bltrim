cmake_minimum_required(VERSION 4.0)
project(
    bltrim
    VERSION 0.1.0
    LANGUAGES CXX C
)

include(FetchContent)
FetchContent_Declare(
    blcore
    GIT_REPOSITORY https://github.com/Ry0511/blcore.git
    GIT_TAG v0.2.1
)
FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.5.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(blcore tomlplusplus)

add_subdirectory(vendor/lame)
add_subdirectory(vendor/stb_vorbis)

file(GLOB_RECURSE BLTRIM_SOURCE_LIST CONFIGURE_DEPENDS src/bltrim/*.cpp src/bltrim/*.h)

add_library(bltrim SHARED ${BLTRIM_SOURCE_LIST})
target_include_directories(bltrim PRIVATE src)
target_link_libraries(bltrim PRIVATE blcore::blcore tomlplusplus::tomlplusplus lame::lame stb_vorbis::stb_vorbis)
target_compile_definitions(
    bltrim
    PRIVATE
    BLTRIM_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    BLTRIM_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    BLTRIM_VERSION_PATCH=${PROJECT_VERSION_PATCH}
)

if(MSVC)
    target_compile_options(bltrim PRIVATE /W4 /EHsc /utf-8)
endif()

install(TARGETS bltrim RUNTIME DESTINATION .)
install(FILES bltrim.toml DESTINATION .)

if(MSVC)
    install(FILES $<TARGET_PDB_FILE:bltrim> DESTINATION . OPTIONAL)
endif()
