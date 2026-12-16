cmake_minimum_required(VERSION 3.16)

add_library(pixar_core STATIC
    "protocol/sts_protocol.cpp"
    "protocol/sts_parser.cpp"
    "driver/sts_bus.cpp"
    "driver/sts_servo.cpp"
    "diagnostic/servo_bench.cpp"
)

target_include_directories(pixar_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/.."
    "${CMAKE_CURRENT_SOURCE_DIR}/../interfaces"
)

target_compile_features(pixar_core PUBLIC cxx_std_23)

target_compile_options(pixar_core PRIVATE
    -fno-exceptions
    -fno-rtti
    -Wall -Wextra -Wpedantic
)