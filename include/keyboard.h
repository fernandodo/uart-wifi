#pragma once

#include <thread>
#include <atomic>
#include <functional>
#include <string>

class Keyboard {
    public:
        Keyboard();
        ~Keyboard();

        // void initialize();
        void start();
        void stop();
        void setCallback(std::function<void(std::string&&)> callback);

    private:
        void listenLoop();
        std::atomic<bool> listening_;
        std::thread listen_thread_;
        std::function<void(std::string&&)> key_callback_;
};