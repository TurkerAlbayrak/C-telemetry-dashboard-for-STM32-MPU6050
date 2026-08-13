#include "../../include/serial_port.hpp"
#include <windows.h>
#include <setupapi.h>
#include <devguid.h>
#include <iostream>

class SerialPortWindows : public SerialPort {
public:
    SerialPortWindows() : hSerial(INVALID_HANDLE_VALUE) {}

    ~SerialPortWindows() override {
        close();
    }

    bool open(const std::string& port, uint32_t baudrate) override {
        std::string port_name = "\\\\.\\" + port; // For COM > 9
        
        hSerial = CreateFileA(port_name.c_str(),
                              GENERIC_READ | GENERIC_WRITE,
                              0,
                              NULL,
                              OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL,
                              NULL);
                              
        if (hSerial == INVALID_HANDLE_VALUE) {
            return false;
        }

        DCB dcbSerialParams = {0};
        dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
        
        if (!GetCommState(hSerial, &dcbSerialParams)) {
            close();
            return false;
        }
        
        dcbSerialParams.BaudRate = baudrate;
        dcbSerialParams.ByteSize = 8;
        dcbSerialParams.StopBits = ONESTOPBIT;
        dcbSerialParams.Parity = NOPARITY;
        
        if (!SetCommState(hSerial, &dcbSerialParams)) {
            close();
            return false;
        }
        
        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadIntervalTimeout = 50;
        timeouts.ReadTotalTimeoutConstant = 50;
        timeouts.ReadTotalTimeoutMultiplier = 10;
        timeouts.WriteTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutMultiplier = 10;
        
        if (!SetCommTimeouts(hSerial, &timeouts)) {
            close();
            return false;
        }
        
        return true;
    }

    void close() override {
        if (hSerial != INVALID_HANDLE_VALUE) {
            CloseHandle(hSerial);
            hSerial = INVALID_HANDLE_VALUE;
        }
    }

    bool isOpen() const override {
        return hSerial != INVALID_HANDLE_VALUE;
    }

    int read(uint8_t* buffer, size_t size) override {
        if (!isOpen()) return -1;
        
        DWORD bytesRead = 0;
        if (ReadFile(hSerial, buffer, size, &bytesRead, NULL)) {
            return static_cast<int>(bytesRead);
        }
        return -1;
    }

    bool write(const uint8_t* data, size_t size) override {
        if (!isOpen()) return false;
        
        DWORD bytesWritten = 0;
        if (WriteFile(hSerial, data, size, &bytesWritten, NULL)) {
            return bytesWritten == size;
        }
        return false;
    }

private:
    HANDLE hSerial;
};

std::unique_ptr<SerialPort> SerialPort::create() {
    return std::make_unique<SerialPortWindows>();
}

std::vector<std::string> SerialPort::listPorts() {
    std::vector<std::string> ports;
    
    HDEVINFO hDevInfo = SetupDiGetClassDevs(&GUID_DEVCLASS_PORTS, 0, 0, DIGCF_PRESENT);
    if (hDevInfo == INVALID_HANDLE_VALUE) return ports;

    SP_DEVINFO_DATA deviceInfoData;
    deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);
    
    for (DWORD i = 0; SetupDiEnumDeviceInfo(hDevInfo, i, &deviceInfoData); i++) {
        HKEY hDeviceRegistryKey = SetupDiOpenDevRegKey(hDevInfo, &deviceInfoData, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_READ);
        if (hDeviceRegistryKey == INVALID_HANDLE_VALUE) continue;
        
        char portName[256];
        DWORD valueType;
        DWORD valueSize = sizeof(portName);
        
        if (RegQueryValueExA(hDeviceRegistryKey, "PortName", NULL, &valueType, (LPBYTE)portName, &valueSize) == ERROR_SUCCESS) {
            ports.push_back(portName);
        }
        RegCloseKey(hDeviceRegistryKey);
    }
    
    SetupDiDestroyDeviceInfoList(hDevInfo);
    return ports;
}
