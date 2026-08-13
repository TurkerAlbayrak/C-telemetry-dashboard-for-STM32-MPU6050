#include "telemetry_parser.hpp"
#include <sstream>
#include <iostream>

TelemetryParser::TelemetryParser() 
    : has_new_data_(false), internal_packet_counter_(0) {
    current_telemetry_.timestamp = std::chrono::steady_clock::now();
}

void TelemetryParser::parse(const uint8_t* data, size_t size) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (size_t i = 0; i < size; ++i) {
        char c = static_cast<char>(data[i]);
        if (c == '\n') {
            if (!current_buffer_.empty() && current_buffer_.back() == '\r') {
                current_buffer_.pop_back();
            }
            if (!current_buffer_.empty()) {
                processLine(current_buffer_);
            }
            current_buffer_.clear();
        } else {
            current_buffer_ += c;
            // bounds check for safety
            if (current_buffer_.size() > 1024) {
                current_buffer_.clear();
            }
        }
    }
}

void TelemetryParser::processLine(const std::string& line) {
    latest_raw_line_ = line;
    updateTelemetry(line);
    has_new_data_ = true;
}

bool TelemetryParser::extractValues(const std::string& str, const std::string& prefix, int& x, int& y, int& z) {
    if (str.find(prefix) == 0) {
        // Simple scanning for X= Y= Z=
        size_t px = str.find("X=");
        size_t py = str.find("Y=");
        size_t pz = str.find("Z=");
        if (px != std::string::npos && py != std::string::npos && pz != std::string::npos) {
            try {
                x = std::stoi(str.substr(px + 2));
                y = std::stoi(str.substr(py + 2));
                z = std::stoi(str.substr(pz + 2));
                return true;
            } catch(...) { return false; }
        }
    }
    return false;
}

bool TelemetryParser::extractValues(const std::string& str, const std::string& prefix, double& x, double& y, double& z) {
    if (str.find(prefix) == 0) {
        size_t px = str.find("X=");
        size_t py = str.find("Y=");
        size_t pz = str.find("Z=");
        if (px != std::string::npos && py != std::string::npos && pz != std::string::npos) {
            try {
                x = std::stod(str.substr(px + 2));
                y = std::stod(str.substr(py + 2));
                z = std::stod(str.substr(pz + 2));
                return true;
            } catch(...) { return false; }
        }
    }
    return false;
}

void TelemetryParser::updateTelemetry(const std::string& line) {
    int ix, iy, iz;
    double dx, dy, dz;

    if (extractValues(line, "ACC RAW", ix, iy, iz)) {
        current_telemetry_.accel_raw_x = ix;
        current_telemetry_.accel_raw_y = iy;
        current_telemetry_.accel_raw_z = iz;
    } else if (extractValues(line, "GYRO RAW", ix, iy, iz)) {
        current_telemetry_.gyro_raw_x = ix;
        current_telemetry_.gyro_raw_y = iy;
        current_telemetry_.gyro_raw_z = iz;
    } else if (extractValues(line, "ACC", dx, dy, dz)) {
        current_telemetry_.accel_x_g = dx;
        current_telemetry_.accel_y_g = dy;
        current_telemetry_.accel_z_g = dz;
    } else if (extractValues(line, "GYRO", dx, dy, dz)) {
        current_telemetry_.gyro_x_dps = dx;
        current_telemetry_.gyro_y_dps = dy;
        current_telemetry_.gyro_z_dps = dz;
        
        // Assume GYRO is the last line of a telemetry packet update
        internal_packet_counter_++;
        current_telemetry_.packet_count = internal_packet_counter_;
        current_telemetry_.timestamp = std::chrono::steady_clock::now();
    }
}

Telemetry TelemetryParser::getLatestTelemetry() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return current_telemetry_;
}

bool TelemetryParser::hasNewData() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return has_new_data_;
}

void TelemetryParser::clearNewDataFlag() {
    std::lock_guard<std::mutex> lock(mutex_);
    has_new_data_ = false;
}

std::string TelemetryParser::getLatestRawLine() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return latest_raw_line_;
}
