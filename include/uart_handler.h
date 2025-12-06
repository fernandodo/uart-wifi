#pragma once

#include <string>
#include <functional>
#include <thread>
#include <atomic>

class UartHandler {
public:
    UartHandler(const std::string& device = "/dev/serial0", int baudrate = 115200);
    ~UartHandler();

    bool initialize();
    void start();
    void stop();
    bool write(const std::string& data);

    void setDataCallback(std::function<void(const std::string&)> callback);

private:
    std::string device_;
    int baudrate_;
    int fd_;
    std::atomic<bool> running_;
    std::thread read_thread_;
    std::function<void(const std::string&)> data_callback_;

    void readLoop();
    bool configurePort();
};