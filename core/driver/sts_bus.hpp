#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "IUartHalfDuplex.h"
#include "protocol/sts_parser.hpp"
#include "protocol/sts_protocol.hpp"
#include "IClock.hpp"

namespace sts
{
    enum class BusError : uint8_t
    {
        UartWriteFailed,
        Timeout,
        CrcError,
        LengthError,
        UnexpectedId,
        ServoFault,
        BufferOverflow,
        InvalidArgument,
    };

    struct SyncMotionCmd
    {
        uint8_t id = 0;
        uint16_t position = 2048; // 0..4095
        uint16_t time_ms = 0;     // drive to speed
        uint16_t speed = 0;       // 0 - max speed
        uint8_t acc = 0;          // 0 .. 254
    };

    class StsBus
    {
    private:
        [[nodiscard]] std::expected<RxPacket, BusError> transact(
            uint8_t id,
            Instruction inst,
            std::span<const uint8_t> params) noexcept;
        hal::IUartHalfDuplex &uart_;
        const hal::IClock &clock_;
        uint32_t timeout_ms_;

    public:
        explicit StsBus(hal::IUartHalfDuplex &uart, const hal::IClock &clock, uint32_t default_timeout_ms = 10) noexcept;

        [[nodiscard]] std::expected<void, BusError> readBlock(
            uint8_t id, Reg start_reg, std::span<uint8_t> out_data) noexcept;

        [[nodiscard]] std::expected<void, BusError> ping(uint8_t id) noexcept;
        [[nodiscard]] std::expected<void, BusError> writeReg8(uint8_t id, Reg reg, uint8_t value) noexcept;
        [[nodiscard]] std::expected<void, BusError> writeReg16(uint8_t id, Reg reg, uint16_t value) noexcept;
        [[nodiscard]] std::expected<uint8_t, BusError> readReg8(uint8_t id, Reg reg) noexcept;
        [[nodiscard]] std::expected<uint16_t, BusError> readReg16(uint8_t id, Reg reg) noexcept;

        // одновременная запись для пачки команд
        [[nodiscard]] std::expected<void, BusError> syncWriteMotion(
            std::span<const SyncMotionCmd> commands) noexcept;
    };
}