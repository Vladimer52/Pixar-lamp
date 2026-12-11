#pragma once

#include <cstdint>
#include <span>

namespace hal
{
    enum class UartError : uint8_t
    {
        Ok = 0,
        Timeout,
        BusBusy,
        HardwareError
    };

    class IUartHalfDuplex
    {
    public:
        virtual ~IUartHalfDuplex() = default;
        virtual UartError write(std::span<const uint8_t> data) = 0;
        virtual UartError read(std::span<uint8_t> rx_buffer, uint32_t timeout) = 0;
        virtual void flushRx() = 0;
    };
}