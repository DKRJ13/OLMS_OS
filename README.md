# Online Library Management System (OLMS)

An Online Library Management System built in **C** for the Operating Systems course (EG 301), demonstrating POSIX socket programming, multithreaded server concurrency, and reader–writer file locking.

## Key Features & OS Concepts

- **Concurrent Client–Server Architecture (`sys/socket.h`, `pthread.h`):**
  - TCP server listening on port `8595` with a thread-per-client model (`pthread_create`, `pthread_detach`) capable of serving multiple simultaneous member and admin sessions.
- **Reader–Writer Concurrency Control & File Locking (`fcntl.h`, `pthread_rwlock_t`):**
  - Uses shared read locks (`F_RDLCK`) for concurrent read operations (searching and viewing books, members, and transactions) and exclusive write locks (`F_WRLCK`) for mutating operations (borrowing, returning, adding/updating/deleting records).
  - Combines process-level POSIX `fcntl()` record locks with thread-level `pthread_rwlock_t` synchronization in `utils.c` so both threads and processes maintain strict data consistency.
- **Role-Based Workflows:**
  - **Member Portal:** Register, login, search books, view available inventory, borrow books, return books, and reset password.
  - **Admin Portal:** Password-protected librarian access to add/search/delete books, update book stock, add/update/delete members, and audit active borrow transactions.

## Project Structure

| File | Description |
|---|---|
| `server.c` / `server.h` | Multithreaded TCP server and command dispatcher |
| `client.c` | Interactive CLI client for Members and Administrators |
| `book.c` / `book.h` | Book inventory CRUD operations (`books.txt`) |
| `user.c` / `user.h` | Member authentication, registration, and admin member management (`users.txt`, `members.txt`) |
| `transaction.c` / `transaction.h` | Borrow/return workflows and transaction logging (`trans.txt`) |
| `utils.c` / `utils.h` | File locking (`F_RDLCK` / `F_WRLCK`, `pthread_rwlock`), atomic in-place temp file updates, and safe socket I/O helpers |
| `common.h` | Shared headers and constants |

## Build & Run

### 1. Compile
```bash
make
```

### 2. Start the Server
```bash
./server
```

### 3. Run Client(s) (in separate terminals)
```bash
./client
```
*(Default Admin password: `admin`)*
