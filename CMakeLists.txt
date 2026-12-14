cmake_minimum_required(VERSION 3.25)
project(check LANGUAGES CXX)

find_package(nlohmann_json 3.11 CONFIG QUIET)
if(NOT TARGET nlohmann_json::nlohmann_json)
    include(FetchContent)
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

add_executable(check src/main.cpp)
target_compile_features(check PRIVATE cxx_std_23)
target_include_directories(check PRIVATE src)
target_link_libraries(check PRIVATE nlohmann_json::nlohmann_json)

if(WIN32)
    target_sources(check PRIVATE src/platform/windows.cpp)
    target_link_libraries(check PRIVATE user32)
elseif(APPLE)
    enable_language(OBJCXX)
    target_sources(check PRIVATE src/platform/macos.mm)
    set_target_properties(check PROPERTIES OBJCXX_STANDARD 23 OBJCXX_STANDARD_REQUIRED YES)
    target_link_libraries(check PRIVATE
        "-framework AppKit"
        "-framework ApplicationServices"
    )
elseif(UNIX)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(X11_XRANDR QUIET IMPORTED_TARGET x11 xrandr)
    endif()
    if(TARGET PkgConfig::X11_XRANDR)
        target_sources(check PRIVATE src/platform/linux.cpp)
        target_link_libraries(check PRIVATE PkgConfig::X11_XRANDR)
    else()
        target_sources(check PRIVATE src/platform/unsupported.cpp)
        message(WARNING "X11/XRandR development files not found; display/window commands will be unavailable")
    endif()
else()
    target_sources(check PRIVATE src/platform/unsupported.cpp)
endif()

if(MSVC)
    target_compile_options(check PRIVATE /W4 /permissive-)
else()
    target_compile_options(check PRIVATE -Wall -Wextra -Wpedantic)
endif()
