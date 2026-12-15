#pragma once
#include "sts_protocol.hpp"
#include <array>
#include <cstdint>
#include <span>

namespace sts
{
    enum class ParseStatus : uint8_t
    {
        InProgress,
        Complete,
        CheckSumError,
        LengthError,
    };
    struct RxPacket
    {
        uint8_t id = 0;
        uint8_t error = 0;
        std::array<uint8_t, kMaxPacketParams> params{};
        uint8_t param_count = 0;

        [[nodiscard]] std::span<const uint8_t> paramsSpan() const noexcept
        {
            return std::span<const uint8_t>(params.data(), param_count);
        }
    };

    class PacketParser
    {
    private:
        enum class State : uint8_t
        {
            WaitHeader1,
            WaitHeader2,
            WaitId,
            WaitLength,
            WaitError,
            ReadParams,
            VerifyChecksum,
        };
        State state_ = State::WaitHeader1;
        uint8_t raw_length_ = 0;
        uint8_t param_idx_ = 0;
        RxPacket packet_{};

    public:
        void reset() noexcept;
        [[nodiscard]] ParseStatus feed(uint8_t byte) noexcept;
        [[nodiscard]] const RxPacket &packet() const noexcept;
    };
}