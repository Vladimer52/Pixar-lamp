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

# Подключаем библиотеку core (пути к её заголовкам подтянутся сами)
target_link_libraries(${COMPONENT_LIB} PRIVATE pixar_core)

target_compile_options(${COMPONENT_LIB} PRIVATE
    -std=gnu++23
    -fno-exceptions
    -fno-rtti
    -Wall -Wextra
)