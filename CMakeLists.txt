cmake_minimum_required(VERSION 3.10)

# Set project name and version
project(SocketCommunication VERSION 1.0)

# Set C standard
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED True)

# Add compilation options
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra")

# Add include directories
include_directories(protocol)

# Create executable
add_executable(socket_comm 
    main.c
    server.c
    client.c
    protocol/crc8.c
    protocol/kfifo.c
    protocol/protocol.c
)

# Link pthread library (multithreading support)
target_link_libraries(socket_comm pthread)

# Set output directory
set_target_properties(socket_comm PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Print some useful information
message(STATUS "Project name: ${PROJECT_NAME}")
message(STATUS "Project version: ${PROJECT_VERSION}")
message(STATUS "C compiler: ${CMAKE_C_COMPILER}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
