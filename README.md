# TCP_LRU

A multi-threaded, Redis-like in-memory key-value cache server, written from
scratch in C++20: raw POSIX sockets, a custom line-based TCP protocol,
thread-per-connection concurrency, LRU eviction, and crash-safe persistence
to disk.

## What it does

You run the server, it listens on a TCP port, and any number of clients can
connect at once (via `nc`, or any TCP client) and issue simple text commands
to store, retrieve, and delete key-value pairs — with a fixed-capacity cache
that automatically evicts the least-recently-used entry once it's full.

```
$ nc localhost 7171
SET foo bar
OK
GET foo
bar
SIZE
1
DEL foo
OK
GET foo
nil
QUIT
Have a nice day
```

Press **Ctrl+C** on the server itself, and it saves every key-value pair to
disk before exiting — restart it, and everything you set is still there.

## Features

- **O(1) LRU cache** — a doubly linked list (recency order) plus a hash map
  (key → list iterator) gives O(1) `get`/`set`/`del`, with automatic
  eviction of the least-recently-used entry once the cache is at capacity.
- **Thread-safe** — every cache operation is protected by a single mutex,
  so concurrent clients can safely read and write the same cache at once.
- **Real TCP server** — raw POSIX sockets (`socket`/`bind`/`listen`/`accept`),
  no networking libraries.
- **Thread-per-connection concurrency** — each connected client is served
  on its own detached thread, so one slow/idle client never blocks others.
- **Correct byte-stream framing** — TCP delivers an undifferentiated stream
  of bytes, not discrete messages, so the server buffers incoming data and
  only processes a command once a full `\n`-terminated line has arrived,
  correctly handling partial reads and multiple commands arriving in a
  single `recv()` call.
- **Graceful shutdown + persistence** — a `SIGINT` handler (Ctrl+C) flips a
  flag checked by a dedicated watcher thread, which safely saves the entire
  cache to disk outside the restricted signal-handler context (signal
  handlers can't safely lock a mutex or do file I/O directly). The cache is
  reloaded from disk on the next startup.

## Protocol

A simple newline-delimited text protocol. Every command is one line; every
response is one line.

| Command | Behavior | Response |
|---|---|---|
| `SET <key> <value>` | Insert or update a key | `OK` |
| `GET <key>` | Retrieve a value | the value, or `nil` if not found |
| `DEL <key>` | Remove a key | `OK` if it existed, `nil` if not |
| `SIZE` | Current number of keys in the cache | the count |
| `QUIT` | Close this connection | a goodbye message, then disconnects |

## Building

Requires a C++20 compiler (developed against `clang++`; no external
dependencies).

```bash
mkdir -p build
clang++ -std=c++20 -Wall -Wextra -Iinclude -pthread \
  -o build/tcp_lru_server src/main_server.cpp src/server.cpp src/lru_cache.cpp
```

## Running

```bash
./build/tcp_lru_server [port] [capacity]
```

Both arguments are optional — defaults are port `7171`, capacity `100`.

```bash
./build/tcp_lru_server 7171 100
```

The server prints `Listening on port: <port>` once it's ready, then blocks
waiting for connections. Connect from another terminal:

```bash
nc localhost 7171
```

To test concurrency, open two or more separate `nc` sessions at once —
each is handled independently and shares the same underlying cache.

To test persistence: `SET` some keys, `Ctrl+C` the server, then restart it —
`SIZE` and `GET` should reflect everything you set before, reloaded from
`data/store.txt`.

## Project layout

```
include/
  lru_cache.hpp     — LRUCache class declaration
  server.hpp        — runServer / handleClient declarations
src/
  lru_cache.cpp      — LRU cache implementation (set/get/del/size, save/load)
  server.cpp         — TCP server: accept loop + per-client protocol handling
  main_server.cpp    — entry point: argv parsing, SIGINT handler, startup
  test_lru.cpp       — standalone unit tests for LRUCache (no networking)
data/
  store.txt          — persisted cache dump (created/overwritten on save)
build/                — compiled binaries (gitignored)
```

## Design notes

**Why a doubly linked list + hash map for the cache.** `get`/`set` both need
to be O(1) *and* need to update recency order on every access. A
`std::list<Entry>` gives O(1) move-to-front (via `splice`, no
allocation/copy) once you already have an iterator to the node, and the
`std::unordered_map<key, iterator>` index is exactly what gets you that
iterator in O(1) from a key — the two structures together are what make
both operations O(1) simultaneously; either alone wouldn't be enough.

**Why persistence saves in reverse recency order.** `set()` always inserts
new entries at the *front* of the list (most-recently-used position). If
`saveToDisk` wrote the list front-to-back and `loadFromDisk` naively
replayed those lines through `set()` in the same order, the *last* line
read would end up at the front after reload — silently reversing the
original recency order. Saving back-to-front (oldest first, newest last)
means replaying the file through `set()` on load reconstructs the original
order correctly, since the true most-recently-used entry is naturally the
last one re-inserted.

**Why the `SIGINT` handler only sets a flag.** Signal handlers can be
invoked at *any* point in program execution — including mid-way through
another thread locking the same mutex the handler would need. Calling
mutex-locking or file I/O code directly from a signal handler risks
deadlock or corruption. Instead, the handler does the one thing guaranteed
safe: flips a `volatile sig_atomic_t` flag. A separate, ordinary background
thread polls that flag and — running in a completely normal execution
context — safely locks the mutex and writes the file once it sees the flag
set.

**Known limitation.** The server only serves whatever concurrency the
underlying thread-per-connection model allows — there's no connection
limit or thread pool, so an extremely large number of simultaneous clients
would spawn an equally large number of threads. Fine for a learning project
and moderate use; a production system would likely cap concurrency or use
a thread pool instead.
