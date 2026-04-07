cmake_minimum_required(VERSION 3.15)
project(Chess CXX)

# Tell CMake we require C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find the library Conan downloaded
find_package(fmt REQUIRED)

# Create the executable
add_executable(chess src/main.cpp src/engine.cpp)

# Header files directory
target_include_directories(chess PRIVATE include/)

# Link the library to the executable
target_link_libraries(chess PRIVATE fmt::fmt)
