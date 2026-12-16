#include "sts_servo.hpp"
#include <algorithm>
#include <cmath>

namespace sts
{

    namespace
    {
        constexpr float kTicksPerRevolution = 4096.0f;
        constexpr float kDegreesPerRevolution = 360.0f;
        constexpr float kTicksPerDegree = kTicksPerRevolution / kDegreesPerRevolution;
        constexpr uint16_t kMaxEncoderTick = 4095;
    }

    uint16_t StsServo::degToTick(float deg) const noexcept
    {
        // arm angle
        const float clamped = std::clamp(deg, cfg_.min_deg, cfg_.max_deg);
        const float signed_deg = cfg_.inverted ? -clamped : clamped;

        const float raw = static_cast<float>(cfg_.home_ticks) + signed_deg * kTicksPerDegree;
        const long rounded = std::lround(raw);

        return static_cast<uint16_t>(std::clamp<long>(rounded, 0, kMaxEncoderTick));
    }

    float StsServo::tickToDeg(uint16_t ticks) const noexcept
    {
        const float delta_ticks = static_cast<float>(ticks) - static_cast<float>(cfg_.home_ticks);
        const float deg = delta_ticks / kTicksPerDegree;
        return cfg_.inverted ? -deg : deg;
    }

    StsServo::StsServo(StsBus &bus, const ServoConfig &cfg) noexcept : bus_(bus), cfg_(cfg) {}

    std::expected<void, BusError> StsServo::ping() noexcept
    {
        return bus_.ping(cfg_.id);
    }

    std::expected<void, BusError> StsServo::setTorque(bool enable) noexcept
    {
        return bus_.writeReg8(cfg_.id, Reg::TorqueEnable, enable ? 1 : 0);
    }

    std::expected<void, BusError> StsServo::setTargetDeg(float deg, uint16_t speed, uint8_t acc) noexcept
    {
        const auto cmd = makeMotionCmd(deg, speed, acc, 0);
        return bus_.syncWriteMotion(std::span<const SyncMotionCmd>(&cmd, 1));
    }

    SyncMotionCmd StsServo::makeMotionCmd(float deg, uint16_t speed, uint8_t acc, uint16_t time_ms) const noexcept
    {
        return SyncMotionCmd{
            .id = cfg_.id,
            .position = degToTick(deg),
            .time_ms = time_ms,
            .speed = speed,
            .acc = acc};
    }

    std::expected<float, BusError> StsServo::readAngleDeg() noexcept
    {
        auto ticks = bus_.readReg16(cfg_.id, Reg::PresentPosition);
        if (!ticks)
        {
            return std::unexpected(ticks.error());
        }
        return tickToDeg(*ticks);
    }

    std::expected<ServoTelemetry, BusError> StsServo::readTelemetry() noexcept
    {
        // Регистры 0x38..0x3F идут подряд: Pos(2) + Speed(2) + Load(2) + Volt(1) + Temp(1) = 8 байт
        constexpr size_t kTelemetryBlockSize = 8;
        std::array<uint8_t, kTelemetryBlockSize> raw{};

        if (auto res = bus_.readBlock(cfg_.id, Reg::PresentPosition, raw); !res)
        {
            return std::unexpected(res.error());
        }

        auto readU16Le = [](const uint8_t *ptr) -> uint16_t
        {
            return static_cast<uint16_t>(ptr[0]) | (static_cast<uint16_t>(ptr[1]) << 8);
        };

        auto decodeSigned15 = [](uint16_t val) -> int16_t
        {
            const auto mag = static_cast<int16_t>(val & 0x7FFFu);
            return (val & 0x8000u) ? static_cast<int16_t>(-mag) : mag;
        };

        const uint16_t pos_raw = readU16Le(&raw[0]);
        const uint16_t spd_raw = readU16Le(&raw[2]);
        const uint16_t load_raw = readU16Le(&raw[4]);

        return ServoTelemetry{
            .angle_deg = tickToDeg(pos_raw),
            .speed_raw = decodeSigned15(spd_raw),
            .load_raw = decodeSigned15(load_raw),
            .voltage_v = static_cast<float>(raw[6]) * 0.1f,
            .temp_c = raw[7]};
    }
}
