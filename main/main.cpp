#include <cstdint>
#include <array>

#include "diagnostic/servo_bench.hpp"
#include "driver/sts_bus.hpp"
#include "driver/sts_servo.hpp"
#include "hal_esp32/esp32_clock.hpp"
#include "uart_hd.hpp"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace
{
    constexpr const char *kTag = "PIXAR_MAIN";

    constexpr uart_port_t kUartPort = UART_NUM_1;
    constexpr gpio_num_t kTxPin = GPIO_NUM_17;
    constexpr gpio_num_t kRxPin = GPIO_NUM_18;
    constexpr gpio_num_t kRtsPin = GPIO_NUM_8;
    constexpr uint32_t kBaudRate = 1000000;

    //!!!!!!!!
    constexpr bool kRunHardwareBench = true; // test bench or normal mode

    struct SystemContext
    {
        hal::Esp32Clock clock{};
        hal::UartHalfDuplex uart{hal::UartConfig{
            .port = kUartPort,
            .tx_pin = kTxPin,
            .rx_pin = kRxPin,
            .rts_pin = kRtsPin,
            .baud_rate = kBaudRate,
        }};
        sts::StsBus bus{uart, clock, 10};
        std::array<sts::StsServo, 4> servos{{
            sts::StsServo(bus, {.id = 1, .home_ticks = 2048, .min_deg = -90.0f, .max_deg = 90.0f}),
            sts::StsServo(bus, {.id = 2, .home_ticks = 2048, .min_deg = -90.0f, .max_deg = 90.0f}),
            sts::StsServo(bus, {.id = 3, .home_ticks = 2048, .min_deg = -90.0f, .max_deg = 90.0f}),
            sts::StsServo(bus, {.id = 4, .home_ticks = 2048, .min_deg = -90.0f, .max_deg = 90.0f}),
        }};
    };

    SystemContext g_sys{};

    void rtosDelayMs(uint32_t ms)
    {
        vTaskDelay(pdMS_TO_TICKS(ms));
    }

    void motionTask(void *arg)
    {
        auto *sys = static_cast<SystemContext *>(arg);
        if constexpr (kRunHardwareBench)
        {
            diag::ServoBench bench(sys->bus, sys->servos, &rtosDelayMs);
            // first diagnostic:
            // bench.assignId(1, 2);
            bench.runFullCheck();
        }

        constexpr TickType_t kPeriodTicks = pdMS_TO_TICKS(20); // 20ms = 50Hz
        TickType_t last_wake_time = xTaskGetTickCount();

        while (true)
        {
            // TODO: implement in epic 3
            vTaskDelayUntil(&last_wake_time, kPeriodTicks);
        }
    }

    void supervisortask(void * /*arg*/)
    {
        constexpr TickType_t kPeriodTicks = pdMS_TO_TICKS(20); // 20ms = 50Hz
        TickType_t last_wake_time = xTaskGetTickCount();

        while (true)
        {
            // TODO: check activity, temperature and sleep cmd
            vTaskDelayUntil(&last_wake_time, kPeriodTicks);
        }
    }

} // namespace

extern "C" void app_main(void)
{
    ESP_LOGI(kTag, "Инициализация Pixar lamp..");
    if (!g_sys.uart.init())
    {
        ESP_LOGE(kTag, "Ошибка инициализации UART. Остановка работы!");
        return;
    }

    // привязываем к ядру 1 задачу движения
    xTaskCreatePinnedToCore(&motionTask, "motion_task", 4096, &g_sys, 5, nullptr, 1);
    xTaskCreatePinnedToCore(&supervisortask, "supervisor_task", 3072, &g_sys, 2, nullptr, 0);
    ESP_LOGI(kTag, "Задачи FreeRTOS запущены успешно!");
}