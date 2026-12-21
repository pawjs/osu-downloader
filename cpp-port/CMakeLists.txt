cmake_minimum_required(VERSION 3.25)

project(osu_downloader LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.4 CONFIG REQUIRED COMPONENTS Widgets)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(Threads REQUIRED)

if(NOT WIN32)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(OSU_CURL QUIET IMPORTED_TARGET libcurl>=7.66)
        pkg_check_modules(OSU_ZIP QUIET IMPORTED_TARGET libzip>=1.0)
    endif()
endif()

if(TARGET PkgConfig::OSU_CURL)
    set(OSU_CURL_TARGET PkgConfig::OSU_CURL)
else()
    if(WIN32)
        find_package(CURL CONFIG REQUIRED)
    else()
        find_package(CURL 7.66 REQUIRED)
    endif()
    set(OSU_CURL_TARGET CURL::libcurl)
endif()

if(TARGET PkgConfig::OSU_ZIP)
    set(OSU_ZIP_TARGET PkgConfig::OSU_ZIP)
elseif(WIN32)
    find_package(libzip 1.0 CONFIG REQUIRED)
    set(OSU_ZIP_TARGET libzip::zip)
else()
    # Some Linux libzip CMake exports also require separately packaged CLI tools.
    find_path(OSU_LIBZIP_INCLUDE_DIR NAMES zip.h REQUIRED)
    find_library(OSU_LIBZIP_LIBRARY NAMES zip REQUIRED)
    add_library(osu_libzip UNKNOWN IMPORTED)
    set_target_properties(osu_libzip PROPERTIES
        IMPORTED_LOCATION "${OSU_LIBZIP_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${OSU_LIBZIP_INCLUDE_DIR}"
    )
    set(OSU_ZIP_TARGET osu_libzip)
endif()

add_subdirectory(src)
