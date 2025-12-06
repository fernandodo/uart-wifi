#include "tcp_server.h"
#include "logger.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <errno.h>
#include <algorithm>

TcpServer::TcpServer(int port)
    : port_(port), server_fd_(-1), running_(false) {
}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::start() {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        Logger::error("Failed to create socket: " + std::string(strerror(errno)));
        return false;
    }

    int opt = 1;
    if (setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        Logger::error("Failed to set socket options: " + std::string(strerror(errno)));
        close(server_fd_);
        return false;
    }

    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port_);

    if (bind(server_fd_, (struct sockaddr*)&address, sizeof(address)) < 0) {
        Logger::error("Failed to bind socket: " + std::string(strerror(errno)));
        close(server_fd_);
        return false;
    }

    if (listen(server_fd_, 10) < 0) {
        Logger::error("Failed to listen on socket: " + std::string(strerror(errno)));
        close(server_fd_);
        return false;
    }

    running_ = true;
    accept_thread_ = std::thread(&TcpServer::acceptLoop, this);

    Logger::info("TCP server started on port " + std::to_string(port_));
    return true;
}

void TcpServer::stop() {
    int err;
    if (!running_) {
        Logger::warning("TCP server already stopped");
        return;
    }

    running_ = false;
    Logger::info("TCP server stopping");
    
    if (server_fd_ >= 0) {
        shutdown(server_fd_, SHUT_RDWR);  // 先关读写，打断内核等待
        close(server_fd_);
        server_fd_ = -1;
    }
    
    Logger::debug("TCP server closing server socket");
    if (accept_thread_.joinable()) {
        Logger::debug("TCP server accepting thread joined");
        accept_thread_.join();
    }
    std::lock_guard<std::mutex> lock(clients_mutex_);
    for (int client_socket : client_sockets_) {
        close(client_socket);
    }
    client_sockets_.clear();

    Logger::info("TCP server stopped");
}

void TcpServer::broadcast(const std::string& data) {
    std::lock_guard<std::mutex> lock(clients_mutex_);

    auto it = client_sockets_.begin();
    while (it != client_sockets_.end()) {
        int client_socket = *it;
        ssize_t bytes_sent = send(client_socket, data.c_str(), data.length(), MSG_NOSIGNAL);

        if (bytes_sent < 0) {
            Logger::warning("Failed to send data to client, removing: " + std::string(strerror(errno)));
            close(client_socket);
            it = client_sockets_.erase(it);
        } else {
            ++it;
        }
    }
}

void TcpServer::setDataCallback(std::function<void(const std::string&)> callback) {
    data_callback_ = callback;
}

void TcpServer::acceptLoop() {
    while (running_) {
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);

        int client_socket = accept(server_fd_, (struct sockaddr*)&client_address, &client_len);

        if (client_socket < 0) {
            if (running_) {
                Logger::error("Failed to accept client: " + std::string(strerror(errno)));
            }
            else {
                Logger::info("TCP server no longer running, stopping accept loop");
            }
            continue;
        }

        std::string client_ip = inet_ntoa(client_address.sin_addr);
        Logger::info("New client connected from " + client_ip);

        {
            std::lock_guard<std::mutex> lock(clients_mutex_);
            client_sockets_.push_back(client_socket);
        }

        std::thread client_thread(&TcpServer::handleClient, this, client_socket);
        client_thread.detach();
    }
}

void TcpServer::handleClient(int client_socket) {
    char buffer[1024];

    while (running_) {
        ssize_t bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

        if (bytes_received <= 0) {
            if (bytes_received < 0) {
                Logger::warning("Client receive error: " + std::string(strerror(errno)));
            } else {
                Logger::info("Client disconnected");
            }
            break;
        }

        buffer[bytes_received] = '\0';
        std::string data(buffer, bytes_received);

        if (data_callback_) {
            data_callback_(data);
        }
    }

    removeClient(client_socket);
    close(client_socket);
}

void TcpServer::removeClient(int client_socket) {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    client_sockets_.erase(
        std::remove(client_sockets_.begin(), client_sockets_.end(), client_socket),
        client_sockets_.end()
    );
}