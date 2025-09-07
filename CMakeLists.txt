cmake_minimum_required(VERSION 3.20)
project(TradingSimulator VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard - try C++20 first, fall back to C++17
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Check if C++20 is supported
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag("-std=c++20" COMPILER_SUPPORTS_CXX20)
if(NOT COMPILER_SUPPORTS_CXX20)
    message(STATUS "C++20 not supported, falling back to C++17")
    set(CMAKE_CXX_STANDARD 17)
endif()

# Windows-specific settings
if(WIN32)
    # Enable parallel processing
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP")
    
    # Set Windows version
    add_definitions(-D_WIN32_WINNT=0x0A00)
    
    # Compiler flags for performance
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2 /Ob2 /Oi /Ot /Oy /GL /arch:AVX2 /DNDEBUG")
    
    # Link time optimization
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /LTCG")
    
    # Disable some warnings
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W3")
else()
    # Linux/Unix flags
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native -mtune=native -flto")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -DNDEBUG")
endif()

# Find required packages
find_package(Boost REQUIRED COMPONENTS system thread chrono)
find_package(Threads REQUIRED)

# Include directories
include_directories(include)
include_directories(third_party)

# Source files
file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "include/*.h" "include/*.hpp")

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(${PROJECT_NAME} 
    ${Boost_LIBRARIES}
    Threads::Threads
)

# Windows-specific linking
if(WIN32)
    target_link_libraries(${PROJECT_NAME} ws2_32)
endif()

# Compiler-specific options
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
    # Disable specific warnings
    target_compile_options(${PROJECT_NAME} PRIVATE /wd4996 /wd4267 /wd4244)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Enable testing
enable_testing()
add_subdirectory(tests)

# Installation
install(TARGETS ${PROJECT_NAME} DESTINATION bin)