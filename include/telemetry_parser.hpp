#pragma once

#include "telemetry.hpp"
#include <string>
#include <vector>
#include <cstdint>
#include <mutex>

class TelemetryParser {
public:
    TelemetryParser();
    
    // Feed raw bytes into the parser
    void parse(const uint8_t* data, size_t size);
    
    // Get the latest complete telemetry state
    Telemetry getLatestTelemetry() const;
    
    // Check if new data was parsed since last getLatestTelemetry call
    bool hasNewData() const;
    void clearNewDataFlag();
    
    // Get the latest raw string for display
    std::string getLatestRawLine() const;

private:
    void processLine(const std::string& line);
    void updateTelemetry(const std::string& line);
    
    // helper to extract values
    bool extractValues(const std::string& str, const std::string& prefix, int& x, int& y, int& z);
    bool extractValues(const std::string& str, const std::string& prefix, double& x, double& y, double& z);

    mutable std::mutex mutex_;
    std::string current_buffer_;
    Telemetry current_telemetry_;
    bool has_new_data_;
    std::string latest_raw_line_;
    uint64_t internal_packet_counter_;
};
