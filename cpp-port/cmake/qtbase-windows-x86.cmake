# Avoid MSVC C1060 when building the generated time zone data for 32-bit Windows.
function(configure_qtbase_time_zone_source)
    set(source "${CMAKE_CURRENT_SOURCE_DIR}/src/corelib/time/qtimezonelocale.cpp")
    set_property(SOURCE "${source}" TARGET_DIRECTORY Core PROPERTY SKIP_PRECOMPILE_HEADERS ON)
    set_property(SOURCE "${source}" TARGET_DIRECTORY Core APPEND PROPERTY COMPILE_OPTIONS /Od)
endfunction()

cmake_language(DEFER CALL configure_qtbase_time_zone_source)
