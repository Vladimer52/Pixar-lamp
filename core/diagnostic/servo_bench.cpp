#include "servo_bench.hpp"
#include <array>
#include <cmath>
#include <cstdio>

namespace diag
{

    namespace
    {
        constexpr size_t kMaxBenchServos = 8;
        constexpr float kTwoPI = 6.2831853f;
    }

    void diag::ServoBench::printTelemetry(sts::StsServo &servo) noexcept
    {
        auto telemetry = servo.readTelemetry();
        if (!telemetry)
        {
            std::printf("[BENCH][ID %u] Ошибка телеметрии: %u\n",
                        servo.id(), static_cast<unsigned>(telemetry.error()));
            return;
        }
        std::printf("[BENCH][ID %u] Угол: %6.1f° | Скор: %5d | Нагр: %5d | U: %.1f В | T: %u °C\n",
                    servo.id(),
                    static_cast<double>(telemetry->angle_deg),
                    telemetry->speed_raw,
                    telemetry->load_raw,
                    static_cast<double>(telemetry->voltage_v),
                    telemetry->temp_c);
    }

    diag::ServoBench::ServoBench(sts::StsBus &bus, std::span<sts::StsServo> servos, DelayMsFn delay_fn) noexcept : bus_(bus), servos_(servos), delay_ms_(delay_fn)
    {
    }

    bool diag::ServoBench::assignId(uint8_t current_id, uint8_t new_id) noexcept
    {
        std::printf("[BENCH] Смена ID: %u -> %u\n", current_id, new_id);
        if (!bus_.writeReg8(current_id, sts::Reg::LockEprom, 0))
            return false;
        if (!bus_.writeReg8(current_id, sts::Reg::Id, new_id))
            return false;
        if (!bus_.writeReg8(new_id, sts::Reg::LockEprom, 1))
            return false;
        std::printf("[BENCH] ID %u успешно сохранён в EPROM\n", new_id);
        return true;
    }

    void ServoBench::runFullCheck() noexcept
    {
        if (servos_.empty() || servos_.size() > kMaxBenchServos || delay_ms_ == nullptr)
        {
            return;
        }

        std::array<bool, kMaxBenchServos> online{};
        size_t found = 0;

        for (size_t i = 0; i < servos_.size(); ++i)
        {
            if (servos_[i].ping())
            {
                online[i] = true;
                ++found;
                std::printf("[BENCH] ID %u: ONLINE\n", servos_[i].id());
                printTelemetry(servos_[i]);
            }
            else
            {
                std::printf("[BENCH] ID %u: offline\n", servos_[i].id());
            }
        }

        if (found == 0)
        {
            std::printf("[BENCH] Активных серв не найдено.\n");
            return;
        }

        // 1. Одиночный тест первой найденной оси
        for (size_t i = 0; i < servos_.size(); ++i)
        {
            if (!online[i])
                continue;
            (void)servos_[i].setTorque(true);
            constexpr std::array<float, 4> targets = {0.0f, 30.0f, -30.0f, 0.0f};
            for (float deg : targets)
            {
                (void)servos_[i].setTargetDeg(deg, 800, 30);
                delay_ms_(1000);
                printTelemetry(servos_[i]);
            }
            break;
        }

        // 2. Синхронная синусоида (SyncWrite) для всех найденных осей
        for (size_t i = 0; i < servos_.size(); ++i)
        {
            if (online[i])
                (void)servos_[i].setTorque(true);
        }

        for (int step = 0; step <= 100; ++step)
        {
            const float angle = 25.0f * std::sin((static_cast<float>(step) / 100.0f) * kTwoPI);
            std::array<sts::SyncMotionCmd, kMaxBenchServos> cmds{};
            size_t count = 0;

            for (size_t i = 0; i < servos_.size(); ++i)
            {
                if (online[i])
                {
                    cmds[count++] = servos_[i].makeMotionCmd(angle, 0, 0, 20);
                }
            }
            (void)bus_.syncWriteMotion(std::span<const sts::SyncMotionCmd>(cmds.data(), count));
            delay_ms_(20);
        }

        // 3. Снятие удержания для проверки энкодеров руками
        std::printf("[BENCH] Torque OFF. Чтение позиций в свободном режиме...\n");
        for (size_t i = 0; i < servos_.size(); ++i)
        {
            if (online[i])
                (void)servos_[i].setTorque(false);
        }

        while (true)
        {
            for (size_t i = 0; i < servos_.size(); ++i)
            {
                if (online[i])
                    printTelemetry(servos_[i]);
            }
            delay_ms_(500);
        }
    }
}
