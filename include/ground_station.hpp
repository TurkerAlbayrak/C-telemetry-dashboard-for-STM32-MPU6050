#pragma once

#include "serial_port.hpp"
#include "telemetry_parser.hpp"
#include "logger.hpp"
#include <string>
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>

class GroundStation {
public:
    GroundStation(const std::string& port, uint32_t baudrate, bool enable_logging, bool enable_dashboard);
    ~GroundStation();

    void run();

private:
    void readThread();
    void renderDashboard();
    void processInput();
    void attemptReconnect();
    void clearScreen();

    std::string port_name_;
    uint32_t baudrate_;
    bool enable_logging_;
    bool enable_dashboard_;

    std::unique_ptr<SerialPort> serial_port_;
    TelemetryParser parser_;
    std::unique_ptr<Logger> logger_;

    std::atomic<bool> running_;
    std::atomic<bool> connected_;
    
    std::thread serial_thread_;
    std::thread ui_thread_;
    
    std::mutex data_mutex_;
    Telemetry latest_telemetry_;
    std::string latest_raw_line_;
    
    uint64_t total_errors_;
    std::chrono::steady_clock::time_point start_time_;
};
