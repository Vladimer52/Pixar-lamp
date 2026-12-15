#include "sts_protocol.hpp"

std::span<const uint8_t> sts::buildPacket(uint8_t id, Instruction inst, std::span<const uint8_t> params, std::span<uint8_t> out_buffer) noexcept
{
    if (params.size() > kMaxPacketParams)
        return {};
    const size_t total_len = kPacketOverhead + params.size(); // FF FF ID LEN INSTR [PARAMS..] CHECK_SUM
    if (out_buffer.size() < total_len)
        return {};

    const uint8_t packet_len = static_cast<uint8_t>(params.size() + kMinPacketLength);

    out_buffer[0] = kHeaderByte;
    out_buffer[1] = kHeaderByte;
    out_buffer[2] = id;
    out_buffer[3] = packet_len;
    out_buffer[4] = static_cast<uint8_t>(inst);

    for (size_t i = 0; i < params.size(); ++i)
    {
        out_buffer[5 + i] = params[i];
    }

    out_buffer[5 + params.size()] = calcChecksum(id, packet_len, static_cast<uint8_t>(inst), params);
    return out_buffer.first(total_len);
}
