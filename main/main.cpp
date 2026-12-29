#include <cstdint>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

static const char* TAG = "main";

constexpr uint8_t MPU_ADDRESS  = 0x68;  // sensor address on the I2C bus
constexpr uint8_t REG_WHO_AM_I = 0x75;  // register that holds the ID

extern "C" void app_main(void)
{
    // 1. Start the I2C bus on pins 21 and 22
    i2c_master_bus_config_t bus_config = {};
    bus_config.i2c_port = I2C_NUM_0;
    bus_config.sda_io_num = GPIO_NUM_21;
    bus_config.scl_io_num = GPIO_NUM_22;
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    bus_config.flags.enable_internal_pullup = true;

    i2c_master_bus_handle_t bus = nullptr;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));

    // 2. Add the sensor to the bus
    i2c_device_config_t dev_config = {};
    dev_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_config.device_address = MPU_ADDRESS;
    dev_config.scl_speed_hz = 100000;

    i2c_master_dev_handle_t sensor = nullptr;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dev_config, &sensor));

    // 3. Ask for the ID once per second
    while (true) {
        uint8_t id = 0;
        esp_err_t err = i2c_master_transmit_receive(sensor, &REG_WHO_AM_I, 1, &id, 1, 100);

        if (err == ESP_OK) {
            ESP_LOGI(TAG, "WHO_AM_I = 0x%02X", id);
        } else {
            ESP_LOGE(TAG, "Sensor not responding: %s", esp_err_to_name(err));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}