# src/protocol/CMakeLists.txt
add_library(protocol STATIC
    KafkaRequest.cpp
    KafkaResponse.cpp
)

target_include_directories(protocol
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(protocol
    PUBLIC
        cxx_std_23
)
