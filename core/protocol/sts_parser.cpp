#include "sts_parser.hpp"
#include "sts_protocol.hpp"

namespace sts
{
    void PacketParser::reset() noexcept
    {
        state_ = State::WaitHeader1;
        raw_length_ = 0;
        param_idx_ = 0;
        packet_ = {};
    }

    ParseStatus PacketParser::feed(uint8_t byte) noexcept
    {
        switch (state_)
        {
        case State::WaitHeader1:
            if (byte == 0xFF)
            {
                state_ = State::WaitHeader2;
            }
            return ParseStatus::InProgress;

        case State::WaitHeader2:
            if (byte == 0xFF)
            {
                state_ = State::WaitId;
            }
            else
            {
                reset(); // false start
            }
            return ParseStatus::InProgress;

        case State::WaitId:
            if (byte == 0xFF)
            {
                return ParseStatus::InProgress;
            }
            packet_.id = byte;
            state_ = State::WaitLength;
            return ParseStatus::InProgress;

        case State::WaitLength:
            if ((byte < 2) || (byte - 2) > packet_.params.size())
            {
                reset();
                return ParseStatus::LengthError;
            }
            raw_length_ = byte;
            packet_.param_count = static_cast<uint8_t>(byte - 2);
            param_idx_ = 0;
            state_ = State::WaitError;
            return ParseStatus::InProgress;

        case State::WaitError:
            packet_.error = byte;
            state_ = (packet_.param_count > 0) ? State::ReadParams : State::VerifyChecksum;
            return ParseStatus::InProgress;

        case State::ReadParams:
            packet_.params[param_idx_++] = byte;
            if (param_idx_ >= packet_.param_count)
            {
                state_ = State::VerifyChecksum;
            }
            return ParseStatus::InProgress;
        case State::VerifyChecksum:
            const uint8_t expected = calcChecksum(
                packet_.id, raw_length_, packet_.error, packet_.paramsSpan());
            state_ = State::WaitHeader1;
            return (byte == expected) ? ParseStatus::Complete : ParseStatus::CheckSumError;
        }
    }
}