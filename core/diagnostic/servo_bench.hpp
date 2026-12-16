#pragma once

#include <span>
#include "driver/sts_bus.hpp"
#include "driver/sts_servo.hpp"

namespace diag
{
    using DelayMsFn = void (*)(uint32_t);

    class ServoBench
    {
    private:
        void printTelemetry(sts::StsServo &servo) noexcept;

        sts::StsBus &bus_;
        std::span<sts::StsServo> servos_;
        DelayMsFn delay_ms_;

    public:
        ServoBench(sts::StsBus &bus, std::span<sts::StsServo> servos, DelayMsFn delay_fn) noexcept;

        bool assignId(uint8_t current_id, uint8_t new_id) noexcept;
        // full run ping -> one run -> syncWrite -> free rotate
        void runFullCheck() noexcept;
    };
}