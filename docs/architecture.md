# Architecture Deep Dive

## Table of Contents

- [System Overview](#system-overview)
- [Layered Architecture](#layered-architecture)
- [Framework Layer Design](#framework-layer-design)
- [Concrete Layer Design](#concrete-layer-design)
- [Data Flow Analysis](#data-flow-analysis)
- [Concurrency Model](#concurrency-model)
- [Memory Management](#memory-management)
- [Error Handling](#error-handling)
- [Performance Considerations](#performance-considerations)

---

## System Overview

The Distributed Storage Framework is built on a **layered architecture** with clear separation of concerns:

```
┌─────────────────────────────────────────────────────────┐
│              APPLICATION LAYER                          │
│         (Client Applications, File Systems)             │
└─────────────────────────────────────────────────────────┘
                         ↕
┌─────────────────────────────────────────────────────────┐
│            KERNEL INTERFACE LAYER                       │
│          (Linux NBD - Network Block Device)             │
└─────────────────────────────────────────────────────────┘
                         ↕
┌─────────────────────────────────────────────────────────┐
│            CONCRETE LAYER (Application Specific)        │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐  │
│  │ NBD Proxy    │  │ RAID Manager │  │ Response Mgr │  │
│  │              │  │              │  │              │  │
│  └──────────────┘  └──────────────┘  └──────────────┘  │
└─────────────────────────────────────────────────────────┘
                         ↕
┌─────────────────────────────────────────────────────────┐
│         FRAMEWORK LAYER (Reusable Infrastructure)       │
│  ┌──────────────────────────────────────────────────┐  │
│  │    Framework Orchestrator                        │  │
│  ├──────────────────────────────────────────────────┤  │
│  │  Reactor  │  ThreadPool  │  Factory  │  Logger   │  │
│  │  Scheduler│  Publisher   │ Singleton │ DirMonitor│  │
│  └──────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────┘
                         ↕
┌─────────────────────────────────────────────────────────┐
│              TRANSPORT LAYER                            │
│                 (UDP Sockets)                           │
└─────────────────────────────────────────────────────────┘
                         ↕
┌─────────────────────────────────────────────────────────┐
│              STORAGE NODES                              │
│   (Minion Servers - Distributed Storage - Rasbery pis)  │
└─────────────────────────────────────────────────────────┘
```

---

## Layered Architecture

### Layer 1: Framework Layer (Generic, Reusable)

**Purpose**: Provide generic, reusable infrastructure for event-driven applications.

**Key Components**:

1. **Reactor** - Event demultiplexing
2. **ThreadPool** - Task execution
3. **Factory** - Object creation
4. **Singleton** - Instance management
5. **Publisher/Subscriber** - Event notification
6. **Scheduler** - Timed tasks
7. **Logger** - Asynchronous logging
8. **Utilities** - Priority queues, waitable queues, etc.

**Design Philosophy**:

- **Generic**: Template-based, type-agnostic
- **Reusable**: No application-specific code
- **Extensible**: Plugin architecture
- **Thread-Safe**: Proper synchronization throughout

### Layer 2: Concrete Layer (Application-Specific)

**Purpose**: Implement distributed storage system using the framework.

**Key Components**:

1. **NBDProxy** - Kernel block device interface
2. **RaidManager** - Data distribution logic
3. **MinionProxy** - Client-side communication
4. **MinionServer** - Server-side handling
5. **ResponseManager** - Response aggregation
6. **UDP Utilities** - Network communication

**Design Philosophy**:

- **Leverages Framework**: Uses all framework components
- **Domain-Specific**: Storage system logic
- **Scalable**: Supports multiple minion nodes
- **Fault-Tolerant**: Handles network failures

---

## Framework Layer Design

### Core Abstraction: The Framework Template

```cpp
template <class KEY>
class Framework {
    // KEY = Type used to identify commands (enum, int, etc.)
};
```

The framework is built around three core interfaces:

#### 1. IInputProxy - Event Source Interface

```cpp
template <class KEY>
class IInputProxy {
public:
    virtual ~IInputProxy() = default;
    virtual ITaskData<KEY>* GetTaskData() = 0;
};
```

**Responsibility**: When an event occurs (e.g., data arrives on socket), create task data.

**Concrete Implementations**:

- `MinionServerProxy` - Reads UDP packets from minion clients
- `NBDProxy` - Reads NBD requests from kernel

#### 2. ITaskData - Task Information Interface

```cpp
template <class KEY>
class ITaskData {
public:
    virtual ~ITaskData() = default;
    virtual KEY GetKey() const = 0;
    KEY m_key;
};
```

**Responsibility**: Encapsulate task-specific data and identify which command to create.

**Concrete Implementations**:

- `MinionServerData` - Contains packet data, sender IP, file descriptor
- `NBDData` - Contains NBD request/reply structures

#### 3. ICommand - Action Interface

```cpp
class ICommand {
public:
    virtual ~ICommand() = default;
    virtual void Run() = 0;
};
```

**Responsibility**: Execute the actual business logic.

**Concrete Implementations**:

- `MinionServerCommand` - Writes data to minion storage, sends response
- `ResponseCommand` - Aggregates responses, updates status

### Event Flow Through Framework

```mermaid
flowchart LR
    A[Event on FD] --> B{Reactor Detects}
    B --> C[Call Callback]
    C --> D[IInputProxy::GetTaskData]
    D --> E[Create ITaskData]
    E --> F[Wrap in TPTask]
    F --> G[Add to ThreadPool]
    G --> H[Worker Thread Picks Up]
    H --> I[Factory::Create]
    I --> J[Get ICommand]
    J --> K[ICommand::Run]
    K --> L[Execute Logic]

    style A fill:#e3f2fd
    style B fill:#fff3e0
    style G fill:#f3e5f5
    style I fill:#e8f5e9
    style K fill:#fce4ec
```

### Reactor Pattern Implementation

**File**: [framework/include/reactor.hpp](../framework/include/reactor.hpp)

The Reactor is the heart of the event-driven architecture:

```cpp
class Reactor {
public:
    enum Mode { READ, WRITE };

    void Add(int fd, Mode mode, const Callback& callback);
    void Remove(int fd, Mode mode);
    void Run();   // Main event loop
    void Stop();  // Stop the event loop
};
```

**Implementation Details**:

- Uses `select()` system call for I/O multiplexing
- Maintains two `fd_set` structures (READ and WRITE)
- Maps `(fd, mode)` pairs to callbacks using hash map
- Runs until `Stop()` is called (atomic boolean flag)

**Event Loop Pseudocode**:

```
while (m_isRunning) {
    fd_set read_fds = m_fd_sets[READ];
    fd_set write_fds = m_fd_sets[WRITE];

    select(max_fd, &read_fds, &write_fds, NULL, NULL);

    for each (fd, mode) in event_handlers:
        if FD_ISSET(fd, corresponding_set):
            callback();  // Execute registered callback
}
```

### ThreadPool Pattern Implementation

**File**: [framework/include/thread_pool.hpp](../framework/include/thread_pool.hpp)

Priority-based thread pool with advanced features:

```cpp
class ThreadPool {
public:
    enum class Priority { LOW = 1, MED = 2, HIGH = 3 };

    void Add(std::shared_ptr<ITask> task, Priority priority);
    void Pause();   // Pause all threads
    void Resume();  // Resume execution
    void Stop();    // Graceful shutdown
    void SetNumOfThreads(size_t num);  // Dynamic resizing
};
```

**Key Features**:

1. **Priority Queue**: Tasks executed by priority (HIGH > MED > LOW)
2. **Waitable Queue**: Threads block when queue is empty (no busy-waiting)
3. **Pause/Resume**: Control execution without destroying threads
4. **Dynamic Sizing**: Add/remove threads at runtime
5. **Singleton**: Shared across application

**Worker Thread Logic**:

```
while (not stopped) {
    if (paused) {
        wait_on_semaphore();
    }

    task = m_task_queue.Pop();  // Blocks if empty

    if (task is stop_task) {
        break;
    }

    task->Run();
}
```

### Factory Pattern Implementation

**File**: [framework/include/factory.hpp](../framework/include/factory.hpp)

Generic factory with function-based creators:

```cpp
template <typename KEY, typename IBASE, typename... ARGS>
class Factory {
    using CreateFunc = std::function<IBASE*(ARGS...)>;

public:
    void Add(KEY key, CreateFunc creator);
    std::shared_ptr<IBASE> Create(KEY key, ARGS... args);
};
```

**Usage in Framework**:

```cpp
// Registration (during initialization)
factory->Add(CommandType::READ, [](ITaskData* data) {
    return new ReadCommand(data);
});

// Creation (during runtime)
std::shared_ptr<ICommand> cmd = factory->Create(key, taskData);
cmd->Run();
```

**Benefits**:

- Decouples object creation from usage
- Supports runtime registration (plugins!)
- Type-safe with templates
- Automatic memory management with `shared_ptr`

### Singleton Pattern Implementation

**File**: [framework/include/singelton.hpp](../framework/include/singelton.hpp)

Thread-safe singleton with **double-checked locking**:

```cpp
template <typename T>
template <typename... ARGS>
T* Singleton<T>::GetInstance(ARGS... args) {
    T* tmp = m_instance.load(std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_acquire);

    if (tmp == nullptr) {  // First check (fast path)
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);

        if (tmp == nullptr) {  // Second check (under lock)
            tmp = new T(std::forward<ARGS>(args)...);
            std::atomic_thread_fence(std::memory_order_release);
            m_instance.store(tmp, std::memory_order_relaxed);
            std::atexit([] { delete m_instance; });
        }
    }

    return tmp;
}
```

**Why Double-Checked Locking?**

- **Performance**: Avoid mutex lock on every access
- **Thread-Safe**: Prevent race conditions during initialization
- **Memory Barriers**: Ensure proper ordering across threads

**Used By**:

- ThreadPool (one pool per application)
- Factory (one factory per KEY type)
- Scheduler (one scheduler per application)
- Logger (one logger per application)
- ResponseManager (centralized response tracking)

---

## Concrete Layer Design

### NBD Proxy - Kernel Block Device Interface

**File**: [concrete/include/nbd_proxy.hpp](../concrete/include/nbd_proxy.hpp)

Integrates with Linux Network Block Device subsystem:

```cpp
template <typename T>
class NBDProxy : public IInputProxy<T> {
public:
    NBDProxy(const char* device_path, RaidManager& raid);
    ITaskData<T>* GetTaskData() override;

private:
    int m_nbd_fd;           // NBD device file descriptor
    int m_socket_pair[2];   // Unix socket pair for NBD
    RaidManager& m_raid;
};
```

**NBD Protocol Flow**:

```
1. Application writes to /dev/nbd0
2. Kernel NBD driver sends request through socket
3. NBDProxy reads request (Read/Write, offset, length)
4. For WRITE: Send data to RaidManager
5. For READ: Retrieve data from RaidManager
6. Send reply back through socket
7. Kernel completes I/O operation
```

**Request Structure**:

```cpp
struct nbd_request {
    uint32_t magic;     // NBD_REQUEST_MAGIC
    uint32_t type;      // NBD_CMD_READ / NBD_CMD_WRITE
    char handle[8];     // Request identifier
    uint64_t from;      // Offset
    uint32_t len;       // Length
};
```

### RAID Manager - Data Distribution

**File**: [concrete/include/raid_manager.hpp](../concrete/include/raid_manager.hpp)

Distributes data across multiple minion nodes:

```cpp
class RaidManager {
public:
    struct Divider {
        size_t minion_index;
        size_t offset;
        size_t length;
    };

    std::vector<Divider> DivideData(size_t offset, size_t length);
    void WriteData(const void* data, size_t offset, size_t length);
    void ReadData(void* buffer, size_t offset, size_t length);

private:
    std::vector<MinionProxy> m_minions;
    size_t m_minion_capacity;
};
```

**Distribution Strategy** (example):

```
Total Data: 1MB
Minions: 3
Strategy: Striping (RAID-0 like)

Chunk 1: Bytes [0    - 341KB] → Minion 0
Chunk 2: Bytes [341KB - 682KB] → Minion 1
Chunk 3: Bytes [682KB - 1MB  ] → Minion 2
```

**Benefits**:

- **Parallelism**: Concurrent I/O to multiple nodes
- **Load Balancing**: Evenly distributed data
- **Scalability**: Easy to add more minions

### Minion Proxy - Client Communication

**File**: [concrete/include/minion_proxy.hpp](../concrete/include/minion_proxy.hpp)

Handles client-side communication with minion servers:

```cpp
struct packet_t {
    size_t current_packet;  // Packet number
    size_t n_of_packets;    // Total packets
    size_t len;             // Data length
    size_t offset;          // Storage offset
    size_t uid;             // Unique request ID
    int res_port;           // Response port
    bool is_read;           // Read or write
    // Followed by actual data
};

class MinionProxy {
public:
    void Write(const void* data, size_t offset, size_t length, size_t uid);
    void Read(void* buffer, size_t offset, size_t length, size_t uid);

private:
    std::string m_ip;
    int m_port;
    int m_socket_fd;
};
```

**Packet Fragmentation**:
Large data is split into multiple packets:

```
Data Size: 1MB
Max Packet: 64KB
Result: 16 packets (numbered 0-15)

Each packet contains:
- current_packet: 0, 1, 2, ... 15
- n_of_packets: 16
- uid: Same for all packets of this request
- Data chunk
```

### Minion Server - Server-Side Handler

**File**: [concrete/include/minion_server.hpp](../concrete/include/minion_server.hpp)

Implements framework interfaces for server-side processing:

```cpp
template <typename KEY>
class MinionServerProxy : public IInputProxy<KEY> {
    // Reads packets from UDP socket
};

template <typename KEY>
class MinionServerData : public ITaskData<KEY> {
    // Contains packet data, sender IP
};

template <typename KEY>
class MinionServerCommand : public ICommand {
    void Run() override {
        // 1. Extract packet data
        // 2. Write to minion storage buffer
        // 3. Send response to client
    }
};
```

**Server Processing Flow**:

```
1. Reactor detects data on UDP socket
2. MinionServerProxy::GetTaskData() creates MinionServerData
   - Reads packet from socket
   - Extracts sender IP
3. ThreadPool worker picks up task
4. Factory creates MinionServerCommand
5. MinionServerCommand::Run():
   - Writes data to storage at specified offset
   - Creates response packet
   - Sends response to client's response port
```

### Response Manager - Response Aggregation

**File**: [concrete/include/response_manager.hpp](../concrete/include/response_manager.hpp)

Tracks responses from multiple minions:

```cpp
enum class PacketStatus {
    SEND,      // Packet sent, awaiting response
    RECEIVED,  // Response received
    STARTED,   // Operation started
    FINISHED   // Operation completed
};

template <typename KEY>
class ResponseManagerProxy : public IInputProxy<KEY> {
    // Singleton that manages all responses
    std::map<size_t, std::vector<PacketStatus>> m_response_map;  // uid -> status[]
};
```

**Response Tracking**:

```
Request UID: 12345
Packets: 10

Initial State:
response_map[12345] = [SEND, SEND, SEND, ..., SEND]  // 10 entries

As responses arrive:
response_map[12345] = [RECEIVED, RECEIVED, SEND, RECEIVED, ...]

When all RECEIVED:
response_map[12345] = [FINISHED, FINISHED, ..., FINISHED]
Operation complete!
```

---

## Data Flow Analysis

### Complete Write Operation Flow

```mermaid
sequenceDiagram
    autonumber
    participant App as Application
    participant Kernel as Linux Kernel
    participant NBD as NBDProxy
    participant RAID as RaidManager
    participant MP as MinionProxy
    participant Reactor as Reactor
    participant TP as ThreadPool
    participant MS as MinionServer
    participant RM as ResponseManager

    App->>Kernel: write(/dev/nbd0, data, 1MB)
    Kernel->>NBD: NBD Request (WRITE, offset, len)
    NBD->>RAID: DivideData(offset, 1MB)
    RAID-->>NBD: [Divider{m0,off0,len0}, Divider{m1,off1,len1}, ...]

    loop For each divider
        NBD->>MP: Write(data, offset, len, uid)
        MP->>MP: Fragment into packets
        loop For each packet
            MP->>MS: UDP packet
        end
    end

    Note over MS: Packets arrive on UDP socket
    Reactor->>Reactor: select() detects data
    Reactor->>TP: Add task (MED priority)
    TP->>MS: Worker executes MinionServerCommand
    MS->>MS: Write to storage
    MS->>RM: Send response packet

    RM->>RM: Track response by UID
    RM->>RM: Check if all packets received
    RM-->>NBD: All responses complete
    NBD->>Kernel: NBD Reply (success)
    Kernel-->>App: write() returns
```

### Read Operation Flow

Similar to write, but data flows in reverse:

1. NBD request arrives (READ command)
2. RAID divides request across minions
3. MinionProxy sends READ packets (is_read = true)
4. MinionServer reads from storage
5. MinionServer sends data in response
6. ResponseManager aggregates data
7. NBDProxy reassembles and returns to kernel

---

## Concurrency Model

### Thread Architecture

```
Main Thread:
├─ Reactor::Run() - Event loop
└─ Handles all I/O events

ThreadPool Workers (N threads):
├─ Worker 1 - Executes commands
├─ Worker 2 - Executes commands
├─ ...
└─ Worker N - Executes commands

Logger Thread (1 thread):
└─ Asynchronous log writing

Scheduler Thread (1 thread):
└─ Timer-based task execution
```

### Synchronization Primitives

| Component       | Synchronization            | Purpose                             |
| --------------- | -------------------------- | ----------------------------------- |
| Singleton       | Mutex + Atomic             | Thread-safe initialization          |
| ThreadPool      | Mutex + Semaphore          | Task queue protection, pause/resume |
| WaitableQueue   | Mutex + Condition Variable | Producer-consumer                   |
| Publisher       | Mutex                      | Subscriber list protection          |
| Reactor         | Atomic bool                | Stop flag                           |
| ResponseManager | Mutex                      | Response map protection             |

### Lock-Free Design

Where possible, lock-free techniques are used:

- **Atomic flags** for stopping (Reactor, ThreadPool)
- **Read-mostly** data structures (Factory after initialization)
- **Thread-local** storage where applicable

---

### Object Lifetime

```cpp
// Example: Task lifecycle
IInputProxy creates ITaskData (heap)
    ↓
Framework wraps in TPTask (shared_ptr)
    ↓
ThreadPool stores shared_ptr
    ↓
Worker executes, shared_ptr goes out of scope
    ↓
ITaskData deleted automatically
```

---

### Scalability

**Vertical Scaling** (single machine):

- Thread pool size = hardware concurrency
- Reactor can handle 100s of connections

**Horizontal Scaling** (multiple machines):

- Add more minion nodes

---

**This architecture provides a solid foundation for building high-performance, event-driven distributed systems in C++.**
