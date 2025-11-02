# src/CMakeLists.txt
add_subdirectory(protocol)
add_subdirectory(net)

add_executable(kafka main.cpp)

target_link_libraries(kafka
    PRIVATE 
        protocol
        net
)

# Force the executable into the top-level build directory
set_target_properties(kafka PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}  # points to top-level build dir
)
