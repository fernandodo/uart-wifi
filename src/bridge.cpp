#include "bridge.h"
#include "logger.h"

Bridge::Bridge(int tcp_port, bool has_uart) : tcp_server_(std::make_unique<TcpServer>(tcp_port)),
                                              uart_handler_(has_uart ? std::make_unique<UartHandler>() : nullptr),
                                              keyboard_(std::make_unique<Keyboard>()),
                                              running_(false), has_uart_(has_uart)
{
}

Bridge::~Bridge()
{
    stop();
}

bool Bridge::initialize()
{
    if (uart_handler_)
    {

        if (!uart_handler_->initialize())
        {
            Logger::error("Failed to initialize UART handler");
            return false;
        }

        uart_handler_->setDataCallback([this](const std::string &data)
                                       { onUartData(data); });
        Logger::info("UART initialized");
    }
    else
    {
        keyboard_->setCallback([this](std::string &&data)
                               { onKeyboardData(std::move(data)); });
        Logger::info("Use keyboard input");
    }

    tcp_server_->setDataCallback([this](const std::string &data)
                                 { onTcpData(data); });

    if (!tcp_server_->start())
    {
        Logger::error("Failed to start TCP server");
        return false;
    }

    Logger::info("Bridge initialized successfully");
    return true;
}

void Bridge::start()
{
    if (running_)
    {
        return;
    }

    if(has_uart_)
    {
        uart_handler_->start();
        Logger::info("Bridge started - UART <-> WiFi bridging active");
    }
    else
    {
        keyboard_->start();
        Logger::info("Bridge started - Keyboard <-> WiFi bridging active");
    }
    running_ = true;
}

void Bridge::stop()
{
    if (!running_)
    {
        return;
    }

    running_ = false;
    if (has_uart_)
        uart_handler_->stop();
    else
        keyboard_->stop();
    tcp_server_->stop();
    Logger::info("Bridge stopped");
}

bool Bridge::isRunning() const
{
    return running_;
}

void Bridge::onUartData(const std::string &data)
{
    if (!running_)
    {
        return;
    }

    Logger::debug("UART -> WiFi: " + std::to_string(data.length()) + " bytes");
    tcp_server_->broadcast(data);
}

void Bridge::onTcpData(const std::string &data)
{
    if (!running_)
    {
        return;
    }
    if (has_uart_)
    {

        Logger::debug("WiFi -> UART: " + std::to_string(data.length()) + " bytes");
        uart_handler_->write(data);
    }
    else
    {
        Logger::debug("WiFi -> Console: " + std::to_string(data.length()) + " bytes");
        std::cout << data << std::endl;
    }
}

void Bridge::onKeyboardData(std::string &&data)
{
    if (!running_)
    {
        return;
    }
    Logger::debug("Keyboard -> WiFi: " + std::to_string(data.length()) + " bytes");
    tcp_server_->broadcast(data);
}