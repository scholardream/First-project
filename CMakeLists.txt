cmake_minimum_required(VERSION 3.16)
project(JustAChessGame VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find SFML
find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

# Optional libtorch for the MCTS neural evaluator (train/inference split).
# Enable with:  cmake -B build -DUSE_LIBTORCH=ON -DCMAKE_PREFIX_PATH=<libtorch>
option(USE_LIBTORCH "Build with libtorch for the MCTS neural evaluator" OFF)
if(USE_LIBTORCH)
    find_package(Torch REQUIRED)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${TORCH_CXX_FLAGS}")
    add_definitions(-DCHESS_WITH_LIBTORCH)
endif()

# Collect sources
file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "src/*.hpp")

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_link_libraries(${PROJECT_NAME} PRIVATE
    sfml-graphics
    sfml-window
    sfml-system
)

if(USE_LIBTORCH)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${TORCH_LIBRARIES})
endif()

# Console app (not a GUI subsystem) so std::cout/std::cerr are visible and the
# `int main()` entry point links correctly. Keep the console for status output.

# Set output directory
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
