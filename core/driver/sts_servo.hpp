#pragma once

#include <cstdint>
#include <expected>
#include "sts_bus.hpp"

namespace sts
{

    struct ServoConfig
    {
        uint8_t id = 1;
        uint16_t home_ticks = 2048; // home position 0.0
        float min_deg = -90.0f;
        float max_deg = 90.0f;
        bool inverted = false;
    };

    struct ServoTelemetry
    {
        float angle_deg = 0.0f;
        int16_t speed_raw = 0;
        int16_t load_raw = 0; // detect external influence
        float voltage_v = 0.0f;
        uint8_t temp_c = 0;
    };

    class StsServo
    {
    private:
        [[nodiscard]] uint16_t degToTick(float deg) const noexcept;
        [[nodiscard]] float tickToDeg(uint16_t ticks) const noexcept;

        StsBus &bus_;
        ServoConfig cfg_;

    public:
        StsServo(StsBus &bus, const ServoConfig &cfg) noexcept;

        [[nodiscard]] uint8_t id() const noexcept { return cfg_.id; }
        [[nodiscard]] std::expected<void, BusError> ping() noexcept;
        [[nodiscard]] std::expected<void, BusError> setTorque(bool enable) noexcept;

        // one motion command to tests
        [[nodiscard]] std::expected<void, BusError> setTargetDeg(float deg, uint16_t speed = 0, uint8_t acc = 0) noexcept;

        [[nodiscard]] SyncMotionCmd makeMotionCmd(
            float deg, uint16_t speed = 0, uint8_t acc = 0, uint16_t time_ms = 0) const noexcept;

        [[nodiscard]] std::expected<float, BusError> readAngleDeg() noexcept;
        [[nodiscard]] std::expected<ServoTelemetry, BusError> readTelemetry() noexcept;
    };
}
