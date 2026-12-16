#pragma once

#include "IClock.hpp"
#include "esp_timer.h"
#include <cstdint>

namespace hal
{
    class Esp32Clock final : public hal::IClock
    {
    public:
        [[nodiscard]] uint32_t nowMs() const noexcept override
        {
            return static_cast<uint32_t>(esp_timer_get_time() / 1000);
        }
    };
}