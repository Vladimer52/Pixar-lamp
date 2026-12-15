#include "uart_hd.hpp"

#include "freertos/FreeRTOS.h"

namespace hal
{
    UartHalfDuplex::UartHalfDuplex(const UartConfig &cfg) noexcept : cfg_(cfg) {}

    UartHalfDuplex::~UartHalfDuplex()
    {
        if (initialized_)
        {
            uart_driver_delete(cfg_.port);
        }
    }

    bool UartHalfDuplex::init() noexcept
    {
        const uart_config_t uart_cfg{
            .baud_rate = cfg_.baud_rate,
            .data_bits = UART_DATA_8_BITS,
            .parity = UART_PARITY_DISABLE,
            .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
            .rx_flow_ctrl_thresh = 0,
            .source_clk = UART_SCLK_DEFAULT,
            .flags = {},
        };

        if (uart_driver_install(cfg_.port, cfg_.rx_buf_size, 0, 0, nullptr, 0) != ESP_OK)
            return false;
        if (uart_param_config(cfg_.port, &uart_cfg) != ESP_OK)
            return false;
        if (uart_set_pin(cfg_.port, cfg_.tx_pin, cfg_.rx_pin, cfg_.rts_pin, UART_PIN_NO_CHANGE) != ESP_OK)
            return false;
        if (uart_set_mode(cfg_.port, UART_MODE_RS485_HALF_DUPLEX) != ESP_OK)
            return false;

        initialized_ = true;
        return true;
    }

    UartError UartHalfDuplex::write(std::span<const uint8_t> data)
    {
        if (!initialized_ || data.empty())
        {
            return UartError::HardwareError;
        }

        uart_flush_input(cfg_.port); // удаляем старый мусор

        const int written = uart_write_bytes(cfg_.port, data.data(), data.size());
        if (written < 0 || static_cast<size_t>(written) != data.size())
        {
            return UartError::HardwareError;
        }

        if (uart_wait_tx_done(cfg_.port, pdMS_TO_TICKS(10)) != ESP_OK)
        {
            return UartError::Timeout;
        }
        uart_flush_input(cfg_.port);
        return UartError::Ok;
    }
    UartError UartHalfDuplex::read(std::span<uint8_t> rx_buffer, uint32_t timeout)
    {
        if (!initialized_ || rx_buffer.empty())
            return UartError::HardwareError;

        const int len = uart_read_bytes(cfg_.port, rx_buffer.data(), rx_buffer.size(), pdMS_TO_TICKS(timeout));
        if (len < 0)
        {
            return UartError::HardwareError;
        }

        if (static_cast<size_t>(len) < rx_buffer.size())
        {
            return UartError::Timeout;
        }

        return UartError::Ok;
    }
    void UartHalfDuplex::flushRx()
    {
        if (initialized_)
        {
            uart_flush_input(cfg_.port);
        }
    }
}