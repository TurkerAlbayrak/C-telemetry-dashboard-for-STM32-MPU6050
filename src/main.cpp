#include "ground_station.hpp"
#include "serial_port.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <fstream>

void printHelp() {
    std::cout << "Ground Station Console\n"
              << "Options:\n"
              << "  --help              Show this help message\n"
              << "  --port <port>       Specify serial port (e.g. COM7 or /dev/ttyUSB0)\n"
              << "  --baud <rate>       Specify baud rate (default: 115200)\n"
              << "  --list-ports        List available serial ports\n"
              << "  --log               Enable CSV logging\n"
              << "  --no-dashboard      Disable the dashboard UI (print plain text instead)\n";
}

int main(int argc, char* argv[]) {
    std::string port = "";
    uint32_t baudrate = 115200;
    bool enable_logging = false;
    bool enable_dashboard = true;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help") {
            printHelp();
            return 0;
        } else if (arg == "--port" && i + 1 < argc) {
            port = argv[++i];
        } else if (arg == "--baud" && i + 1 < argc) {
            baudrate = std::stoul(argv[++i]);
        } else if (arg == "--list-ports") {
            auto ports = SerialPort::listPorts();
            std::cout << "Available ports:\n";
            for (const auto& p : ports) {
                std::cout << "  " << p << "\n";
            }
            return 0;
        } else if (arg == "--log") {
            enable_logging = true;
        } else if (arg == "--no-dashboard") {
            enable_dashboard = false;
        }
    }

    if (port.empty()) {
        std::ifstream config("config/groundstation.conf");
        if (config.is_open()) {
            std::string line;
            while (std::getline(config, line)) {
                if (line.find("port=") == 0) port = line.substr(5);
                else if (line.find("baudrate=") == 0) baudrate = std::stoul(line.substr(9));
            }
        }
    }

    if (port.empty()) {
        std::cout << "Please specify a port using --port <port> or via config/groundstation.conf\n";
        std::cout << "Use --list-ports to see available ports.\n";
        return 1;
    }

    GroundStation station(port, baudrate, enable_logging, enable_dashboard);
    station.run();

    return 0;
}
