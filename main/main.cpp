#include <cstdint>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

static const char* TAG = "main";

// Reads one register (one small box) from the sensor
bool read_register(i2c_master_dev_handle_t sensor, uint8_t reg, uint8_t& value)
{
    esp_err_t err = i2c_master_transmit_receive(sensor, &reg, 1, &value, 1, 100);
    return err == ESP_OK;
}

// Reads one direction (two boxes) and converts it to g
// Reads one direction (two boxes) and divides by scale
bool read_axis(i2c_master_dev_handle_t sensor, uint8_t reg, float scale, float& result)
{
    uint8_t high = 0;
    uint8_t low = 0;
    if (!read_register(sensor, reg, high)) return false;
    if (!read_register(sensor, reg + 1, low)) return false;

    int16_t raw = static_cast<int16_t>((high << 8) | low);
    result = raw / scale;
    return true;
}

extern "C" void app_main(void)
{
    // Setup: same as yesterday
    i2c_master_bus_config_t bus_config = {};
    bus_config.i2c_port = I2C_NUM_0;
    bus_config.sda_io_num = GPIO_NUM_21;
    bus_config.scl_io_num = GPIO_NUM_22;
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    bus_config.flags.enable_internal_pullup = true;
    i2c_master_bus_handle_t bus = nullptr;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));

    i2c_device_config_t dev_config = {};
    dev_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_config.device_address = 0x68;
    dev_config.scl_speed_hz = 100000;
    i2c_master_dev_handle_t sensor = nullptr;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dev_config, &sensor));

        constexpr float ACCEL_SCALE = 16384.0f;  // raw value for 1 g
    constexpr float GYRO_SCALE  = 131.0f;    // raw value for 1 degree/second

    while (true) {
        float ax = 0, ay = 0, az = 0;   // accelerometer
        float gx = 0, gy = 0, gz = 0;   // gyroscope

        bool ok = read_axis(sensor, 0x3B, ACCEL_SCALE, ax)
               && read_axis(sensor, 0x3D, ACCEL_SCALE, ay)
               && read_axis(sensor, 0x3F, ACCEL_SCALE, az)
               && read_axis(sensor, 0x43, GYRO_SCALE, gx)
               && read_axis(sensor, 0x45, GYRO_SCALE, gy)
               && read_axis(sensor, 0x47, GYRO_SCALE, gz);

        if (ok) {
            ESP_LOGI(TAG, "ACC %.2f %.2f %.2f | GYRO %.1f %.1f %.1f",
                     ax, ay, az, gx, gy, gz);
        } else {
            ESP_LOGE(TAG, "Sensor not responding");
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}