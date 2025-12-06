#pragma once

#include "uart_handler.h"
#include "tcp_server.h"
#include "keyboard.h"
#include <memory>
#include <atomic>

class Bridge
{
public:
    Bridge(int tcp_port = 3333, bool has_uart = true);
    ~Bridge();

    bool initialize();
    void start();
    void stop();
    bool isRunning() const;

private:
    std::unique_ptr<TcpServer> tcp_server_;
    std::unique_ptr<UartHandler> uart_handler_;
    std::unique_ptr<Keyboard> keyboard_;
    std::atomic<bool> running_;
    const bool has_uart_;

    void onKeyboardData(std::string &&data);
    void onUartData(const std::string &data);
    void onTcpData(const std::string &data);
};