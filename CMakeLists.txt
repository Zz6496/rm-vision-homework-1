cmake_minimum_required(VERSION 3.16)

project(vision_homework LANGUAGES CXX)

find_package(OpenCV REQUIRED COMPONENTS core imgcodecs imgproc geometry)

add_executable(vision_homework
    src/main.cpp
)

target_compile_features(vision_homework PRIVATE cxx_std_17)
target_include_directories(vision_homework PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(vision_homework PRIVATE ${OpenCV_LIBS})

set_target_properties(vision_homework PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/bin"
)

