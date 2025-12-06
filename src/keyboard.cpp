#include "keyboard.h"
#include <iostream>
#include <future>
#include "logger.h"

Keyboard::Keyboard() : listening_(false)
{
}

Keyboard::~Keyboard()
{
    stop();
    if (listen_thread_.joinable())
    {
        listen_thread_.join();
    }
}
#if 0
void Keyboard::initialize()
{
    // Any initialization code if needed
    return;
}
#endif

void Keyboard::start()
{
    if (listening_)
    {
        return;
    }
    listen_thread_ = std::thread(&Keyboard::listenLoop, this);
    listening_ = true;
}

void Keyboard::stop()
{
    if (!listening_)
    {
        return;
    }
    listening_ = false;
    if (listen_thread_.joinable())
    {
        listen_thread_.join();
    }
}

void Keyboard::listenLoop()
{
    const int BUFFER_SIZE = 1024;
    std::string buffer;
    buffer.reserve(BUFFER_SIZE);
    while (listening_)
    {
        char ch = std::cin.get();
        if (ch == '\n')
        {
            if (buffer.length() > 0)
            {
                if (key_callback_)
                {
                    key_callback_(std::move(buffer));
                    buffer.clear();
                }
            }
        }
        else
        {
            buffer.push_back(ch);
        }
    }
    Logger::info("Keyboard listening stopped");
}

void Keyboard::setCallback(std::function<void(std::string&&)> callback)
{
    key_callback_ = callback;
}