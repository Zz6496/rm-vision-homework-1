cmake_minimum_required(VERSION 3.16)

project(vision_homework LANGUAGES CXX)

# No COMPONENTS list: OpenCV 5 splits "geometry" into its own module while 4.x
# keeps minAreaRect in imgproc, so requesting components explicitly breaks one
# of the two versions. Linking all found modules keeps both working.
find_package(OpenCV REQUIRED)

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

