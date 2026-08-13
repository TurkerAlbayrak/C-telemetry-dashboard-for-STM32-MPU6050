cmake_minimum_required(VERSION 3.10)
project(GroundStation VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Platform specific sources
if(WIN32)
    set(PLATFORM_SOURCES platform/windows/serial_port_windows.cpp)
else()
    set(PLATFORM_SOURCES platform/linux/serial_port_linux.cpp)
endif()

# Core sources
set(SOURCES
    src/main.cpp
    src/serial_port.cpp
    src/telemetry.cpp
    src/telemetry_parser.cpp
    src/ground_station.cpp
    src/logger.cpp
    ${PLATFORM_SOURCES}
)

add_executable(groundstation ${SOURCES})

target_include_directories(groundstation PRIVATE include)

if(WIN32)
    # setupapi is needed for enumerating COM ports on Windows
    target_link_libraries(groundstation PRIVATE setupapi)
else()
    target_link_libraries(groundstation PRIVATE pthread)
endif()
