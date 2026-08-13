# Ground Station Console

Terminal-based C++ telemetry dashboard for STM32 + MPU6050 over UART.

## 1. Windows'ta nasıl derlenir?
This project uses CMake. To build on Windows with MSVC or MinGW:
```bash
cmake -S . -B build
cmake --build build --config Release
```
This will produce `groundstation.exe` in the `build/Release` folder (or `build` for MinGW).

## 2. Linux'ta nasıl derlenir?
On Linux with GCC/Clang:
```bash
cmake -S . -B build
cmake --build build -j
```
This produces the `groundstation` executable in `build`.

## 3. COM port nasıl bulunur?
Run the application with `--list-ports` to see available ports on both Windows and Linux:
```bash
./groundstation --list-ports
```

## 4. PICSimLab ile nasıl kullanılır?
PICSimLab VTerm and this Ground Station cannot directly open the same standard COM port simultaneously without a serial port splitter. 
**To use both:** 
Use a virtual serial port emulator like `com0com` (Windows) or `socat` (Linux) to split the serial stream, so both VTerm and Ground Station can attach to different virtual ports that mirror the STM32 output.
Alternatively, only use Ground Station and let it handle the parsing and displaying.

## 5. Gerçek STM32 ile nasıl kullanılır?
Connect your STM32 to your PC via a USB-to-TTL converter (or direct USB CDC). Note the COM port assigned (e.g., COM3 on Windows or /dev/ttyUSB0 on Linux). Pass this port to the application:
```bash
./groundstation --port COM3
```

## 6. Baudrate nasıl değiştirilir?
Pass the `--baud` flag when starting the application, or edit `config/groundstation.conf`:
```bash
./groundstation --port COM7 --baud 115200
```

## 7. Ground Station nasıl başlatılır?
Either use the command line flags:
```bash
./groundstation --port COM7
```
Or run `./groundstation` (or `groundstation.exe`) with no arguments, and it will load default values from `config/groundstation.conf`.

## 8. CSV logging nasıl açılır?
Add the `--log` flag. It will automatically create CSV files in the `logs` folder.
```bash
./groundstation --port COM7 --log
```

## 9. Serial bağlantı koparsa ne olur?
The application will not crash. The status will change to "DISCONNECTED" and errors will increment. Re-plug your device and press `r` to reconnect.

## 10. Gelecekte binary protocol nasıl eklenebilir?
The parser is decoupled from the main application. You can subclass or modify `TelemetryParser::parse(const uint8_t* data, size_t size)` to implement a state machine that checks for `SYNC1` and `SYNC2` headers, reads payload, and verifies CRC16 without modifying the UI or Transport layers.
