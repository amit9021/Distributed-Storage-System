# Design Patterns Deep Dive

This document provides an in-depth analysis of all design patterns used in the Distributed Storage Framework, with code examples and explanations of how they work together.

---

## Table of Contents

1. [Reactor Pattern](#1-reactor-pattern)
2. [Singleton Pattern](#2-singleton-pattern)
3. [Factory Pattern](#3-factory-pattern)
4. [Command Pattern](#4-command-pattern)
5. [Observer/Publisher-Subscriber Pattern](#5-observerpublisher-subscriber-pattern)
6. [Template Method Pattern](#6-template-method-pattern)
7. [Proxy Pattern](#7-proxy-pattern)
8. [Strategy Pattern](#8-strategy-pattern)
9. [Object Pool Pattern](#9-object-pool-pattern)
10. [Priority Queue Pattern](#10-priority-queue-pattern)
11. [Pattern Interactions](#pattern-interactions)

---

## 1. Reactor Pattern

**Category**: Concurrency Pattern
**File**: [framework/include/reactor.hpp](../framework/include/reactor.hpp)
**Purpose**: Handle multiple I/O events from different sources efficiently

### Problem It Solves

In event-driven systems, you need to monitor multiple I/O sources (sockets, pipes, files) and respond when data is available. Creating a thread per source is wasteful. Polling is inefficient.

### Solution

The Reactor pattern uses synchronous event demultiplexing (via `select()`, `poll()`, or `epoll()`) to wait for events on multiple sources and dispatch to appropriate handlers.

### Implementation

```cpp
class Reactor {
    using Callback = std::function<void()>;

public:
    enum Mode { READ, WRITE };

    void Add(int fd, Mode mode, const Callback& callback) {
        // Register callback for file descriptor
        m_eventHandlers[{fd, mode}] = callback;
        FD_SET(fd, &fd_sets[mode]);
        m_max_fd = std::max(m_max_fd, fd);
    }

    void Run() {
        m_isRunning = true;
        while (m_isRunning) {
            fd_set read_fds = fd_sets[READ];
            fd_set write_fds = fd_sets[WRITE];

            // Block until event occurs
            select(m_max_fd + 1, &read_fds, &write_fds, NULL, NULL);

            // Dispatch events
            for (auto& [key, callback] : m_eventHandlers) {
                auto [fd, mode] = key;
                fd_set* set = (mode == READ) ? &read_fds : &write_fds;

                if (FD_ISSET(fd, set)) {
                    callback();  // Execute registered handler
                }
            }
        }
    }

    void Stop() {
        m_isRunning = false;
    }

private:
    std::unordered_map<std::pair<int, Mode>, Callback, PairHash> m_eventHandlers;
    std::atomic<bool> m_isRunning;
    fd_set fd_sets[2];
    int m_max_fd;
};
```

### Usage Example

```cpp
// Setup reactor
Reactor reactor;

// Add socket event handler
int socket_fd = create_socket();
reactor.Add(socket_fd, Reactor::READ, [socket_fd]() {
    char buffer[1024];
    recv(socket_fd, buffer, sizeof(buffer), 0);
    process_data(buffer);
});

// Run event loop
reactor.Run();  // Blocks until Stop() is called
```

### Benefits

- **Scalability**: Handles thousands of connections with a single thread
- **Efficiency**: No polling, CPU sleeps until events occur
- **Simplicity**: Clear separation of event detection and handling

### Real-World Usage in Project

```cpp
// In Framework constructor
for (auto& event : eventsCallbacks) {
    m_reactor.Add(event.first.first, event.first.second, [event]() {
        // When data arrives on socket:
        ITaskData<KEY>* task_data = event.second->GetTaskData();
        auto task = std::make_shared<TPTask>(task_data);
        ThreadPool::GetInstance()->Add(task, ThreadPool::Priority::MED);
    });
}
```

---

## 2. Singleton Pattern

**Category**: Creational Pattern
**File**: [framework/include/singelton.hpp](../framework/include/singelton.hpp)
**Purpose**: Ensure a class has only one instance with global access

### Problem It Solves

Some components should have exactly one instance:
- ThreadPool (shared worker threads)
- Factory (shared object creators)
- Logger (centralized logging)
- ResponseManager (centralized response tracking)

### Solution

Thread-safe singleton using double-checked locking with atomic operations.

### Implementation

```cpp
template <typename T>
class Singleton {
public:
    Singleton() = delete;  // Prevent instantiation
    ~Singleton() = delete;
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;

    template <typename... ARGS>
    static T* GetInstance(ARGS... args) {
        // Fast path: already initialized
        T* tmp = m_instance.load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);

        if (tmp == nullptr) {
            std::lock_guard<std::mutex> lock(m_mutex);

            // Check again under lock (double-checked locking)
            tmp = m_instance.load(std::memory_order_relaxed);
            if (tmp == nullptr) {
                tmp = new T(std::forward<ARGS>(args)...);
                std::atomic_thread_fence(std::memory_order_release);
                m_instance.store(tmp, std::memory_order_relaxed);

                // Automatic cleanup on program exit
                std::atexit([]{ delete m_instance; });
            }
        }

        return tmp;
    }

private:
    static std::atomic<T*> m_instance;
    static std::mutex m_mutex;
};
```

### Why Double-Checked Locking?

**First Check (Outside Lock)**:
- Avoids mutex lock on every access (performance)
- Most calls hit this fast path

**Second Check (Inside Lock)**:
- Prevents race condition when two threads both find `tmp == nullptr`
- Only one thread creates the instance

**Memory Barriers**:
- `acquire` fence: Ensures we see initialization from other threads
- `release` fence: Ensures our initialization is visible to other threads

### Usage Example

```cpp
// Get singleton instance
auto* thread_pool = Singleton<ThreadPool>::GetInstance(8);  // 8 threads

// All future calls return the same instance
auto* same_pool = Singleton<ThreadPool>::GetInstance();
assert(thread_pool == same_pool);  // True!
```

### Thread Safety Proof

**Scenario**: Two threads call GetInstance() simultaneously

```
Thread A                          Thread B
--------                          --------
Load m_instance (null)            Load m_instance (null)
Try to acquire lock               Try to acquire lock
Acquire lock                      Blocks on lock
Check again (still null)          ...
Create new T                      ...
Store m_instance                  ...
Release lock                      Acquire lock
                                  Check again (NOT null!)
                                  Return existing instance
                                  Release lock
```

### Used By

| Component | Reason |
|-----------|--------|
| ThreadPool | Share worker threads across application |
| Factory | Share registered creators |
| Logger | Centralized log management |
| Scheduler | Single timing wheel |
| ResponseManager | Centralized response tracking |

---

## 3. Factory Pattern

**Category**: Creational Pattern
**File**: [framework/include/factory.hpp](../framework/include/factory.hpp)
**Purpose**: Create objects without specifying exact class

### Problem It Solves

The framework doesn't know what concrete commands exist. New command types should be addable without modifying framework code. This requires runtime polymorphism with object creation.

### Solution

Generic factory that maps keys to creator functions.

### Implementation

```cpp
template <typename KEY, typename IBASE, typename... ARGS>
class Factory {
    using CreateFunc = std::function<IBASE*(ARGS...)>;

public:
    // Register creator function
    void Add(KEY key, CreateFunc creator) {
        m_creator_map[key] = creator;
    }

    // Create object by key
    std::shared_ptr<IBASE> Create(KEY key, ARGS... args) {
        if (m_creator_map.find(key) == m_creator_map.end()) {
            throw std::runtime_error("Constructor for key not found.");
        }

        return std::shared_ptr<IBASE>(
            m_creator_map[key](std::forward<ARGS>(args)...)
        );
    }

private:
    std::unordered_map<KEY, CreateFunc> m_creator_map;
    friend Singleton<Factory>;
};
```

### Usage Example

```cpp
// Define command types
enum class CommandType { READ, WRITE, DELETE };

// Define commands
class ReadCommand : public ICommand {
public:
    ReadCommand(ITaskData<CommandType>* data) : m_data(data) {}
    void Run() override { /* read logic */ }
private:
    ITaskData<CommandType>* m_data;
};

class WriteCommand : public ICommand {
public:
    WriteCommand(ITaskData<CommandType>* data) : m_data(data) {}
    void Run() override { /* write logic */ }
private:
    ITaskData<CommandType>* m_data;
};

// Get factory instance
using MyFactory = Factory<CommandType, ICommand, ITaskData<CommandType>*>;
auto* factory = Singleton<MyFactory>::GetInstance();

// Register creators
factory->Add(CommandType::READ, [](ITaskData<CommandType>* data) {
    return new ReadCommand(data);
});

factory->Add(CommandType::WRITE, [](ITaskData<CommandType>* data) {
    return new WriteCommand(data);
});

// Use factory
ITaskData<CommandType>* task_data = get_task_data();
CommandType key = task_data->GetKey();  // e.g., READ

auto command = factory->Create(key, task_data);
command->Run();  // Executes ReadCommand::Run()
```

### How It Works in Framework

```cpp
// In Framework constructor
auto* m_factory = Singleton<Factory<KEY, ICommand, ITaskData<KEY>*>>::GetInstance();

for (auto& creator : creators) {
    m_factory->Add(creator.first, creator.second);
}

// In TPTask::Run()
KEY k = m_taskData->GetKey();
auto command = m_factory->Create(k, m_taskData);
command->Run();
```

### Benefits

- **Open/Closed Principle**: Add new commands without modifying factory
- **Type Safety**: Template ensures type correctness
- **Flexibility**: Creator functions can be lambdas, function pointers, or functors
- **Decoupling**: Framework doesn't know about concrete command types

---

## 4. Command Pattern

**Category**: Behavioral Pattern
**File**: [framework/include/framework_interfaces.hpp](../framework/include/framework_interfaces.hpp)
**Purpose**: Encapsulate requests as objects

### Problem It Solves

Different events require different actions. We need a uniform interface for executing varied operations, with support for queueing, logging, and undo.

### Solution

Encapsulate each action as a command object with a common `Run()` interface.

### Implementation

```cpp
// Base interface
class ICommand {
public:
    virtual ~ICommand() = default;
    virtual void Run() = 0;
};

// Concrete command
template <typename KEY>
class MinionServerCommand : public ICommand {
public:
    MinionServerCommand(ITaskData<KEY>* task) : m_task(task) {}

    void Run() override {
        MinionServerData<KEY>* data = dynamic_cast<MinionServerData<KEY>*>(m_task);

        // Extract packet
        packet_t packet;
        memcpy(&packet, data->GetBuffer(), sizeof(packet_t));

        // Execute action
        if (!packet.is_read) {
            // Write to storage
            memcpy(data->GetMinionPtr() + packet.offset,
                   data->GetBuffer() + sizeof(packet_t),
                   packet.len);
        }

        // Send response
        minion_response_t response = {
            .current_packet = packet.current_packet,
            .uid = packet.uid,
            .status = PacketStatus::FINISHED
        };

        int response_fd = ConnectUDPServer(data->GetSenderIp(), port, AF_INET, &res);
        send(response_fd, &response, sizeof(response), 0);
    }

private:
    ITaskData<KEY>* m_task;
};
```

### Command Lifecycle

```mermaid
graph LR
    A[Event Occurs] --> B[IInputProxy Creates ITaskData]
    B --> C[Factory Creates ICommand]
    C --> D[ThreadPool Executes]
    D --> E[ICommand::Run]
    E --> F[Command Destroyed]

    style C fill:#e1f5ff
    style E fill:#f3e5f5
```

### Benefits

- **Decoupling**: Invoker (ThreadPool) doesn't know what command does
- **Queueing**: Commands can be queued (priority queue in thread pool)
- **Logging**: Can log before/after Run()
- **Undo**: Could store state for undo operations

### Commands in the Project

| Command | Purpose | File |
|---------|---------|------|
| MinionServerCommand | Process minion write requests | [minion_server.hpp](../concrete/include/minion_server.hpp) |
| ResponseCommand | Aggregate responses | [response_manager.hpp](../concrete/include/response_manager.hpp) |
| NBDCommand | Process NBD read/write | [nbd_proxy.hpp](../concrete/include/nbd_proxy.hpp) |

---

## 5. Observer/Publisher-Subscriber Pattern

**Category**: Behavioral Pattern
**File**: [framework/include/publisher.hpp](../framework/include/publisher.hpp)
**Purpose**: Define one-to-many dependency for event notification

### Problem It Solves

Multiple objects need to be notified when an event occurs, without tight coupling between notifier and observers.

### Solution

Publisher maintains a list of subscribers and notifies them when events occur.

### Implementation

```cpp
template <typename NOTIFICATION>
class Publisher {
public:
    void Subscribe(ISubscriber<NOTIFICATION>* subscriber) {
        m_subscribers.push_back(subscriber);
    }

    void Unsubscribe(ISubscriber<NOTIFICATION>* subscriber) {
        std::lock_guard<std::mutex> lock(write_lock_mutex);
        auto it = std::find(m_subscribers.begin(), m_subscribers.end(), subscriber);
        if (it != m_subscribers.end()) {
            m_subscribers.erase(it);
        }
    }

    void Notify(const NOTIFICATION& notification) {
        std::lock_guard<std::mutex> lock(write_lock_mutex);
        for (ISubscriber<NOTIFICATION>* sub : m_subscribers) {
            sub->Update(notification);  // Polymorphic call
        }
    }

    ~Publisher() {
        // Notify subscribers of publisher death
        for (ISubscriber<NOTIFICATION>* sub : m_subscribers) {
            sub->OnPublisherDeath();
        }
    }

private:
    std::vector<ISubscriber<NOTIFICATION>*> m_subscribers;
    std::mutex write_lock_mutex;
};

template <typename NOTIFICATION>
class ISubscriber {
public:
    explicit ISubscriber(Publisher<NOTIFICATION>* publisher) : m_publisher(publisher) {
        if (m_publisher) {
            m_publisher->Subscribe(this);
        }
    }

    virtual ~ISubscriber() {
        if (m_publisher) {
            m_publisher->Unsubscribe(this);
        }
    }

private:
    friend class Publisher<NOTIFICATION>;
    Publisher<NOTIFICATION>* m_publisher;
    virtual void Update(const NOTIFICATION& notification) = 0;
    void OnPublisherDeath() { m_publisher = nullptr; }
};
```

### Usage Example

```cpp
// Define notification type
struct StatusNotification {
    int minion_id;
    bool is_online;
};

// Publisher
Publisher<StatusNotification> minion_status_publisher;

// Subscriber
class Dashboard : public ISubscriber<StatusNotification> {
public:
    Dashboard(Publisher<StatusNotification>* pub) : ISubscriber(pub) {}

private:
    void Update(const StatusNotification& notif) override {
        std::cout << "Minion " << notif.minion_id
                  << " is " << (notif.is_online ? "online" : "offline")
                  << std::endl;
    }
};

// Usage
Dashboard dashboard(&minion_status_publisher);

// When status changes
minion_status_publisher.Notify({1, true});  // Minion 1 is online
```

### Thread Safety

- **Mutex Protection**: Subscriber list protected during modification
- **RAII**: Automatic subscribe/unsubscribe in constructor/destructor
- **Dangling Pointer Prevention**: OnPublisherDeath() prevents access to deleted publisher

### Benefits

- **Decoupling**: Publisher doesn't know concrete subscriber types
- **Dynamic**: Subscribers can be added/removed at runtime
- **Broadcast**: One event notifies many observers
- **Automatic Cleanup**: RAII handles subscription lifecycle

---

## 6. Template Method Pattern

**Category**: Behavioral Pattern
**Files**: [thread_pool.hpp](../framework/include/thread_pool.hpp), [scheduler.hpp](../framework/include/scheduler.hpp)
**Purpose**: Define algorithm skeleton, let subclasses override specific steps

### Problem It Solves

We want a standard task execution framework, but allow custom task implementations.

### Solution

Define ITask interface with Run() method. ThreadPool provides the execution framework.

### Implementation

```cpp
class ThreadPool {
public:
    class ITask {
    public:
        virtual void Run() = 0;  // Template method
        virtual ~ITask() = default;
    };

    void Add(std::shared_ptr<ITask> task, Priority priority);

private:
    static void WorkerFunc(ThreadPool* pool) {
        while (not stopped) {
            auto [task, priority] = pool->m_task_queue.Pop();

            // Framework-provided logic (before)
            if (paused) wait();

            // User-defined logic
            task->Run();  // Polymorphic call

            // Framework-provided logic (after)
            // Could add logging, timing, etc.
        }
    }
};
```

### Concrete Task Example

```cpp
class MyTask : public ThreadPool::ITask {
public:
    void Run() override {
        // Custom logic
        std::cout << "Executing my task!" << std::endl;
    }
};

// Usage
auto task = std::make_shared<MyTask>();
thread_pool->Add(task, ThreadPool::Priority::HIGH);
```

### Framework's Internal Use

```cpp
class TPTask : public ThreadPool::ITask {
public:
    explicit TPTask(ITaskData<KEY>* taskData) : m_taskData(taskData) {}

    void Run() override {
        KEY k = m_taskData->GetKey();
        auto* factory = Singleton<Factory<...>>::GetInstance();
        std::shared_ptr<ICommand> command = factory->Create(k, m_taskData);
        command->Run();
    }

private:
    ITaskData<KEY>* m_taskData;
};
```

### Benefits

- **Code Reuse**: Worker logic is in ThreadPool, not duplicated per task
- **Flexibility**: Each task can have unique behavior
- **Consistent Interface**: All tasks executed the same way

---

## 7. Proxy Pattern

**Category**: Structural Pattern
**Files**: [minion_proxy.hpp](../concrete/include/minion_proxy.hpp), [nbd_proxy.hpp](../concrete/include/nbd_proxy.hpp), [framework_interfaces.hpp](../framework/include/framework_interfaces.hpp)
**Purpose**: Provide surrogate/placeholder for another object

### Problem It Solves

We need to control access to remote objects (minion servers), kernel objects (NBD device), or delay object creation until needed.

### Types of Proxies in Project

#### 1. Remote Proxy (MinionProxy)

Represents remote minion server locally.

```cpp
class MinionProxy {
public:
    MinionProxy(const std::string& ip, int port) : m_ip(ip), m_port(port) {
        m_socket_fd = ConnectUDPServer(ip.c_str(), std::to_string(port).c_str());
    }

    void Write(const void* data, size_t offset, size_t length, size_t uid) {
        // Client doesn't know about network details
        // Proxy handles fragmentation, protocol, etc.

        size_t num_packets = (length + MAX_PACKET - 1) / MAX_PACKET;

        for (size_t i = 0; i < num_packets; ++i) {
            packet_t packet = {
                .current_packet = i,
                .n_of_packets = num_packets,
                .len = std::min(MAX_PACKET, length - i * MAX_PACKET),
                .offset = offset + i * MAX_PACKET,
                .uid = uid,
                .is_read = false
            };

            send(m_socket_fd, &packet, sizeof(packet), 0);
            send(m_socket_fd, data + i * MAX_PACKET, packet.len, 0);
        }
    }

private:
    std::string m_ip;
    int m_port;
    int m_socket_fd;
};
```

**Benefit**: Client code just calls `proxy.Write(data, ...)`, doesn't deal with sockets, packets, or network errors.

#### 2. Virtual Proxy (NBDProxy)

Provides interface to Linux kernel NBD subsystem.

```cpp
template <typename T>
class NBDProxy : public IInputProxy<T> {
public:
    NBDProxy(const char* device_path, RaidManager& raid)
        : m_raid(raid) {
        // Setup NBD device
        m_nbd_fd = open(device_path, O_RDWR);
        socketpair(AF_UNIX, SOCK_STREAM, 0, m_socket_pair);

        ioctl(m_nbd_fd, NBD_SET_SOCK, m_socket_pair[0]);
        ioctl(m_nbd_fd, NBD_SET_SIZE, DEVICE_SIZE);
        ioctl(m_nbd_fd, NBD_DO_IT);  // Blocking until disconnect
    }

    ITaskData<T>* GetTaskData() override {
        // Read NBD request from kernel
        nbd_request request;
        read(m_socket_pair[1], &request, sizeof(request));

        return new NBDData<T>(request, m_raid);
    }

private:
    int m_nbd_fd;
    int m_socket_pair[2];
    RaidManager& m_raid;
};
```

**Benefit**: Abstracts complex NBD protocol from rest of code.

#### 3. Abstract Proxy (IInputProxy)

Defines interface for getting task data from various sources.

```cpp
template <class KEY>
class IInputProxy {
public:
    virtual ~IInputProxy() = default;
    virtual ITaskData<KEY>* GetTaskData() = 0;
};

// Concrete implementations
template <typename KEY>
class MinionServerProxy : public IInputProxy<KEY> {
    ITaskData<KEY>* GetTaskData() override {
        // Read from UDP socket
        return new MinionServerData<KEY>(...);
    }
};

template <typename KEY>
class NBDProxy : public IInputProxy<KEY> {
    ITaskData<KEY>* GetTaskData() override {
        // Read from NBD socket
        return new NBDData<KEY>(...);
    }
};
```

**Benefit**: Framework doesn't care about source type (UDP, NBD, file, etc.)

---

## 8. Strategy Pattern

**Category**: Behavioral Pattern
**Implementation**: Implicit via Factory + Command
**Purpose**: Select algorithm at runtime

### Problem It Solves

Different operations (READ, WRITE, DELETE) require different algorithms, selected based on runtime data.

### Solution

Use Command pattern with Factory to select appropriate strategy.

```cpp
// Different strategies
class ReadStrategy : public ICommand {
    void Run() override {
        // Read algorithm
        minion_data = storage[offset:offset+len];
        send_response(minion_data);
    }
};

class WriteStrategy : public ICommand {
    void Run() override {
        // Write algorithm
        storage[offset:offset+len] = received_data;
        send_ack();
    }
};

// Strategy selection via factory
enum class Operation { READ, WRITE };

factory->Add(Operation::READ, [](ITaskData* data) {
    return new ReadStrategy(data);
});

factory->Add(Operation::WRITE, [](ITaskData* data) {
    return new WriteStrategy(data);
});

// Runtime selection
Operation op = data->GetKey();  // Determined at runtime
auto command = factory->Create(op, data);
command->Run();  // Executes appropriate strategy
```

### Benefits

- **Flexibility**: Easy to add new strategies
- **Runtime Selection**: Algorithm chosen based on data
- **Testability**: Each strategy can be tested independently

---

## 9. Object Pool Pattern

**Category**: Creational Pattern
**File**: [thread_pool.hpp](../framework/include/thread_pool.hpp)
**Purpose**: Reuse expensive-to-create objects

### Problem It Solves

Creating threads is expensive (OS overhead). Destroying and recreating threads for each task wastes resources.

### Solution

Create a pool of worker threads that persist and reuse.

```cpp
class ThreadPool {
public:
    ThreadPool(size_t num_threads) {
        for (size_t i = 0; i < num_threads; ++i) {
            std::thread* t = new std::thread(WorkerFunc, this);
            m_threads[t->get_id()] = t;
        }
    }

    void Add(std::shared_ptr<ITask> task, Priority priority) {
        // Task goes to existing thread, no new thread created
        m_task_queue.Push({task, priority});
    }

private:
    static void WorkerFunc(ThreadPool* pool) {
        // Thread runs continuously
        while (true) {
            auto [task, priority] = pool->m_task_queue.Pop();
            task->Run();
            // Thread goes back to pool, doesn't exit
        }
    }

    std::unordered_map<std::thread::id, std::thread*> m_threads;
};
```

### Benefits

- **Performance**: No thread creation overhead per task
- **Resource Control**: Fixed number of threads (prevents oversubscription)
- **Reuse**: Threads handle multiple tasks in their lifetime

---

## 10. Priority Queue Pattern

**Category**: Behavioral Pattern
**File**: [priority_queue.hpp](../framework/include/priority_queue.hpp)
**Purpose**: Process elements by priority, not FIFO

### Problem It Solves

Some tasks are more important than others. Critical tasks should execute before less important tasks, even if they arrive later.

### Solution

Priority queue that orders elements by priority.

```cpp
template <typename T, typename Container, typename Compare>
class PriorityQueue {
    // Wrapper around std::priority_queue
    // Elements with highest priority come first
};

// Used in ThreadPool
class ThreadPool {
    enum class Priority { LOW = 1, MED = 2, HIGH = 3 };

    using TPTask_t = std::pair<std::shared_ptr<ITask>, Priority>;

    class PriorityCompare {
    public:
        bool operator()(const TPTask_t& lhs, const TPTask_t& rhs) {
            return lhs.second < rhs.second;  // Higher priority first
        }
    };

    WaitableQueue<TPTask_t, PriorityQueue<TPTask_t, std::vector<TPTask_t>, PriorityCompare>> m_task_queue;
};
```

### Usage

```cpp
// Add tasks with different priorities
thread_pool->Add(critical_task, ThreadPool::Priority::HIGH);
thread_pool->Add(normal_task, ThreadPool::Priority::MED);
thread_pool->Add(background_task, ThreadPool::Priority::LOW);

// Execution order: critical_task → normal_task → background_task
// Regardless of addition order!
```

### Benefits

- **Responsiveness**: Critical tasks get immediate attention
- **Fairness**: Can implement weighted priorities
- **Flexibility**: Priority can be dynamic based on task age

---

## Pattern Interactions

### How Patterns Work Together

```mermaid
graph TD
    A[Reactor Pattern] -->|Detects Event| B[Proxy Pattern]
    B -->|IInputProxy| C[Creates ITaskData]
    C -->|Wrapped in| D[Command Pattern]
    D -->|Created by| E[Factory Pattern]
    E -->|Singleton Instance| F[Singleton Pattern]
    D -->|Added to| G[Object Pool Pattern]
    G -->|ThreadPool uses| H[Priority Queue]
    G -->|Worker calls| I[Template Method]
    I -->|Executes| J[Strategy Pattern]
    J -->|May Notify| K[Observer Pattern]

    style A fill:#e1f5ff
    style E fill:#f3e5f5
    style G fill:#fff3e0
```

### Complete Flow Example

1. **Reactor** detects data on UDP socket
2. Reactor calls callback registered via **Proxy** (IInputProxy)
3. Proxy creates ITaskData (**Command** pattern data)
4. Framework wraps in TPTask and adds to **ThreadPool** (**Object Pool**)
5. ThreadPool uses **Priority Queue** to order tasks
6. Worker thread (from pool) executes task (**Template Method**)
7. Task uses **Factory** (**Singleton** instance) to create ICommand
8. ICommand::Run() executes (**Strategy** selected by factory)
9. Command may notify observers (**Publisher/Subscriber**)

### Synergy Benefits

The patterns complement each other:

- **Reactor + ThreadPool**: Reactor handles I/O, ThreadPool handles CPU
- **Factory + Singleton**: One factory instance, multiple creators
- **Command + Template Method**: Uniform execution framework, varied implementations
- **Proxy + Command**: Proxy creates command data, command executes logic
- **Observer + Command**: Commands can trigger notifications

---

## Summary: Pattern Usage Matrix

| Pattern | Primary Purpose | Files | Used By |
|---------|----------------|-------|---------|
| **Reactor** | Event demultiplexing | reactor.hpp | Framework |
| **Singleton** | Single instance | singelton.hpp | ThreadPool, Factory, Logger |
| **Factory** | Object creation | factory.hpp | Framework, Commands |
| **Command** | Request encapsulation | framework_interfaces.hpp | All commands |
| **Observer** | Event notification | publisher.hpp | DirMonitor, Logger |
| **Template Method** | Algorithm skeleton | thread_pool.hpp | ITask, ISchedulerTask |
| **Proxy** | Access control | minion_proxy.hpp, nbd_proxy.hpp | Minion, NBD, IInputProxy |
| **Strategy** | Runtime algorithm selection | Via Factory+Command | READ/WRITE operations |
| **Object Pool** | Resource reuse | thread_pool.hpp | ThreadPool |
| **Priority Queue** | Ordered processing | priority_queue.hpp | ThreadPool, Scheduler |

---

**These design patterns work together to create a flexible, maintainable, and high-performance event-driven framework.**
