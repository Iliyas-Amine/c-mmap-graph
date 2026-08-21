# c-mmap-graph

## Introduction

`c-mmap-graph` is a lightweight, zero-dependency graph storage engine written from scratch in C for Linux. Instead of sitting on top of an external key-value store or heap-allocating graph structures with `malloc`, the entire database lives inside a single fixed-size memory-mapped file (`500 MiB` by default, partitioned into `4096`-byte pages via `mmap` with `MAP_SHARED`).

Core design choices:
- **Single-file `mmap` layout:** Page `0` stores the `4096`-byte `GraphHeader` (`CMGP` magic header, partition offsets, counters, root node table, and free-list heads), followed by contiguous page regions for nodes, overflow edge buckets, and data slots.
- **Cache-aligned structs:** Every `GraphNode` is packed to `64` bytes (`8` inline edges) and every `EdgeBucket` is packed to `32` bytes (`4` edges, chaining automatically when a node exceeds `8` outgoing edges).
- **Intrusive `O(1)` free-lists & tiered slab heap:** Node, bucket, and payload allocations pop and push directly through index chains stored inside inactive records across three fixed payload tiers (`256 B`, `512 B`, and `1024 B`).
- **Clean shared-library ABI:** Compiled with `-fvisibility=hidden` so internal page/allocator routines stay private and only the public wrapper API in `include/api/api.h` is exported.

## How to Compile

You only need `gcc` and `make` on Linux:

```bash
make
```

This compiles the sources under `src/` and links the shared library at:

```text
build/bin/libc-mmap-graph.so
```

To clean build artifacts:

```bash
make clean
```

To compile and link your own C program against `libc-mmap-graph.so`:

```bash
gcc main.c -Iinclude -Lbuild/bin -lc-mmap-graph -Wl,-rpath,build/bin -o app
```

Include the public header in your code:

```c
#include "api/api.h"
```

## Functions You Can Use

All exported functions and return types are declared in [`include/api/api.h`](include/api/api.h). Operations return either a `Result` status code (`OK = 0` on success, or specific error codes such as `EIARG`, `EMMAP`, `ENNODE`, `EBNODE`, etc.) or a small value struct pairing `Result status` with the requested output.

### File & Lifecycle Functions

- **`OpenResult openGraph(const char *filename)`**
  Opens an existing graph file or initializes and maps a new one if `filename` does not exist yet. Returns `res.status` and an opaque `void *handle` representing the mapped region.
- **`Result syncGraph(void *handle)`**
  Flushes dirty mapped pages asynchronously back to disk (`msync`).
- **`Result closeGraph(void *handle)`**
  Unmaps the graph file from memory (`munmap`).

### Node Functions

- **`NCreateResult createNode(void *handle)`**
  Allocates a node from the free-list and returns `{ status, node_id }`.
- **`Result killNode(void *handle, uint32_t node_id)`**
  Frees a node along with its attached payload slot and any chained overflow edge buckets, returning all reclaimed indices to their respective free-lists.
- **`Result setNodeData(void *handle, uint32_t node_id, char *content)`**
  Stores a null-terminated string on `node_id` (up to `1015` characters), automatically picking the smallest fitting slab tier (`SlotS`, `SlotM`, or `SlotL`) and freeing any previous slot held by the node.
- **`NGetResult getNodeData(void *handle, uint32_t node_id)`**
  Returns `{ status, content }` pointing directly to the node's string payload inside the mapped region.

### Edge Functions

- **`Result addEdge(void *handle, uint32_t from_node, uint32_t to_node, uint16_t rel_type)`**
  Creates a directed, typed edge from `from_node` to `to_node`. *(Note: `rel_type` values `0..65533` are available for application relationship types; `65534` and `65535` are reserved internally for bucket chaining and inactive slots.)*
- **`Result removeEdge(void *handle, uint32_t from_node, uint32_t to_node)`**
  Removes an edge using swap-with-last compaction so edge arrays stay dense, automatically deallocating trailing overflow buckets when emptied.
- **`ECheckResult checkEdge(void *handle, uint32_t from_node, uint32_t to_node)`**
  Checks whether a directed edge from `from_node` to `to_node` exists and returns `{ status, exists }`.

### Neighbor Functions

- **`NeighborCountResult countNeighbors(void *handle, uint32_t node_id)`**
  Counts all active outgoing edges across both the node's inline array and any chained overflow buckets, returning `{ status, count }`.
- **`Result getNeighbors(void *handle, uint32_t node_id, uint32_t *neighbors)`**
  Writes the target node IDs of all outgoing edges from `node_id` into a caller-allocated `neighbors` array (allocate at least `countNeighbors` elements).

## More Info on My Blog

For a deeper walkthrough of the binary page layout, partition math, intrusive free-lists, and edge overflow chaining—along with notes on tradeoffs and what I would change in a v2—check out the write-ups on my blog:

**[https://iliyasdev.xyz](https://iliyasdev.xyz)**
