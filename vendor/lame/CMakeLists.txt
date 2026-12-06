file(GLOB LAME_SOURCE_LIST CONFIGURE_DEPENDS libmp3lame/*.c)

add_library(lame STATIC ${LAME_SOURCE_LIST})
add_library(lame::lame ALIAS lame)
target_include_directories(
    lame
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/libmp3lame
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_definitions(lame PRIVATE HAVE_CONFIG_H _CRT_SECURE_NO_WARNINGS)
target_compile_options(lame PRIVATE ${TOOLCHAIN_NO_WARNING_OPTIONS})
