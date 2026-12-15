#include "sts_bus.hpp"
#include <array>
#include "IUartHalfDuplex.h"
#include <algorithm>
#include "IClock.hpp"

namespace sts
{
    namespace
    {
        constexpr size_t kTxBufferSize = kPacketOverhead + kMaxPacketParams; // 6 + 32 = 38 байт;
        constexpr size_t kSyncMotionBytesPerServo = 7;                       // Acc(1) + Pos(2) + Time(2) + Speed(2)
        constexpr uint8_t kByteMask = 0xFF;
    }

    std::expected<RxPacket, BusError> StsBus::transact(
        uint8_t id,
        Instruction inst,
        std::span<const uint8_t> params) noexcept
    {
        std::array<uint8_t, kTxBufferSize> tx_buf{};
        const auto packet = buildPacket(id, inst, params, tx_buf);
        if (packet.empty())
        {
            return std::unexpected(BusError::BufferOverflow);
        }

        uart_.flushRx();
        if (uart_.write(packet) != hal::UartError::Ok)
        {
            return std::unexpected(BusError::UartWriteFailed);
        }

        if (id == kBroadcastId)
        {
            return RxPacket{};
        }

        // Локальный парсер на стеке (~36 байт) — состояние не разделяется между вызовами
        PacketParser parser{};
        const uint32_t start_ms = clock_.nowMs();
        while (true)
        {
            const uint32_t elapsed_ms = clock_.nowMs() - start_ms;
            if (elapsed_ms >= timeout_ms_)
            {
                return std::unexpected(BusError::Timeout);
            }

            const uint32_t remaining_ms = timeout_ms_ - elapsed_ms;
            uint8_t byte = 0;
            if (uart_.read(std::span<uint8_t>(&byte, 1), remaining_ms) != hal::UartError::Ok)
            {
                return std::unexpected(BusError::Timeout);
            }

            switch (parser.feed(byte))
            {
            case ParseStatus::InProgress:
                continue;

            case ParseStatus::Complete:
            {
                const RxPacket &rx = parser.packet();
                if (rx.id != id)
                {
                    return std::unexpected(BusError::UnexpectedId);
                }
                if (rx.error != 0)
                {
                    return std::unexpected(BusError::ServoFault);
                }
                return rx;
            }

            case ParseStatus::CheckSumError:
                return std::unexpected(BusError::CrcError);

            case ParseStatus::LengthError:
                return std::unexpected(BusError::LengthError);
            }
        }
    }

    StsBus::StsBus(hal::IUartHalfDuplex &uart, const hal::IClock &clock, uint32_t default_timeout_ms) noexcept : uart_(uart), clock_(clock), timeout_ms_(default_timeout_ms)
    {
    }

    std::expected<void, BusError> StsBus::ping(uint8_t id) noexcept
    {
        auto res = transact(id, Instruction::Ping, {});
        if (!res)
        {
            return std::unexpected(res.error());
        }
        return {};
    }

    std::expected<void, BusError> StsBus::writeReg8(uint8_t id, Reg reg, uint8_t value) noexcept
    {
        const std::array<uint8_t, 2> params = {
            static_cast<uint8_t>(reg),
            value};

        auto res = transact(id, Instruction::Write, params);
        if (!res)
        {
            return std::unexpected(res.error());
        }
        return {};
    }

    std::expected<void, BusError> StsBus::writeReg16(uint8_t id, Reg reg, uint16_t value) noexcept
    {
        const std::array<uint8_t, 3> params = {
            static_cast<uint8_t>(reg),
            static_cast<uint8_t>(value & kByteMask),
            static_cast<uint8_t>((value >> 8) & kByteMask)};
        auto res = transact(id, Instruction::Write, params);
        if (!res)
        {
            return std::unexpected(res.error());
        }
        return {};
    }

    std::expected<uint8_t, BusError> StsBus::readReg8(uint8_t id, Reg reg) noexcept
    {
        const std::array<uint8_t, 2> params = {
            static_cast<uint8_t>(reg),
            1};

        auto res = transact(id, Instruction::Read, params);
        if (!res)
        {
            return std::unexpected(res.error());
        }
        if (res->param_count < 1)
        {
            return std::unexpected(BusError::LengthError);
        }
        return res->params[0];
    }

    std::expected<uint16_t, BusError> StsBus::readReg16(uint8_t id, Reg reg) noexcept
    {
        std::array<uint8_t, 2> buf{};
        auto res = readBlock(id, reg, buf);
        if (!res)
        {
            return std::unexpected(res.error());
        }
        return static_cast<uint16_t>(buf[0]) |
               (static_cast<uint16_t>(buf[1]) << 8);
    }

    std::expected<void, BusError> StsBus::readBlock(
        uint8_t id, Reg start_reg, std::span<uint8_t> out_data) noexcept
    {
        if (out_data.empty() || out_data.size() > kMaxPacketParams)
        {
            return std::unexpected(BusError::InvalidArgument);
        }

        const std::array<uint8_t, 2> params = {
            static_cast<uint8_t>(start_reg),
            static_cast<uint8_t>(out_data.size())};
        auto res = transact(id, Instruction::Read, params);
        if (!res)
        {
            return std::unexpected(res.error());
        }
        if (res->param_count < out_data.size())
        {
            return std::unexpected(BusError::LengthError);
        }

        std::copy_n(res->params.begin(), out_data.size(), out_data.begin());
        return {};
    }

    std::expected<void, BusError> StsBus::syncWriteMotion(std::span<const SyncMotionCmd> commands) noexcept
    {
        if (commands.empty())
        {
            return {};
        }

        const size_t params_len = 2 + commands.size() * (1 + kSyncMotionBytesPerServo);
        if (params_len > kMaxPacketParams)
        {
            return std::unexpected(BusError::BufferOverflow);
        }

        std::array<uint8_t, kMaxPacketParams> params{};
        params[0] = static_cast<uint8_t>(Reg::Acceleration);
        params[1] = static_cast<uint8_t>(kSyncMotionBytesPerServo);

        size_t idx = 2;
        for (const auto &cmd : commands)
        {
            params[idx++] = cmd.id;
            params[idx++] = cmd.acc;
            params[idx++] = static_cast<uint8_t>(cmd.position & 0xFF);
            params[idx++] = static_cast<uint8_t>((cmd.position >> 8) & 0xFF);
            params[idx++] = static_cast<uint8_t>(cmd.time_ms & 0xFF);
            params[idx++] = static_cast<uint8_t>((cmd.time_ms >> 8) & 0xFF);
            params[idx++] = static_cast<uint8_t>(cmd.speed & 0xFF);
            params[idx++] = static_cast<uint8_t>((cmd.speed >> 8) & 0xFF);
        }
        auto res = transact(kBroadcastId, Instruction::SyncWrite, std::span<const uint8_t>(params.data(), params_len));

        if (!res)
        {
            return std::unexpected(res.error());
        }

        return {};
    }
}
