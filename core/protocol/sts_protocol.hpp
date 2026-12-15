#pragma once

#include <cstdint>
#include <span>

namespace sts
{

    constexpr uint8_t kHeaderByte = 0xFF;
    constexpr uint8_t kBroadcastId = 0xFE;
    constexpr size_t kPacketOverhead = 6;   // FF FF ID LEN INST [PARAMS...] CHK
    constexpr size_t kMinPacketLength = 2;  // Минимальное поле LEN (INST/ERR + CHK)
    constexpr size_t kMaxPacketParams = 32; // Достаточно для любых запросов и SYNC_WRITE по 4 сервам
    static_assert(kMaxPacketParams <= (255 - kMinPacketLength),
                  "kMaxPacketParams would overflow 8-bit packet length field");

    enum class Instruction : uint8_t
    {
        Ping = 0x01,
        Read = 0x02,
        Write = 0x03,
        RegWrite = 0x04,
        Action = 0x05,
        Reset = 0x06,
        SyncWrite = 0x83,
    };

    enum class Reg : uint8_t
    {
        Id = 0x05,              // EPROM: ID сервы (0..253)
        BaudRate = 0x06,        // EPROM: 0 = 1Mbps
        MinAngleLimit = 0x09,   // EPROM: 2 байта (0..4095)
        MaxAngleLimit = 0x0B,   // EPROM: 2 байта (0..4095)
        TorqueEnable = 0x28,    // SRAM: 1 = вкл, 0 = выкл
        Acceleration = 0x29,    // SRAM: ускорение (0..254)
        GoalPosition = 0x2A,    // SRAM: 2 байта (Little-Endian, 0..4095)
        GoalTime = 0x2C,        // SRAM: 2 байта
        GoalSpeed = 0x2E,       // SRAM: 2 байта (шагов/сек)
        LockEprom = 0x37,       // SRAM: 0 = разблокировать запись в EPROM
        PresentPosition = 0x38, // SRAM (Read-Only): 2 байта
        PresentSpeed = 0x3A,    // SRAM (Read-Only): 2 байта
        PresentLoad = 0x3C,     // SRAM (Read-Only): 2 байта
        PresentVoltage = 0x3E,  // SRAM (Read-Only): 1 байт (0.1 В)
        PresentTemp = 0x3F,     // SRAM (Read-Only): 1 байт (°C)
        Moving = 0x42,          // SRAM (Read-Only): 1 = едет, 0 = стоит
    };

    [[nodiscard]] constexpr uint8_t calcChecksum(uint8_t id, uint8_t length, uint8_t inst_or_err,
                                                 std::span<const uint8_t> params) noexcept
    {
        uint32_t sum = static_cast<uint32_t>(id) + length + inst_or_err;
        for (uint8_t b : params)
        {
            sum += b;
        }
        return static_cast<uint8_t>(~sum & kHeaderByte);
    }

    [[nodiscard]] std::span<const uint8_t> buildPacket(
        uint8_t id,
        Instruction inst,
        std::span<const uint8_t> params,
        std::span<uint8_t> out_buffer) noexcept;
}