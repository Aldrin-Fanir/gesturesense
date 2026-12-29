#pragma once
#include "driver/i2c_master.h"

struct ImuData {
    float ax, ay, az;   // g
    float gx, gy, gz;   // degree/second
};

class Mpu6500 {
public:
    bool init(i2c_master_bus_handle_t bus);  // connect and check the ID
    bool calibrate_gyro();                   // keep the sensor still!
    bool read(ImuData& data);                // read all six values

private:
    i2c_master_dev_handle_t device_ = nullptr;
    float bias_x_ = 0;
    float bias_y_ = 0;
    float bias_z_ = 0;
};