# 🚀 Concurrent Servers Mastery Guide

## Overview: The 3 Approaches

```
┌─────────────────────────────────────────────────────────────────┐
│                     CLIENT CONNECTS                              │
└─────────────────────────────────────────────────────────────────┘
                              │
        ┌─────────────────────┼─────────────────────┐
        ▼                     ▼                     ▼
   ┌─────────┐          ┌─────────┐          ┌─────────┐
   │  FORK   │          │ THREAD  │          │ SELECT  │
   │ Process │          │  Pool   │          │  Loop   │
   └─────────┘          └─────────┘          └─────────┘
```

---

## 1️⃣ FORK-BASED SERVER

### How It Works
```c
pid = fork();
if (pid == 0) {
    // Child handles client
    handle_client(client_fd);
    _exit(0);
} else {
    // Parent continues accepting
    close(client_fd);
}
```

### Key Concepts to Master
| Concept | What to Know |
|---------|--------------|
| `fork()` | Creates exact copy of process |
| `_exit()` vs `exit()` | Use `_exit()` in child (no buffer flush) |
| Zombie processes | Dead child waiting for parent to `wait()` |
| `SIGCHLD` handler | Reap zombies with `waitpid(-1, NULL, WNOHANG)` |
| Socket inheritance | Child inherits ALL open file descriptors |
| Close unused FDs | Parent closes client_fd, child closes server_fd |

### Memory Model
```
BEFORE FORK:                 AFTER FORK:
┌──────────────┐            ┌──────────────┐  ┌──────────────┐
│   Process    │            │    Parent    │  │    Child     │
│  server_fd   │   fork()   │  server_fd   │  │  server_fd   │
│  client_fd   │  ───────►  │  client_fd   │  │  client_fd   │
└──────────────┘            └──────────────┘  └──────────────┘
                                   │                  │
                              close(client)      close(server)
```

### When to Use
- ✅ CPU-intensive tasks (each process gets full CPU)
- ✅ Need strong isolation between clients
- ✅ Simple to understand and debug
- ❌ High memory usage (MB per client)
- ❌ Slow to create new processes

### Real-World Examples
- Apache HTTP Server (prefork mode)
- PostgreSQL (one process per connection)

---

## 2️⃣ THREAD-BASED SERVER

### How It Works
```c
ClientInfo *info = malloc(sizeof(ClientInfo));
info->client_fd = client_fd;

pthread_create(&thread, &attr, handle_client, info);
```

### Key Concepts to Master
| Concept | What to Know |
|---------|--------------|
| `pthread_create()` | Creates new thread in same process |
| Detached threads | Set `PTHREAD_CREATE_DETACHED` - auto cleanup |
| Shared memory | All threads share same address space! |
| Race conditions | Two threads modifying same data = BUGS |
| Mutex | Lock to protect shared data |
| Thread-local storage | `__thread` keyword for per-thread data |
| Must malloc args | Stack variables disappear - heap persists |

### Memory Model
```
┌────────────────────────────────────────────┐
│              SINGLE PROCESS                 │
│  ┌─────────────────────────────────────┐   │
│  │         SHARED MEMORY               │   │
│  │   (globals, heap, open files)       │   │
│  └─────────────────────────────────────┘   │
│                                             │
│  ┌─────────┐ ┌─────────┐ ┌─────────┐       │
│  │ Thread1 │ │ Thread2 │ │ Thread3 │       │
│  │ (stack) │ │ (stack) │ │ (stack) │       │
│  └─────────┘ └─────────┘ └─────────┘       │
└────────────────────────────────────────────┘
```

### Compile Command
```bash
gcc -pthread -o server_thread concurrent_server_thread.c
```

### When to Use
- ✅ I/O-bound tasks (waiting on network)
- ✅ Need to share data between handlers
- ✅ Lower memory than fork
- ❌ One bad thread can crash entire server
- ❌ Race conditions are hard to debug

### Real-World Examples
- Apache HTTP Server (worker mode)
- Most Java/Go servers

---

## 3️⃣ SELECT-BASED SERVER (I/O Multiplexing)

### How It Works
```c
fd_set read_fds;
FD_ZERO(&read_fds);
FD_SET(server_fd, &read_fds);
for each client: FD_SET(client_fd, &read_fds);

select(max_fd + 1, &read_fds, NULL, NULL, NULL);

if (FD_ISSET(server_fd, &read_fds)) {
    // New connection!
}
for each client {
    if (FD_ISSET(client_fd, &read_fds)) {
        // Data ready to read!
    }
}
```

