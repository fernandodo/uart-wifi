# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is a UART-WiFi bridge project for Raspberry Pi that creates a bidirectional bridge between UART serial communication and WiFi TCP connections. The system operates as a WiFi station (STA mode) connecting to existing routers and runs a TCP server for reliable data transmission.

## Architecture

### Core Components
- **WiFi Station Mode**: Connects to existing WiFi networks as a client
- **TCP Server**: Provides reliable network communication for WiFi clients
- **UART Bridge**: Bidirectional data flow between serial port and WiFi clients
  - UART → WiFi: Forward serial data to connected TCP clients
  - WiFi → UART: Send TCP client commands back to serial port
- **Serial Configuration**: Fixed settings for /dev/serial0 at 115200 baud (8N1)

### Technology Stack
- **Language**: C++17 (required)
- **Build System**: CMake 3.16+
- **Hardware Interface**: /dev/serial0 (Raspberry Pi serial alias)
- **Network Protocol**: TCP for reliable transmission
- **Dependencies**: POSIX threads (pthread)

## Build Commands

### Local Development
```bash
# Configure build
mkdir build && cd build
cmake ..

# Compile
make

# Run with default port (3333)
./uart-wifi-bridge

# Run with custom port
./uart-wifi-bridge 9000
```

### Remote Development (VS Code Tasks)
This project includes VS Code tasks for remote Raspberry Pi development:
- **"build and deploy"**: Syncs code to Pi, builds with Debug configuration, and compiles (default task)
- **"run on pi"**: Executes the binary on the remote Pi (depends on build and deploy)
- **"deploy only"**: Syncs code without building
- **"sync from pi"**: Pulls changes back from Pi

Tasks use configurable inputs with defaults:
- SSH host alias: "hpi" (expects entry in ~/.ssh/config)
- Remote directory: "~/Projects"
- Executable name: "uart-wifi-bridge"

VS Code tasks automatically exclude `.git`, `.vscode`, `.claude`, `build`, `CLAUDE.md`, and `local/` during sync.

## Development Guidelines

### Serial Communication
- Use `/dev/serial0` as the serial device path
- Configure for 115200 baud rate, 8 data bits, no parity, 1 stop bit (8N1)
- Handle serial port initialization and error recovery

### Network Architecture
- Implement TCP server for incoming WiFi connections
- Support multiple concurrent TCP clients
- Handle client connection/disconnection gracefully
- Forward all UART data to connected clients
- Route client commands back to UART

### Error Handling
- Network connectivity monitoring and reconnection
- Serial port error detection and recovery
- TCP client connection management
- Logging for debugging and monitoring

## Code Architecture

### Component Structure
```
include/
├── bridge.h          # Main orchestrator connecting UART and TCP
├── keyboard.h        # Keyboard input handler for local control
├── logger.h          # Thread-safe logging utility
├── tcp_server.h      # Multi-client TCP server
└── uart_handler.h    # UART/serial communication handler

src/
├── main.cpp          # Entry point with signal handling
├── bridge.cpp        # Bridge implementation
├── keyboard.cpp      # Keyboard input implementation
├── tcp_server.cpp    # TCP server implementation
└── uart_handler.cpp  # UART handler implementation
```

### Threading Model
- **Main Thread**: Application lifecycle and signal handling
- **UART Read Thread**: Continuous serial port monitoring (non-blocking)
- **TCP Accept Thread**: Listens for new client connections
- **Client Threads**: One detached thread per connected TCP client
- **Keyboard Thread**: Local keyboard input handling for control commands

### Data Flow
```
[UART Device] ←→ [UART Handler] ←→ [Bridge] ←→ [TCP Server] ←→ [WiFi Clients]
```
- UART → WiFi: Serial data broadcast to all connected TCP clients
- WiFi → UART: TCP client data forwarded to serial port via callbacks

### Key Implementation Details
- **Non-blocking I/O**: UART uses non-blocking reads with 10ms polling
- **Thread Safety**: Mutex-protected client list in TCP server
- **Callback Architecture**: Loose coupling between components via callbacks
- **Signal Handling**: Graceful shutdown on SIGINT/SIGTERM
- **State Management**: Bridge tracks running state via `isRunning()` method
- **Default Port**: Application defaults to port 3333 (configurable via command line)
- **Optional UART Mode**: Bridge can be instantiated with `has_uart=false` for testing without physical serial hardware
- **Compiler Flags**: Build includes `-Wall -Wextra -O2` for warnings and optimization