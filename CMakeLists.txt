cmake_minimum_required(VERSION 3.28)
project(SimuladorGravitatorio LANGUAGES CXX)

option(SIMULADOR_GRAFICO "Compilar la visualizacion con SFML 3.1.0" ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(SimuladorGravitatorio main.cpp fisica.cpp exportacion.cpp)
if(MSVC)
    target_compile_options(SimuladorGravitatorio PRIVATE /W4 /utf-8)
else()
    target_compile_options(SimuladorGravitatorio PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(SIMULADOR_GRAFICO)
    target_sources(SimuladorGravitatorio PRIVATE visualizacion.cpp)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Compilar SFML como bibliotecas compartidas")
    set(SFML_STATIC_LIBRARIES ON)
    if(BUILD_SHARED_LIBS)
        set(SFML_STATIC_LIBRARIES OFF)
    endif()
    find_package(SFML 3.1.0 EXACT CONFIG QUIET COMPONENTS Graphics)
    if(NOT SFML_FOUND)
        include(FetchContent)
        set(SFML_BUILD_AUDIO OFF CACHE BOOL "Compilar el modulo de audio de SFML")
        set(SFML_BUILD_NETWORK OFF CACHE BOOL "Compilar el modulo de red de SFML")
        FetchContent_Declare(SFML
            GIT_REPOSITORY https://github.com/SFML/SFML.git
            GIT_TAG 3.1.0
            GIT_SHALLOW ON
        )
        FetchContent_MakeAvailable(SFML)
    endif()
    target_compile_definitions(SimuladorGravitatorio PRIVATE SIMULADOR_CON_SFML)
    target_link_libraries(SimuladorGravitatorio PRIVATE SFML::Graphics)
endif()
