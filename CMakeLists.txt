cmake_minimum_required(VERSION 3.16)
project(OsuDownloader LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_WIN32_EXECUTABLE ON)

# Add source files
set(SOURCES
    src/main.cpp
    src/http_client.cpp
    src/validator.cpp
    src/downloader.cpp
    src/gui.cpp
)

set(HEADERS
    src/http_client.hpp
    src/validator.hpp
    src/downloader.hpp
    src/gui.hpp
)

add_executable(OsuDownloader WIN32 ${SOURCES} ${HEADERS})

target_compile_definitions(OsuDownloader PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0601
)

target_link_libraries(OsuDownloader PRIVATE
    winhttp
    comctl32
    shell32
    shlwapi
    gdi32
    user32
    ole32
    comdlg32
)

if(MSVC)
    target_compile_options(OsuDownloader PRIVATE /W4 /EHsc /utf-8)
endif()