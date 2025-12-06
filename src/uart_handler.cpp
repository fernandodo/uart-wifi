#include "uart_handler.h"
#include "logger.h"
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <cstring>
#include <errno.h>

UartHandler::UartHandler(const std::string& device, int baudrate)
    : device_(device), baudrate_(baudrate), fd_(-1), running_(false) {
}

UartHandler::~UartHandler() {
    stop();
    if (fd_ >= 0) {
        close(fd_);
    }
}

bool UartHandler::initialize() {
    fd_ = open(device_.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd_ < 0) {
        Logger::error("Failed to open UART device " + device_ + ": " + std::string(strerror(errno)));
        return false;
    }

    if (!configurePort()) {
        Logger::error("Failed to configure UART port");
        close(fd_);
        fd_ = -1;
        return false;
    }

    Logger::info("UART initialized on " + device_ + " at " + std::to_string(baudrate_) + " baud");
    return true;
}

bool UartHandler::configurePort() {
    struct termios options;

    if (tcgetattr(fd_, &options) < 0) {
        Logger::error("Failed to get UART attributes: " + std::string(strerror(errno)));
        return false;
    }

    speed_t speed;
    switch (baudrate_) {
        case 9600: speed = B9600; break;
        case 19200: speed = B19200; break;
        case 38400: speed = B38400; break;
        case 57600: speed = B57600; break;
        case 115200: speed = B115200; break;
        default:
            Logger::error("Unsupported baud rate: " + std::to_string(baudrate_));
            return false;
    }

    cfsetispeed(&options, speed);
    cfsetospeed(&options, speed);

    options.c_cflag &= ~PARENB;
    options.c_cflag &= ~CSTOPB;
    options.c_cflag &= ~CSIZE;
    options.c_cflag |= CS8;
    options.c_cflag &= ~CRTSCTS;
    options.c_cflag |= CREAD | CLOCAL;

    options.c_iflag &= ~(IXON | IXOFF | IXANY);
    options.c_iflag &= ~(ICANON | ECHO | ECHOE | ISIG);

    options.c_oflag &= ~OPOST;

    options.c_cc[VMIN] = 0;
    options.c_cc[VTIME] = 10;

    if (tcsetattr(fd_, TCSANOW, &options) < 0) {
        Logger::error("Failed to set UART attributes: " + std::string(strerror(errno)));
        return false;
    }

    return true;
}

void UartHandler::start() {
    if (running_) {
        return;
    }

    running_ = true;
    read_thread_ = std::thread(&UartHandler::readLoop, this);
    Logger::info("UART handler started");
}

void UartHandler::stop() {
    if (!running_) {
        return;
    }

    running_ = false;
    if (read_thread_.joinable()) {
        read_thread_.join();
    }
    Logger::info("UART handler stopped");
}

bool UartHandler::write(const std::string& data) {
    if (fd_ < 0) {
        Logger::error("UART not initialized");
        return false;
    }

    ssize_t bytes_written = ::write(fd_, data.c_str(), data.length());
    if (bytes_written < 0) {
        Logger::error("Failed to write to UART: " + std::string(strerror(errno)));
        return false;
    }

    if (static_cast<size_t>(bytes_written) != data.length()) {
        Logger::warning("Partial write to UART: " + std::to_string(bytes_written) + "/" + std::to_string(data.length()) + " bytes");
    }

    return true;
}

void UartHandler::setDataCallback(std::function<void(const std::string&)> callback) {
    data_callback_ = callback;
}

void UartHandler::readLoop() {
    char buffer[1024];

    while (running_) {
        ssize_t bytes_read = read(fd_, buffer, sizeof(buffer) - 1);

        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            std::string data(buffer, bytes_read);

            if (data_callback_) {
                data_callback_(data);
            }
        } else if (bytes_read < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
            Logger::error("UART read error: " + std::string(strerror(errno)));
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}