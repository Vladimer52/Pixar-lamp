idf_component_register(
    SRCS
    "main.cpp"
    "uart_hd.cpp"

    # Добавляй сюда .cpp из core по мере появления:
    # "../../core/protocol/sts_protocol.cpp"
    # "../../core/driver/sts_bus.cpp"
    INCLUDE_DIRS
    "."
    "../../core"
    "../../hal"
    "../../StsServo"
    REQUIRES
    driver
    esp_timer
)

target_compile_options(${COMPONENT_LIB} PRIVATE
    -std=gnu++23
    -fno-exceptions
    -fno-rtti
    -Wall -Wextra
)