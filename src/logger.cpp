#include "logger.hpp"
#include <iomanip>
#include <sstream>
#include <chrono>

#if defined(_WIN32) || defined(_WIN64)
#include <direct.h>
#define MKDIR(dir) _mkdir(dir)
#else
#include <sys/stat.h>
#define MKDIR(dir) mkdir(dir, 0777)
#endif

Logger::Logger(const std::string& log_dir) : log_dir_(log_dir) {}

Logger::~Logger() {
    close();
}

bool Logger::open() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    MKDIR(log_dir_.c_str());

    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << log_dir_ << "/telemetry_";
    
    struct tm buf;
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&buf, &in_time_t);
#else
    localtime_r(&in_time_t, &buf);
#endif

    ss << std::put_time(&buf, "%Y-%m-%d_%H-%M-%S") << ".csv";
    current_file_ = ss.str();
    
    file_stream_.open(current_file_);
    if (file_stream_.is_open()) {
        file_stream_ << "timestamp,packet,ax,ay,az,gx,gy,gz,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps\n";
        return true;
    }
    return false;
}

void Logger::close() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_stream_.is_open()) {
        file_stream_.close();
    }
}

void Logger::log(const Telemetry& telem) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!file_stream_.is_open()) return;
    
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    auto in_time_t = std::chrono::system_clock::to_time_t(now);

    struct tm buf;
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&buf, &in_time_t);
#else
    localtime_r(&in_time_t, &buf);
#endif

    file_stream_ << std::put_time(&buf, "%Y-%m-%d %H:%M:%S") << "." << std::setfill('0') << std::setw(3) << ms.count() << ",";
    file_stream_ << telem.packet_count << ",";
    file_stream_ << telem.accel_raw_x << "," << telem.accel_raw_y << "," << telem.accel_raw_z << ",";
    file_stream_ << telem.gyro_raw_x << "," << telem.gyro_raw_y << "," << telem.gyro_raw_z << ",";
    file_stream_ << telem.accel_x_g << "," << telem.accel_y_g << "," << telem.accel_z_g << ",";
    file_stream_ << telem.gyro_x_dps << "," << telem.gyro_y_dps << "," << telem.gyro_z_dps << "\n";
    
    // Optional: flush every N packets
    if (telem.packet_count % 100 == 0) {
        file_stream_.flush();
    }
}
