#include "ground_station.hpp"
#include "platform.hpp"
#include <iostream>
#include <iomanip>
#include <chrono>

#if defined(PLATFORM_WINDOWS)
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#endif

// Helper to check for keyboard input without blocking
bool kbhit() {
#if defined(PLATFORM_WINDOWS)
    return _kbhit() != 0;
#else
    struct termios oldt, newt;
    int ch;
    int oldf;

    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

    ch = getchar();

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);

    if (ch != EOF) {
        ungetc(ch, stdin);
        return true;
    }
    return false;
#endif
}

char getch_noblock() {
#if defined(PLATFORM_WINDOWS)
    return _getch();
#else
    return getchar();
#endif
}

namespace platform {
    void clear_screen() {
        std::cout << "\033[2J\033[1;1H";
    }
    void sleep_ms(int ms) {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    }
}

GroundStation::GroundStation(const std::string& port, uint32_t baudrate, bool enable_logging, bool enable_dashboard)
    : port_name_(port), baudrate_(baudrate), enable_logging_(enable_logging), enable_dashboard_(enable_dashboard),
      running_(true), connected_(false), total_errors_(0) {
    if (enable_logging_) {
        logger_ = std::make_unique<Logger>("logs");
        logger_->open();
    }
}

GroundStation::~GroundStation() {
    running_ = false;
    if (serial_thread_.joinable()) {
        serial_thread_.join();
    }
}

void GroundStation::run() {
    serial_port_ = SerialPort::create();
    attemptReconnect();

    start_time_ = std::chrono::steady_clock::now();

    serial_thread_ = std::thread(&GroundStation::readThread, this);

    while (running_) {
        processInput();
        
        if (enable_dashboard_) {
            renderDashboard();
            platform::sleep_ms(100); // UI updates at ~10Hz
        } else {
            if (parser_.hasNewData()) {
                std::cout << parser_.getLatestRawLine() << std::endl;
                parser_.clearNewDataFlag();
            }
            platform::sleep_ms(10);
        }
    }
}

void GroundStation::attemptReconnect() {
    if (serial_port_ && serial_port_->isOpen()) {
        serial_port_->close();
    }
    
    if (serial_port_ && serial_port_->open(port_name_, baudrate_)) {
        connected_ = true;
    } else {
        connected_ = false;
        total_errors_++;
    }
}

void GroundStation::readThread() {
    uint8_t buffer[1024];
    while (running_) {
        if (!connected_ || !serial_port_ || !serial_port_->isOpen()) {
            platform::sleep_ms(500);
            continue;
        }

        int bytes_read = serial_port_->read(buffer, sizeof(buffer));
        if (bytes_read > 0) {
            parser_.parse(buffer, bytes_read);
            
            if (logger_ && parser_.hasNewData()) {
                logger_->log(parser_.getLatestTelemetry());
            }
        } else if (bytes_read < 0) {
            // Read error, likely device disconnected
            connected_ = false;
            total_errors_++;
        }
    }
}

void GroundStation::processInput() {
    if (kbhit()) {
        char c = getch_noblock();
        if (c == 'q' || c == 'Q') {
            running_ = false;
        } else if (c == 'r' || c == 'R') {
            attemptReconnect();
        } else if (c == 'c' || c == 'C') {
            platform::clear_screen();
        } else if (c == 's' || c == 'S') {
            // Status update (no-op in dashboard mode, but useful for later)
        }
    }
}

void GroundStation::renderDashboard() {
    auto telem = parser_.getLatestTelemetry();
    auto raw_line = parser_.getLatestRawLine();
    
    // Clear screen and reset cursor using ANSI
    std::cout << "\033[2J\033[H";
    
    std::cout << "==================================================\n";
    std::cout << " STM32 GROUND STATION\n";
    std::cout << "==================================================\n\n";
    
    std::cout << "Connection:\n";
    std::cout << "  Port     : " << port_name_ << "\n";
    std::cout << "  Baudrate : " << baudrate_ << "\n";
    std::cout << "  Status   : " << (connected_ ? "CONNECTED" : "DISCONNECTED") << "\n\n";
    
    std::cout << "--------------------------------------------------\n";
    std::cout << " TELEMETRY\n";
    std::cout << "--------------------------------------------------\n\n";
    
    std::cout << std::fixed << std::setprecision(3);
    
    std::cout << "ACCELEROMETER\n";
    std::cout << "  X : " << std::setw(6) << telem.accel_x_g << " g\n";
    std::cout << "  Y : " << std::setw(6) << telem.accel_y_g << " g\n";
    std::cout << "  Z : " << std::setw(6) << telem.accel_z_g << " g\n\n";
    
    std::cout << std::fixed << std::setprecision(2);
    
    std::cout << "GYROSCOPE\n";
    std::cout << "  X : " << std::setw(6) << telem.gyro_x_dps << " dps\n";
    std::cout << "  Y : " << std::setw(6) << telem.gyro_y_dps << " dps\n";
    std::cout << "  Z : " << std::setw(6) << telem.gyro_z_dps << " dps\n\n";
    
    std::cout << "RAW\n";
    std::cout << "  AX : " << std::setw(6) << telem.accel_raw_x << "\n";
    std::cout << "  AY : " << std::setw(6) << telem.accel_raw_y << "\n";
    std::cout << "  AZ : " << std::setw(6) << telem.accel_raw_z << "\n\n";
    
    std::cout << "  GX : " << std::setw(6) << telem.gyro_raw_x << "\n";
    std::cout << "  GY : " << std::setw(6) << telem.gyro_raw_y << "\n";
    std::cout << "  GZ : " << std::setw(6) << telem.gyro_raw_z << "\n\n";
    
    std::cout << "LATEST RAW LINE: " << raw_line << "\n\n";
    
    std::cout << "--------------------------------------------------\n";
    
    auto now = std::chrono::steady_clock::now();
    double uptime = std::chrono::duration<double>(now - start_time_).count();
    double rate = uptime > 0 ? (telem.packet_count / uptime) : 0;
    
    std::cout << "SYSTEM\n";
    std::cout << "  Packets : " << telem.packet_count << "\n";
    std::cout << "  Rate    : " << std::fixed << std::setprecision(1) << rate << " Hz\n";
    std::cout << "  Errors  : " << total_errors_ << "\n";
    std::cout << "--------------------------------------------------\n";
    std::cout << "Commands: [q] Quit  [r] Reconnect  [c] Clear\n";
    
    std::cout << std::flush;
}
