#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <memory>

class SerialPort {
public:
    virtual ~SerialPort() = default;

    virtual bool open(const std::string& port, uint32_t baudrate) = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;
    
    // Returns number of bytes read, or -1 on error
    virtual int read(uint8_t* buffer, size_t size) = 0;
    
    // Returns true if all bytes were written
    virtual bool write(const uint8_t* data, size_t size) = 0;

    // Factory method to get platform specific implementation
    static std::unique_ptr<SerialPort> create();
    
    // Utility to list available ports on the system
    static std::vector<std::string> listPorts();
};
