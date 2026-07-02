cmake_minimum_required(VERSION 3.16)

project(weld_fcl_project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(fcl CONFIG REQUIRED)

find_package(nlohmann_json CONFIG QUIET)
if(NOT nlohmann_json_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        nlohmann_json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

add_executable(fcl_step3_demo
    src/main.cpp
    src/collision_checker.cpp
    src/json_io.cpp
)

target_include_directories(fcl_step3_demo
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(TARGET fcl)
    target_link_libraries(fcl_step3_demo PRIVATE fcl)
elseif(TARGET FCL::fcl)
    target_link_libraries(fcl_step3_demo PRIVATE FCL::fcl)
else()
    message(FATAL_ERROR "FCL was found, but no known CMake target was exported. Expected target 'fcl' or 'FCL::fcl'.")
endif()

target_link_libraries(fcl_step3_demo PRIVATE nlohmann_json::nlohmann_json)

if(MSVC)
    target_compile_options(fcl_step3_demo PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(fcl_step3_demo PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    foreach(prefix IN LISTS CMAKE_PREFIX_PATH)
        file(TO_CMAKE_PATH "${prefix}" prefix_cmake)
        if(EXISTS "${prefix_cmake}/bin")
            file(GLOB runtime_dlls CONFIGURE_DEPENDS "${prefix_cmake}/bin/*.dll")
            if(runtime_dlls)
                add_custom_command(TARGET fcl_step3_demo POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        ${runtime_dlls}
                        $<TARGET_FILE_DIR:fcl_step3_demo>
                )
            endif()
        endif()
    endforeach()
endif()
