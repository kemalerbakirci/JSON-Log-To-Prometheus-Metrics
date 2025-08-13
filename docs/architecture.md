# Architecture Documentation

Technical architecture and design decisions for the JSON-Log-To-Prometheus-Metrics project.

## System Overview

```
┌─────────────┐    ┌──────────┐    ┌──────────────┐    ┌─────────────┐
│  JSON Logs  │───▶│  Parser  │───▶│ Metric Store │───▶│  Exporter   │
└─────────────┘    └──────────┘    └──────────────┘    └─────────────┘
                                           │
                                           ▼
┌─────────────┐    ┌──────────────────────────────────────────────────┐
│ Prometheus  │◀───│            HTTP Server                          │
│  Scraper    │    │         GET /metrics                           │
└─────────────┘    └──────────────────────────────────────────────────┘
```

## Module Breakdown

### 1. Parser Module (`parser.hpp/cpp`)

**Purpose**: Extract numeric metrics from JSON logs

**Key Features**:
- Recursive JSON traversal
- Type-safe numeric extraction
- Prometheus-compliant name sanitization
- Exception-safe parsing

**Implementation Details**:
```cpp
// Core parsing flow
JSON String → nlohmann::json → Recursive Extraction → std::map<string, double>
```

**Design Decisions**:
- Uses nlohmann/json for robust JSON parsing
- Recursive algorithm handles arbitrary nesting depth
- Field path construction preserves JSON hierarchy
- Sanitization ensures Prometheus compatibility

**Performance Characteristics**:
- O(n) complexity where n = number of JSON fields
- Memory usage proportional to extracted metrics count
- No unnecessary string copies during traversal

### 2. Metric Store Module (`metric_store.hpp/cpp`)

**Purpose**: Thread-safe in-memory metric storage

**Key Features**:
- Concurrent read/write operations
- Metric update and increment operations
- Atomic snapshot retrieval
- Memory-efficient storage

**Implementation Details**:
```cpp
class MetricStore {
private:
    std::unordered_map<std::string, double> metrics_;
    mutable std::mutex mutex_;
};
```

**Thread Safety Strategy**:
- Mutex-based locking for all operations
- Read operations return copies for isolation
- Write operations are atomic per metric
- No deadlock potential (single mutex design)

**Memory Management**:
- Metrics stored as `std::unordered_map<string, double>`
- O(1) average access time
- Memory grows with unique metric count
- No automatic cleanup (by design - metrics persist)

### 3. Exporter Module (`exporter.hpp/cpp`)

**Purpose**: Format metrics into Prometheus exposition format

**Key Features**:
- Prometheus text format compliance
- Configurable floating-point precision
- Deterministic output ordering
- Special character escaping

**Implementation Details**:
```cpp
// Output format
metric_name value\n
metric_name value\n
...
```

**Design Decisions**:
- Alphabetical sorting for consistent output
- Configurable precision (default: 3 decimal places)
- Static methods for stateless operation
- Prometheus naming rules enforcement

### 4. Server Module (`server.hpp/cpp`)

**Purpose**: HTTP server exposing /metrics endpoint

**Key Features**:
- Lightweight HTTP server
- Asynchronous operation support
- Graceful shutdown
- Health monitoring

**Implementation Strategy**:
- Uses cpp-httplib for HTTP handling
- Pimpl pattern hides implementation details
- Single endpoint design (/metrics only)
- Content-Type: text/plain response

**Network Architecture**:
```
Client Request → HTTP Server → MetricStore → Exporter → HTTP Response
```

### 5. Log Ingestor Module (`log_ingestor.hpp/cpp`)

**Purpose**: Orchestrate log processing pipeline

**Key Features**:
- Batch and single log processing
- Error handling and reporting
- Performance statistics
- Flexible callback system

**Processing Pipeline**:
```
JSON Line → Validation → Parser → Metric Extraction → Store Update
```

**Error Handling Strategy**:
- Graceful degradation on malformed JSON
- Configurable strict/lenient modes
- Detailed error reporting via callbacks
- Statistics tracking for monitoring

## Data Flow

### 1. Log Ingestion Flow

```
1. JSON log received by LogIngestor
2. JSON validation and parsing via Parser
3. Numeric metrics extracted with sanitized names
4. Metrics updated in MetricStore (thread-safe)
5. Success/error callbacks triggered
6. Statistics updated
```

### 2. Metrics Retrieval Flow

```
1. HTTP GET /metrics request received
2. Server calls MetricStore.getAllMetrics()
3. Exporter formats metrics into Prometheus format
4. HTTP response sent with text/plain content
```

