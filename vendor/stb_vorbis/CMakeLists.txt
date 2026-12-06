add_library(stb_vorbis STATIC stb_vorbis.c)
add_library(stb_vorbis::stb_vorbis ALIAS stb_vorbis)
target_include_directories(stb_vorbis PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(stb_vorbis PRIVATE ${TOOLCHAIN_NO_WARNING_OPTIONS})
