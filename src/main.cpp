#include "bridge.h"
#include "logger.h"
#include <csignal>
#include <iostream>
#include <thread>
#include <chrono>

static Bridge* g_bridge = nullptr;

void signalHandler(int signal) {
    Logger::info("Received signal " + std::to_string(signal) + ", shutting down...");
    if (g_bridge) {
        g_bridge->stop();
    }
}

int main(int argc, char* argv[]) {
    Logger::info("Starting UART-WiFi Bridge");

    int port = 3333;
    if (argc > 1) {
        port = std::atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            Logger::error("Invalid port number: " + std::string(argv[1]));
            return 1;
        }
    }

    Bridge bridge(port);
    g_bridge = &bridge;

    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    if (!bridge.initialize()) {
        Logger::error("Failed to initialize bridge");
        return 1;
    }

    Logger::info("Bridge initialized successfully on port " + std::to_string(port));

    bridge.start();

    Logger::info("Bridge started, press Ctrl+C to stop");

    while(bridge.isRunning()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    Logger::info("Bridge stopped");

    return 0;
}