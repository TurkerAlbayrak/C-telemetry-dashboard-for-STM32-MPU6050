#include "../../include/serial_port.hpp"
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <dirent.h>
#include <cstring>
#include <iostream>

class SerialPortLinux : public SerialPort {
public:
    SerialPortLinux() : fd(-1) {}

    ~SerialPortLinux() override {
        close();
    }

    bool open(const std::string& port, uint32_t baudrate) override {
        fd = ::open(port.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
        if (fd == -1) {
            return false;
        }

        struct termios tty;
        if (tcgetattr(fd, &tty) != 0) {
            close();
            return false;
        }

        speed_t speed = B115200;
        switch (baudrate) {
            case 9600: speed = B9600; break;
            case 19200: speed = B19200; break;
            case 38400: speed = B38400; break;
            case 57600: speed = B57600; break;
            case 115200: speed = B115200; break;
            default: break; // Fallback to 115200
        }

        cfsetospeed(&tty, speed);
        cfsetispeed(&tty, speed);

        tty.c_cflag |= (CLOCAL | CREAD);    // ignore modem controls, enable reading
        tty.c_cflag &= ~CSIZE;
        tty.c_cflag |= CS8;         // 8-bit characters
        tty.c_cflag &= ~PARENB;     // no parity bit
        tty.c_cflag &= ~CSTOPB;     // only need 1 stop bit
        tty.c_cflag &= ~CRTSCTS;    // no hardware flowcontrol

        tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON);
        tty.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
        tty.c_oflag &= ~OPOST;

        tty.c_cc[VMIN] = 0; // non-blocking
        tty.c_cc[VTIME] = 1; // 0.1 seconds timeout

        if (tcsetattr(fd, TCSANOW, &tty) != 0) {
            close();
            return false;
        }

        return true;
    }

    void close() override {
        if (fd != -1) {
            ::close(fd);
            fd = -1;
        }
    }

    bool isOpen() const override {
        return fd != -1;
    }

    int read(uint8_t* buffer, size_t size) override {
        if (!isOpen()) return -1;
        
        int n = ::read(fd, buffer, size);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return 0;
            }
            return -1; // error
        }
        return n;
    }

    bool write(const uint8_t* data, size_t size) override {
        if (!isOpen()) return false;
        
        int n = ::write(fd, data, size);
        return n == static_cast<int>(size);
    }

private:
    int fd;
};

std::unique_ptr<SerialPort> SerialPort::create() {
    return std::make_unique<SerialPortLinux>();
}

std::vector<std::string> SerialPort::listPorts() {
    std::vector<std::string> ports;
    
    DIR* dir = opendir("/dev");
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            std::string name = entry->d_name;
            if (name.find("ttyUSB") == 0 || name.find("ttyACM") == 0) {
                ports.push_back("/dev/" + name);
            }
        }
        closedir(dir);
    }
    
    return ports;
}
