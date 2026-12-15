idf_component_register(
    SRCS
    "main.cpp"
    "uart_hd.cpp"
    INCLUDE_DIRS
    "."
    "../../hal"
    REQUIRES
    driver
    esp_timer
)

target_link_libraries(${COMPONENT_LIB} PRIVATE pixar_core)

target_compile_options(${COMPONENT_LIB} PRIVATE
    -fno-exceptions
    -fno-rtti
    -Wall -Wextra
)