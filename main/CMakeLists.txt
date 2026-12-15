idf_component_register(
    SRCS
    "main.cpp"
    INCLUDE_DIRS
    "."
    REQUIRES
    hal_esp32
)

target_link_libraries(${COMPONENT_LIB} PRIVATE pixar_core)

target_compile_options(${COMPONENT_LIB} PRIVATE
    -fno-exceptions
    -fno-rtti
    -Wall -Wextra
)