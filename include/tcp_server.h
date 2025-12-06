#pragma once

#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <functional>

class TcpServer {
public:
    TcpServer(int port = 8080);
    ~TcpServer();

    bool start();
    void stop();
    void broadcast(const std::string& data);

    void setDataCallback(std::function<void(const std::string&)> callback);

private:
    int port_;
    int server_fd_;
    std::atomic<bool> running_;
    std::thread accept_thread_;
    std::vector<int> client_sockets_;
    std::mutex clients_mutex_;
    std::function<void(const std::string&)> data_callback_;

    void acceptLoop();
    void handleClient(int client_socket);
    void removeClient(int client_socket);
};