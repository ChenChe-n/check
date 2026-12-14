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

if(MSVC)
    target_compile_options(check PRIVATE /W4 /permissive-)
else()
    target_compile_options(check PRIVATE -Wall -Wextra -Wpedantic)
endif()
