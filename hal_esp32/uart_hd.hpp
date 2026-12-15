#pragma once

#include "IUartHalfDuplex.h"
#include "driver/uart.h"
#include "driver/gpio.h"
namespace hal
{

    struct UartConfig
    {
        uart_port_t port = UART_NUM_1;
        gpio_num_t tx_pin = GPIO_NUM_17;
        gpio_num_t rx_pin = GPIO_NUM_18;
        gpio_num_t rts_pin = GPIO_NUM_8;
        int baud_rate = 1000000;
        int rx_buf_size = 256;
    };

    class UartHalfDuplex final : public IUartHalfDuplex
    {
    private:
        UartConfig cfg_;
        bool initialized_ = false;

    public:
        explicit UartHalfDuplex(const UartConfig &cfg) noexcept;
        ~UartHalfDuplex() override;
        // запрещаем копирование
        UartHalfDuplex(const UartHalfDuplex &) = delete;
        UartHalfDuplex &operator=(const UartHalfDuplex &) = delete;

        [[nodiscard]] bool init() noexcept;

        UartError write(std::span<const uint8_t> data) override;
        UartError read(std::span<uint8_t> rx_buffer, uint32_t timeout) override;

        void flushRx() override;
    };
}