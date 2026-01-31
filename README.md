# System Programming - Exercise 4: Multi-threaded Echo Server

## 1. Introduction & Goal
The goal of this project is to implement a **Multi-threaded TCP Echo Server** and a **Client simulation** in C, focusing on:
- **Socket Programming:** Using Linux System Calls for network communication.
- **Concurrency:** Managing multiple clients simultaneously using threads (`pthread`).
- **Synchronization:** Protecting shared resources (client counter) using POSIX Mutex.

The server listens on `localhost:8080`, accepts connections, converts received lowercase strings to uppercase, and sends them back. The client creates multiple threads to simulate concurrent load.

## 2. Compilation & Usage

### Prerequisites
- Linux environment (or WSL on Windows).
- GCC compiler.
- Make.

### Compilation
Run the following command to compile both server and client:
```bash
make
```

### Running the Server
```bash
./server
```

### Running the Client
Open a new terminal window and run:
```bash
./client
```

## 3. Design Document

### 3.1 System Calls Analysis
The following system calls were used:
- **`socket()`**: Creates an endpoint for communication. Used by both server (to listen) and client (to connect).
- **`bind()`**: Assigns the address (127.0.0.1) and port (8080) to the server socket.
- **`listen()`**: Marks the socket as passive, ready to accept incoming connection requests.
- **`accept()`**: Extracts the first connection request from the queue, creates a new connected socket, and returns a new file descriptor.
- **`connect()`**: Initiates a connection on a socket to the server.
- **`recv()` / `read()`**: Receives data from a socket.
- **`send()`**: Sends data to a socket.
- **`close()`**: Closes the file descriptor, releasing the resource.
- **`pthread_create()`**: Starts a new thread in the calling process.
- **`pthread_mutex_lock()` / `unlock()`**: Locks/unlocks the mutex object to protect the critical section.

### 3.2 Flow Logic

**Server Flow:**
1.  Initialize Mutex.
2.  Create Socket -> Bind -> Listen.
3.  Main Loop:
    *   `accept()` a new connection.
    *   Allocate memory for the new socket descriptor.
    *   `pthread_create()` a new worker thread, passing the socket descriptor.
    *   `pthread_detach()` the thread to allow automatic cleanup.
4.  Worker Thread (`handle_client`):
    *   **Critical Section:** Lock mutex -> Increment `active_clients` -> Unlock mutex.
    *   Loop: `recv()` data into buffer.
    *   Process: Iterate buffer, convert `a-z` to `A-Z`.
    *   Loop: `send()` data back (handling partial writes).
    *   On disconnect/error: **Critical Section:** Lock -> Decrement `active_clients` -> Unlock.
    *   `close()` socket.

**Client Flow:**
1.  Main thread creates 5 worker threads (`pthread_create`).
2.  Each worker thread:
    *   Creates a socket.
    *   Connects to server.
    *   Sends a formatted string ("hello world...").
    *   Reads the response.
    *   Prints the response.
    *   Closes the socket.
3.  Main thread waits for all threads to finish (`pthread_join`).

### 3.3 Buffer Management & Efficiency
- **Buffer Size:** A buffer size of **4096 bytes** (4KB) was chosen. This aligns with the typical page size of memory in many systems, optimizing memory access and network packet handling (typical MTU is 1500, so 4096 covers multiple packets without being excessively large).
- **Partial Operations:** Network calls like `send` and `recv` are not guaranteed to handle the full requested amount of bytes in one go.
    - The server implements a `while` loop around `send` to ensure that if `recv` got 100 bytes, but `send` only sent 50, the remaining 50 are sent in subsequent calls.
    - This ensures data integrity and robustness.

### 3.4 Error Handling
- Every system call (`socket`, `bind`, `listen`, `accept`, `connect`, `thread_create`) is checked for a return value indicating failure (usually -1 or non-zero).
- `perror()` is used to print a descriptive error message to `stderr`.
- Resources (sockets, memory) are cleaned up even in error paths (e.g., `free`ing memory before thread exit).

