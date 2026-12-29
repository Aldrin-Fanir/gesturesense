#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "mpu6500.hpp"

static const char* TAG = "main";

extern "C" void app_main(void)
{
    // 1. Start the I2C bus
    i2c_master_bus_config_t bus_config = {};
    bus_config.i2c_port = I2C_NUM_0;
    bus_config.sda_io_num = GPIO_NUM_21;
    bus_config.scl_io_num = GPIO_NUM_22;
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    bus_config.flags.enable_internal_pullup = true;
    i2c_master_bus_handle_t bus = nullptr;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));

    // 2. Start the sensor
    Mpu6500 imu;
    if (!imu.init(bus)) {
        ESP_LOGE(TAG, "MPU6500 not found");
        return;
    }
    ESP_LOGI(TAG, "MPU6500 ready");

    // 3. Calibrate the gyroscope
    ESP_LOGI(TAG, "Calibrating, keep the sensor still...");
    if (!imu.calibrate_gyro()) {
        ESP_LOGE(TAG, "Calibration failed");
        return;
    }
    ESP_LOGI(TAG, "Calibration done");

    // 4. Print the data five times per second
    while (true) {
        ImuData data = {};
        if (imu.read(data)) {
            ESP_LOGI(TAG, "ACC %.2f %.2f %.2f | GYRO %.1f %.1f %.1f",
                     data.ax, data.ay, data.az, data.gx, data.gy, data.gz);
        } else {
            ESP_LOGE(TAG, "Read failed");
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}