# src/net/CMakeLists.txt
add_library(net STATIC
    Server.cpp
)

target_include_directories(net
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(net
    PRIVATE
        protocol
)

target_compile_features(net
    PUBLIC
        cxx_std_23
)