### Key Concepts to Master
| Concept | What to Know |
|---------|--------------|
| `fd_set` | Bitmap of file descriptors to watch |
| `FD_ZERO()` | Clear the set |
| `FD_SET()` | Add fd to set |
| `FD_ISSET()` | Check if fd is ready |
| `select()` | Block until ANY fd is ready |
| Non-blocking I/O | Must handle partial reads/writes |
| Event loop | Single loop handles all clients |
| `max_fd + 1` | First arg to select = highest fd + 1 |

### Memory Model
```
┌──────────────────────────────────────────┐
│           SINGLE PROCESS                  │
│           SINGLE THREAD                   │
│                                           │
│   ┌─────────────────────────────────┐    │
│   │         select() loop           │    │
│   │                                 │    │
│   │   monitors: server_fd           │    │
│   │            client_fd[0]         │    │
│   │            client_fd[1]         │    │
│   │            ...                  │    │
│   └─────────────────────────────────┘    │
└──────────────────────────────────────────┘
```

### When to Use
- ✅ Thousands of mostly-idle connections
- ✅ Minimal memory usage
- ✅ No context switching overhead
- ❌ Can't use multiple CPU cores
- ❌ One slow client blocks all
- ❌ Complex code

### Real-World Examples
- Redis (single-threaded)
- Node.js event loop
- nginx (uses epoll, modern select)

---

## 📊 Comparison Table

| Feature | Fork | Thread | Select |
|---------|------|--------|--------|
| **Memory per client** | ~MB | ~KB | ~0 |
| **Creation speed** | Slow | Medium | N/A |
| **Isolation** | Full | None | N/A |
| **Shared state** | No | Yes | Yes |
| **Multi-core** | Yes | Yes | No* |
| **Max clients** | ~1000 | ~10,000 | ~100,000 |
| **Complexity** | Low | Medium | High |
| **Debug difficulty** | Easy | Hard | Medium |

*Select can be combined with fork/thread for multi-core

---

## 🎯 What to Practice

### Level 1: Basic Understanding
- [ ] Run all 3 servers and connect multiple clients
- [ ] Use `ps aux | grep server` to see processes/threads
- [ ] Use `lsof -i :8080` to see open sockets

### Level 2: Modifications
- [ ] Add a "broadcast" command that sends to ALL clients
- [ ] Add client timeout (disconnect after 60s idle)
- [ ] Add max clients limit with proper error message

### Level 3: Advanced
- [ ] Thread pool (pre-create N threads, reuse them)
- [ ] Replace select with `epoll` (Linux-specific, more efficient)
- [ ] Combine: select for accept, threads for handling

---

## 🔧 Quick Reference

### Compile Commands
```bash
# Fork version
gcc -o server_fork concurrent_server_fork.c

# Thread version (note -pthread flag!)
gcc -pthread -o server_thread concurrent_server_thread.c

# Select version
gcc -o server_select concurrent_server_select.c
```

### Test Commands
```bash
# Connect as client
nc localhost 8080

# Multiple clients (run in different terminals)
nc localhost 8080

# Check what's listening
ss -tlnp | grep 8080

# See processes
ps aux | grep server

# See threads
ps -T -p $(pgrep server_thread)
```

---

## 🧠 Interview Questions

1. **Why close client_fd in parent after fork?**
   - Each fd has a reference count. Both parent and child have client_fd.
   - If parent doesn't close, connection stays open even after child exits.

2. **Why use _exit() instead of exit() in child?**
   - `exit()` flushes stdio buffers - might duplicate parent's buffered output.
   - `_exit()` terminates immediately, no cleanup.

3. **What's a zombie process?**
   - Child that finished but parent hasn't called `wait()`.
   - Takes up process table entry. Fix with SIGCHLD handler.

4. **Why malloc client info for threads?**
   - Stack variables are per-thread. When main thread continues, stack changes.
   - Heap memory persists until explicitly freed.

5. **Why is select limited to ~1024 fds?**
   - `FD_SETSIZE` is typically 1024. fd_set is a fixed-size bitmap.
   - Use `poll()` or `epoll()` for more connections.

---

## 📚 Next Steps

After mastering these, learn:
1. **epoll** - Linux's high-performance select replacement
2. **Thread pools** - Pre-create threads, assign work via queue
3. **libevent/libuv** - Libraries that abstract all this
4. **async/await** - Higher-level concurrency (Rust, Python, JS)

Happy coding! 🚀
