#include "mpu6500.hpp"
#include <cstdint>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static constexpr uint8_t ADDRESS     = 0x68;
static constexpr uint8_t WHO_AM_I    = 0x75;
static constexpr uint8_t EXPECTED_ID = 0x70;
static constexpr uint8_t DATA_START  = 0x3B;
static constexpr float ACCEL_SCALE = 16384.0f;
static constexpr float GYRO_SCALE  = 131.0f;

// Joins two 8-bit boxes into one 16-bit number
static int16_t combine(uint8_t high, uint8_t low)
{
    return static_cast<int16_t>((high << 8) | low);
}

bool Mpu6500::init(i2c_master_bus_handle_t bus)
{
    i2c_device_config_t config = {};
    config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    config.device_address = ADDRESS;
    config.scl_speed_hz = 100000;
    if (i2c_master_bus_add_device(bus, &config, &device_) != ESP_OK) return false;

    uint8_t id = 0;
    if (i2c_master_transmit_receive(device_, &WHO_AM_I, 1, &id, 1, 100) != ESP_OK) return false;
    return id == EXPECTED_ID;
}

// Averages 200 readings to find the constant gyro error
bool Mpu6500::calibrate_gyro()
{
    constexpr int SAMPLES = 200;
    bias_x_ = bias_y_ = bias_z_ = 0;
    float sum_x = 0, sum_y = 0, sum_z = 0;

    for (int i = 0; i < SAMPLES; i++) {
        ImuData data = {};
        if (!read(data)) return false;
        sum_x += data.gx;
        sum_y += data.gy;
        sum_z += data.gz;
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    bias_x_ = sum_x / SAMPLES;
    bias_y_ = sum_y / SAMPLES;
    bias_z_ = sum_z / SAMPLES;
    return true;
}

bool Mpu6500::read(ImuData& data)
{
    uint8_t buf[14] = {};
    if (i2c_master_transmit_receive(device_, &DATA_START, 1, buf, sizeof(buf), 100) != ESP_OK) {
        return false;
    }
    data.ax = combine(buf[0], buf[1]) / ACCEL_SCALE;
    data.ay = combine(buf[2], buf[3]) / ACCEL_SCALE;
    data.az = combine(buf[4], buf[5]) / ACCEL_SCALE;
    // buf[6] and buf[7] are temperature
    data.gx = combine(buf[8],  buf[9])  / GYRO_SCALE - bias_x_;
    data.gy = combine(buf[10], buf[11]) / GYRO_SCALE - bias_y_;
    data.gz = combine(buf[12], buf[13]) / GYRO_SCALE - bias_z_;
    return true;
}