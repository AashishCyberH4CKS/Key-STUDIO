# BuildLame.cmake - Builds libmp3lame as a shared library (LGPL v2 compliant)

set(LAME_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/lame")

if(NOT EXISTS "${LAME_ROOT}/include/lame.h")
    message(FATAL_ERROR "LAME source not found at ${LAME_ROOT}. Run scripts/setup.ps1 first.")
endif()

# Copy configMS.h -> config.h in binary dir
set(LAME_CONFIG_DIR "${CMAKE_CURRENT_BINARY_DIR}/lame_config")
file(MAKE_DIRECTORY "${LAME_CONFIG_DIR}")
configure_file("${LAME_ROOT}/configMS.h" "${LAME_CONFIG_DIR}/config.h" COPYONLY)

# Filter lame.def to encoder-only symbols (since mpglib decoder is omitted)
file(STRINGS "${LAME_ROOT}/include/lame.def" LAME_DEF_LINES)
set(LAME_ENCODER_DEF_CONTENT "")
foreach(line IN LISTS LAME_DEF_LINES)
    if(NOT line MATCHES "^(hip_|lame_decode)")
        string(APPEND LAME_ENCODER_DEF_CONTENT "${line}\n")
    endif()
endforeach()
file(WRITE "${LAME_CONFIG_DIR}/lame_encoder.def" "${LAME_ENCODER_DEF_CONTENT}")

set(LAME_SOURCES
    "${LAME_ROOT}/libmp3lame/bitstream.c"
    "${LAME_ROOT}/libmp3lame/encoder.c"
    "${LAME_ROOT}/libmp3lame/fft.c"
    "${LAME_ROOT}/libmp3lame/gain_analysis.c"
    "${LAME_ROOT}/libmp3lame/id3tag.c"
    "${LAME_ROOT}/libmp3lame/lame.c"
    "${LAME_ROOT}/libmp3lame/newmdct.c"
    "${LAME_ROOT}/libmp3lame/presets.c"
    "${LAME_ROOT}/libmp3lame/psymodel.c"
    "${LAME_ROOT}/libmp3lame/quantize.c"
    "${LAME_ROOT}/libmp3lame/quantize_pvt.c"
    "${LAME_ROOT}/libmp3lame/reservoir.c"
    "${LAME_ROOT}/libmp3lame/set_get.c"
    "${LAME_ROOT}/libmp3lame/tables.c"
    "${LAME_ROOT}/libmp3lame/takehiro.c"
    "${LAME_ROOT}/libmp3lame/util.c"
    "${LAME_ROOT}/libmp3lame/vbrquantize.c"
    "${LAME_ROOT}/libmp3lame/VbrTag.c"
    "${LAME_ROOT}/libmp3lame/version.c"
    "${LAME_ROOT}/libmp3lame/vector/xmm_quantize_sub.c"
    "${LAME_CONFIG_DIR}/lame_encoder.def"
)

add_library(mp3lame SHARED ${LAME_SOURCES})
set_target_properties(mp3lame PROPERTIES OUTPUT_NAME "libmp3lame")

target_include_directories(mp3lame
    PUBLIC
        "${LAME_ROOT}/include"
    PRIVATE
        "${LAME_CONFIG_DIR}"
        "${LAME_ROOT}/libmp3lame"
)

target_compile_definitions(mp3lame
    PRIVATE
        HAVE_CONFIG_H
        _CRT_SECURE_NO_WARNINGS
        _CRT_NONSTDC_NO_DEPRECATE
        TAKEHIRO_IEEE754_HACK
        FLOAT8=float
        REAL_IS_FLOAT=1
)

if(MSVC)
    target_compile_options(mp3lame PRIVATE /W0)
endif()
