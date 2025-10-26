# Distributed Storage Framework

![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![Design Patterns](https://img.shields.io/badge/Design%20Patterns-8%2B-success)
![Architecture](https://img.shields.io/badge/Architecture-Event--Driven-orange)
![License](https://img.shields.io/badge/License-MIT-green)

A high-performance, event-driven C++ framework for building distributed storage systems with RAID-like data distribution capabilities.this project demonstrates advanced software architecture, multiple design patterns, and scalable system design.

---

## Table of Contents

- [Overview](#overview)
- [Key Features](#key-features)
- [Architecture](#architecture)
- [Design Patterns](#design-patterns)
- [Project Structure](#project-structure)
- [Building the Project](#building-the-project)
- [Usage Example](#usage-example)
- [System Flow](#system-flow)
- [Testing](#testing)
- [Documentation](#documentation)
- [Technical Highlights](#technical-highlights)
- [Credits](#credits)

---

## Overview

This project implements a **distributed storage system** with a reusable, event-driven framework at its core. The system distributes data across multiple storage nodes (minions) using RAID-like techniques, providing fault tolerance and parallel I/O operations. It integrates with the Linux **Network Block Device (NBD)** subsystem, allowing the distributed storage to appear as a standard block device to applications.

### What Makes This Interesting?

- **Framework-First Design**: A generic, reusable framework that can be adapted for various event-driven applications
- **Production-Grade Patterns**: Implements 8+ design patterns working in harmony
- **Real-World Integration**: NBD kernel integration for practical block device functionality
- **Concurrent Architecture**: Thread pool, reactor pattern, and asynchronous processing
- **Extensibility**: Plugin system for dynamic feature loading

---

## Key Features

### Framework Layer (Reusable Components)

- **Event-Driven Reactor**: Efficient I/O multiplexing using `select()` system call
- **Thread Pool**: Priority-based task execution with pause/resume/stop controls
- **Generic Factory**: Type-safe object creation with key-based registration
- **Singleton Management**: Thread-safe singleton implementation with double-checked locking
- **Publisher/Subscriber**: Decoupled event notification system
- **Task Scheduler**: Time-based task scheduling using POSIX timers
- **Asynchronous Logger**: Multi-level logging (TRACE to FATAL) with thread pool backend
- **Dynamic Plugin Loading**: Runtime library loading and directory monitoring

### Concrete Layer (Storage System)

- **Network Block Device (NBD) Integration**: Linux kernel block device support
- **RAID Manager**: Data distribution across multiple storage nodes
- **Minion Communication Protocol**: UDP-based client-server communication
- **Response Aggregation**: Centralized response tracking and management
- **Packet Management**: Fragmentation and reassembly for large data transfers

---

## Architecture

### High-Level System Design

```mermaid
graph TB
    Client[Client Application]
    NBD[NBD Proxy<br/>Linux Block Device]
    Raid[RAID Manager<br/>Data Distribution]
    Framework[Event-Driven Framework<br/>Reactor + ThreadPool + Factory]
    Minion1[Minion Node 1<br/>Storage]
    Minion2[Minion Node 2<br/>Storage]
    MinionN[Minion Node N<br/>Storage]
    Response[Response Manager<br/>Aggregation]

    Client -->|Read/Write| NBD
    NBD -->|Split Data| Raid
    Raid -->|Distribute| Framework
    Framework -->|UDP Packets| Minion1
    Framework -->|UDP Packets| Minion2
    Framework -->|UDP Packets| MinionN
    Minion1 -->|Response| Response
    Minion2 -->|Response| Response
    MinionN -->|Response| Response
    Response -->|Aggregate| NBD
    NBD -->|Complete| Client

    style Framework fill:#e1f5ff,stroke:#0288d1,stroke-width:3px
    style NBD fill:#fff3e0,stroke:#f57c00,stroke-width:2px
    style Raid fill:#f3e5f5,stroke:#7b1fa2,stroke-width:2px
```

### Framework Architecture

```mermaid
classDiagram
    class Framework {
        +Start()
        +Stop()
        -Reactor m_reactor
        -DirMonitor m_pluginsMonitor
    }

    class IInputProxy {
        <<interface>>
        +GetTaskData()
    }

    class ITaskData {
        <<interface>>
        +GetKey()
    }

    class ICommand {
        <<interface>>
        +Run()
    }

    class Reactor {
        +Add(fd, mode, callback)
        +Remove(fd, mode)
        +Run()
        +Stop()
    }

    class ThreadPool {
        +Add(task, priority)
        +Pause()
        +Resume()
        +Stop()
    }

    class Factory {
        +Add(key, createFunc)
        +Create(key, args)
    }

    class Singleton {
        +GetInstance()
    }

    Framework --> Reactor
    Framework --> ThreadPool
    Framework --> Factory
    Framework --> IInputProxy
    IInputProxy --> ITaskData
    Factory --> ICommand
    ThreadPool --|> Singleton
    Factory --|> Singleton
```

---

## Design Patterns

This project demonstrates **8+ design patterns** working together to create a robust, maintainable architecture:

### 1. **Reactor Pattern** ([reactor.hpp](framework/include/reactor.hpp))

- **Purpose**: Event demultiplexing for I/O operations
- **Implementation**: Uses `select()` for monitoring multiple file descriptors
- **Usage**: Core event loop that drives the entire framework

### 2. **Singleton Pattern** ([singelton.hpp](framework/include/singelton.hpp))

- **Purpose**: Ensure single instance of critical components
- **Implementation**: Thread-safe with double-checked locking and atomic operations
- **Used By**: ThreadPool, Factory, Scheduler, Logger, ResponseManager

### 3. **Factory Pattern** ([factory.hpp](framework/include/factory.hpp))

- **Purpose**: Dynamic object creation based on runtime keys
- **Implementation**: Generic template factory with function registration
- **Usage**: Creates appropriate ICommand objects based on task type

### 4. **Command Pattern** ([framework_interfaces.hpp](framework/include/framework_interfaces.hpp))

- **Purpose**: Encapsulate requests as objects
- **Implementation**: ICommand interface with Run() method
- **Usage**: MinionServerCommand, ResponseCommand for processing tasks

### 5. **Observer/Publisher-Subscriber** ([publisher.hpp](framework/include/publisher.hpp))

- **Purpose**: Decoupled event notification
- **Implementation**: Thread-safe with automatic cleanup on destruction
- **Usage**: Event notifications across components

### 6. **Template Method Pattern** (ThreadPool, Scheduler)

- **Purpose**: Define algorithm skeleton with customizable steps
- **Implementation**: ITask interface with Run() method
- **Usage**: Task execution in thread pool and scheduler

### 7. **Proxy Pattern** ([minion_proxy.hpp](concrete/include/minion_proxy.hpp), [nbd_proxy.hpp](concrete/include/nbd_proxy.hpp))

- **Purpose**: Provide surrogate/placeholder for another object
- **Implementation**:
  - MinionProxy: Client-side proxy for minion communication
  - NBDProxy: Proxy for kernel NBD device
  - IInputProxy: Abstract proxy for getting task data

### 8. **Strategy Pattern** (Implicit in Factory + Command)

- **Purpose**: Select algorithm at runtime
- **Implementation**: Different command strategies selected via factory
- **Usage**: Different handling for READ vs WRITE operations

### 9. **Object Pool Pattern** (ThreadPool)

- **Purpose**: Reuse expensive-to-create objects
- **Implementation**: Fixed pool of worker threads
- **Benefits**: Reduced thread creation/destruction overhead

### 10. **Priority Queue Pattern** ([priority_queue.hpp](framework/include/priority_queue.hpp))

- **Purpose**: Process tasks based on priority
- **Implementation**: Custom priority queue with comparator
- **Usage**: Thread pool task scheduling (LOW, MED, HIGH priorities)

---

## Usage Example

### Basic Framework Usage

```cpp
#include "framework.hpp"
#include "framework_interfaces.hpp"
#include <iostream>

using namespace dsi;

// Define your command key type
enum class CommandType { READ, WRITE };

// Implement a concrete command
class MyCommand : public ICommand {
public:
    void Run() override {
        std::cout << "Executing MyCommand!" << std::endl;
    }
};

// Implement task data
class MyTaskData : public ITaskData<CommandType> {
public:
    CommandType GetKey() const override { return CommandType::READ; }
};

// Implement input proxy
class MyInputProxy : public IInputProxy<CommandType> {
public:
    ITaskData<CommandType>* GetTaskData() override {
        return new MyTaskData();
    }
};

int main() {
    // Setup callbacks for file descriptors
    Framework<CommandType>::CallbackMap callbacks = {
        {{STDIN_FILENO, Reactor::Mode::READ}, new MyInputProxy()}
    };

    // Setup command creators
    Framework<CommandType>::CreatorsMap creators = {
        {CommandType::READ, [](ITaskData<CommandType>* data) -> ICommand* {
            return new MyCommand();
        }}
    };

    // Initialize and start framework
    Framework<CommandType> fw("/path/to/plugins", callbacks, creators);
    fw.Start();  // Runs until stopped

    return 0;
}
```

### Storage System Usage

```cpp
#include "nbd_proxy.hpp"
#include "raid_manager.hpp"
#include "minion_proxy.hpp"

// Setup minion nodes
std::vector<MinionProxy> minions = {
    MinionProxy("192.168.1.10", 8080),
    MinionProxy("192.168.1.11", 8080),
    MinionProxy("192.168.1.12", 8080)
};

// Initialize RAID manager
RaidManager raid(minions);

// Create NBD device
NBDProxy<int> nbd_device("/dev/nbd0", raid);

// Device is now ready for read/write operations
// Applications can use /dev/nbd0 as a regular block device
```

---

## System Flow

### Data Flow for Write Operation

```mermaid
sequenceDiagram
    participant App as Application
    participant NBD as NBD Proxy
    participant RAID as RAID Manager
    participant FW as Framework
    participant TP as ThreadPool
    participant M1 as Minion 1
    participant M2 as Minion 2
    participant RM as Response Manager

    App->>NBD: Write 1MB data
    NBD->>RAID: Split data
    RAID->>RAID: Divide into chunks
    RAID->>FW: Send chunk 1 (512KB)
    RAID->>FW: Send chunk 2 (512KB)
    FW->>TP: Create tasks
    TP->>M1: UDP packet (chunk 1)
    TP->>M2: UDP packet (chunk 2)
    M1->>M1: Write to storage
    M2->>M2: Write to storage
    M1->>RM: Send response
    M2->>RM: Send response
    RM->>RM: Aggregate responses
    RM->>NBD: All chunks written
    NBD->>App: Write complete
```

### Event Processing Flow

1. **Event Detection**: Reactor monitors file descriptors using `select()`
2. **Task Creation**: When event triggers, IInputProxy creates ITaskData
3. **Task Enqueueing**: Framework wraps data in TPTask and adds to ThreadPool
4. **Command Creation**: ThreadPool worker calls Factory to create ICommand
5. **Execution**: ICommand::Run() executes the actual business logic
6. **Response**: Results flow back through the response manager

---

## Testing

The project includes comprehensive unit and integration tests:

### Framework Tests (14 test suites)

- `async_injection_test.cpp` - Asynchronous action injection
- `dir_monitor_test.cpp` - Directory monitoring
- `dll_loader_test.cpp` - Dynamic library loading
- `factory_test.cpp` - Factory pattern
- `framework_test.cpp` - End-to-end framework
- `logger_test.cpp` - Logging system
- `priority_queue_test.cpp` - Priority queue
- `publisher_test.cpp` - Pub/Sub pattern
- `reactor_test.cpp` - Event reactor
- `scheduler_test.cpp` - Task scheduler
- `singelton_test.cpp` - Singleton pattern
- `thread_pool_test.cpp` - Thread pool
- `waitable_queue_test.cpp` - Blocking queue

### Concrete Tests (6 test suites)

- `minion_proxy_test.cpp` - Minion client communication
- `minion_server_test.cpp` - Minion server handling
- `nbd_proxy_test.cpp` - NBD device integration
- `raid_manager_test.cpp` - Data distribution
- `response_manager_test.cpp` - Response aggregation
- `udp_test.cpp` - UDP utilities

## Documentation

Detailed documentation is available in the `docs/` directory:

- **[Architecture Guide](docs/architecture.md)** - In-depth system architecture
- **[Design Patterns](docs/design_patterns.md)** - Detailed pattern explanations

---

## Technical Highlights

### Why This Project Stands Out

1. **Clean Architecture**: Clear separation between framework and application layers
2. **SOLID Principles**:

   - Single Responsibility: Each class has one clear purpose
   - Open/Closed: Extensible via plugins and factories
   - Liskov Substitution: Proper use of interfaces
   - Interface Segregation: Minimal, focused interfaces
   - Dependency Inversion: Depends on abstractions, not concretions

3. **Thread Safety**: Proper synchronization throughout

   - Atomic operations for singleton
   - Mutex-protected critical sections
   - Lock-free where possible (atomic flags)

4. **Resource Management**: RAII principles, proper cleanup
5. **Performance**:

   - Zero-copy where possible
   - Thread pool for parallelism
   - Event-driven I/O (no polling)
   - Priority-based scheduling

6. **Extensibility**:
   - Plugin system for dynamic features
   - Template-based generics
   - Factory for runtime polymorphism

---

### Technologies Used

- **Language**: C++17
- **Build System**: GNU Make
- **Threading**: POSIX Threads (pthread)
- **Networking**: BSD Sockets (UDP)
- **Kernel Integration**: Linux NBD (Network Block Device)
- **Testing**: Custom test harness

---
