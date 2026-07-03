cmake_minimum_required(VERSION 3.16)

project(weld_fcl_project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(fcl CONFIG REQUIRED)

find_package(assimp CONFIG QUIET)
if(NOT assimp_FOUND)
    find_package(assimp QUIET)
endif()
if(NOT assimp_FOUND)
    message(WARNING "Assimp was not found. Mesh loading will use the built-in ASCII STL/OBJ fallback for local samples. Install Assimp and pass its prefix via CMAKE_PREFIX_PATH to enable the Assimp loader.")
endif()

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

set(WELD_FCL_DEMO_SOURCES
    src/main.cpp
    src/cli_options.cpp
    src/config_validator.cpp
    src/diagnostics.cpp
    src/collision_checker.cpp
    src/json_io.cpp
    src/mesh_loader.cpp
)

function(configure_weld_fcl_demo target_name)
    add_executable(${target_name} ${WELD_FCL_DEMO_SOURCES})

    target_include_directories(${target_name}
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    if(TARGET fcl)
        target_link_libraries(${target_name} PRIVATE fcl)
    elseif(TARGET FCL::fcl)
        target_link_libraries(${target_name} PRIVATE FCL::fcl)
    else()
        message(FATAL_ERROR "FCL was found, but no known CMake target was exported. Expected target 'fcl' or 'FCL::fcl'.")
    endif()

    target_link_libraries(${target_name} PRIVATE nlohmann_json::nlohmann_json)

    if(assimp_FOUND)
        target_compile_definitions(${target_name} PRIVATE WELD_FCL_HAS_ASSIMP)
        if(TARGET assimp::assimp)
            target_link_libraries(${target_name} PRIVATE assimp::assimp)
        elseif(TARGET assimp)
            target_link_libraries(${target_name} PRIVATE assimp)
        else()
            target_link_libraries(${target_name} PRIVATE ${ASSIMP_LIBRARIES})
            target_include_directories(${target_name} PRIVATE ${ASSIMP_INCLUDE_DIRS})
        endif()
    endif()

    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(WIN32)
        foreach(prefix IN LISTS CMAKE_PREFIX_PATH)
            file(TO_CMAKE_PATH "${prefix}" prefix_cmake)
            if(EXISTS "${prefix_cmake}/bin")
                file(GLOB runtime_dlls CONFIGURE_DEPENDS "${prefix_cmake}/bin/*.dll")
                if(runtime_dlls)
                    add_custom_command(TARGET ${target_name} POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            ${runtime_dlls}
                            $<TARGET_FILE_DIR:${target_name}>
                    )
                endif()
            endif()
        endforeach()
    endif()
endfunction()

configure_weld_fcl_demo(fcl_step5_demo)
configure_weld_fcl_demo(fcl_step4_demo)
configure_weld_fcl_demo(fcl_step6_demo)
