#pragma once

#include <cstdint>
#include <chrono>

struct Accel {
    double x;
    double y;
    double z;
};

struct Gyro {
    double x;
    double y;
    double z;
};

struct Telemetry {
    int16_t accel_raw_x = 0;
    int16_t accel_raw_y = 0;
    int16_t accel_raw_z = 0;

    int16_t gyro_raw_x = 0;
    int16_t gyro_raw_y = 0;
    int16_t gyro_raw_z = 0;

    double accel_x_g = 0.0;
    double accel_y_g = 0.0;
    double accel_z_g = 0.0;

    double gyro_x_dps = 0.0;
    double gyro_y_dps = 0.0;
    double gyro_z_dps = 0.0;

    uint64_t packet_count = 0;
    std::chrono::steady_clock::time_point timestamp;
};
