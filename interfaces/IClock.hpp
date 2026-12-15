#pragma once

#include <cstdint>

namespace hal
{
    class IClock
    {
    public:
        virtual ~IClock() = default;
        [[nodiscard]] virtual uint32_t nowMs() const noexcept = 0;
    };
}