## Threading and Concurrency

### Thread Safety Design

**MetricStore**:
- All operations protected by std::mutex
- Read operations return copies (no shared state)
- Write operations are atomic per metric

**Server**:
- HTTP server runs in separate thread
- Metric retrieval operations are thread-safe
- No shared mutable state in server logic

**LogIngestor**:
- Designed for single-threaded use per instance
- Multiple instances can safely share MetricStore
- Callback execution is synchronous

### Concurrency Patterns

```cpp
// Safe concurrent access pattern
std::shared_ptr<MetricStore> store = std::make_shared<MetricStore>();

// Multiple ingestion threads
std::vector<std::thread> ingestors;
for (int i = 0; i < num_threads; ++i) {
    ingestors.emplace_back([store, logs_for_thread_i]() {
        LogIngestor ingestor(store);
        for (const auto& log : logs_for_thread_i) {
            ingestor.ingestLog(log);
        }
    });
}

// HTTP server thread
Server server(store, 8080);
server.startAsync();
```

## Performance Considerations

### Memory Usage

**Metric Storage**:
- Each metric: ~64 bytes (string + double + hash table overhead)
- 1M metrics ≈ 64MB memory usage
- No automatic expiration (manual cleanup required)

**JSON Parsing**:
- Temporary nlohmann::json object per log
- Memory proportional to JSON size
- Objects freed after parsing

### CPU Performance

**Bottlenecks**:
1. JSON parsing (CPU-bound)
2. String operations during sanitization
3. Mutex contention under high concurrency

**Optimizations**:
- Move semantics for string operations
- Minimal memory allocations in hot paths
- Efficient regex compilation (static patterns)

### Scalability Limits

**Current Design**:
- Single-node operation only
- Memory-bounded by metric count
- HTTP server handles ~1000 req/sec typical

**Future Enhancements**:
- Metric expiration policies
- Persistent storage backends
- Horizontal scaling support

## Extension Points

### Adding New Metric Types

Currently supports only gauge metrics (latest value). To add counters/histograms:

```cpp
// Extend MetricStore
enum class MetricType { GAUGE, COUNTER, HISTOGRAM };

class MetricStore {
    struct Metric {
        MetricType type;
        double value;
        // Additional fields for histogram buckets
    };
    std::unordered_map<std::string, Metric> metrics_;
};
```

### Custom Naming Strategies

```cpp
// Extend Parser with pluggable naming
class Parser {
    using NamingStrategy = std::function<std::string(const std::string&)>;
    static void setNamingStrategy(NamingStrategy strategy);
};
```

### Alternative Storage Backends

```cpp
// Abstract storage interface
class MetricStorage {
public:
    virtual void updateMetric(const std::string& name, double value) = 0;
    virtual std::unordered_map<std::string, double> getAllMetrics() const = 0;
};

// Implementations: Redis, InfluxDB, etc.
```

## Dependencies

### Core Dependencies

- **nlohmann/json**: JSON parsing and manipulation
- **cpp-httplib**: HTTP server implementation
- **Standard Library**: Threading, containers, networking

### Test Dependencies

- **Catch2**: Unit testing framework
- **CMake**: Build system and test runner

### Optional Dependencies

- **Prometheus C++ Client**: For advanced metric types
- **spdlog**: Structured logging
- **Boost.Beast**: Alternative HTTP server

## Build System

### CMake Structure

```cmake
# Minimum CMake version and C++ standard
cmake_minimum_required(VERSION 3.12)
set(CMAKE_CXX_STANDARD 17)

# External dependencies
find_package(nlohmann_json REQUIRED)
find_package(Catch2 REQUIRED)

# Library targets
add_library(jsonmetrics STATIC ${SOURCES})
target_link_libraries(jsonmetrics nlohmann_json::nlohmann_json)

# Test targets
add_executable(tests ${TEST_SOURCES})
target_link_libraries(tests jsonmetrics Catch2::Catch2WithMain)
```

### Compiler Requirements

- **C++17**: Required for std::string_view, structured bindings
- **Thread Support**: Required for std::mutex, std::thread
- **Regex Support**: Required for metric name sanitization

## Security Considerations

### Input Validation

- JSON size limits to prevent DoS
- Metric name length restrictions
- Numeric value range validation

### Network Security

- HTTP server binds to localhost by default
- No authentication (intended for internal use)
- Rate limiting recommendations for production

### Memory Safety

- RAII patterns throughout
- Smart pointers for resource management
- Exception safety guarantees