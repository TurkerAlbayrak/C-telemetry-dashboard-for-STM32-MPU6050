#pragma once

#include "telemetry.hpp"
#include <string>
#include <fstream>
#include <mutex>

class Logger {
public:
    Logger(const std::string& log_dir);
    ~Logger();

    bool open();
    void close();
    void log(const Telemetry& telem);

private:
    std::string log_dir_;
    std::string current_file_;
    std::ofstream file_stream_;
    std::mutex mutex_;
};
