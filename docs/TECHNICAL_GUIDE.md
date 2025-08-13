# 🔧 Technical Implementation Guide

![Implementation](https://img.shields.io/badge/Implementation-Guide-2ecc71?style=for-the-badge&logo=technical&logoColor=white)
![Best Practices](https://img.shields.io/badge/Best-Practices-e74c3c?style=for-the-badge&logo=practices&logoColor=white)
![Code Quality](https://img.shields.io/badge/Code-Quality-f39c12?style=for-the-badge&logo=quality&logoColor=white)

This document provides detailed technical implementation guidance, best practices, and advanced patterns used in the JSON-Log-To-Prometheus-Metrics project.

## 📋 Implementation Deep Dive

### 🔍 **Component Analysis**

#### **1. Parser Component (`parser.hpp/cpp`)**

**Purpose**: Extract numeric metrics from JSON with recursive traversal

**Key Implementation Details:**

```cpp
class Parser {
private:
    // Recursive extraction with path building
    void extractMetricsRecursive(const nlohmann::json& obj, 
                                const std::string& prefix,
                                std::unordered_map<std::string, double>& metrics) const;
    
    // Array processing with index-based naming
    void extractArrayMetrics(const nlohmann::json& arr, 
                           const std::string& prefix,
                           std::unordered_map<std::string, double>& metrics) const;
    
    // Prometheus-compliant name sanitization
    std::string sanitizeMetricName(const std::string& name) const;

public:
    // Main entry point with exception handling
    std::unordered_map<std::string, double> parseJsonString(const std::string& jsonString) const;
    std::unordered_map<std::string, double> extractMetrics(const nlohmann::json& json) const;
};
```

**Advanced Patterns Used:**
- **Recursive Tree Traversal**: DFS algorithm for nested JSON objects
- **Dynamic Key Generation**: Path-based metric naming with prefix concatenation
- **Type Introspection**: Runtime type checking with `nlohmann::json::is_*()` methods
- **Exception Safety**: RAII and strong exception guarantee

**Performance Considerations:**
```cpp
// Optimized string operations
std::string sanitizeMetricName(const std::string& name) const {
    std::string sanitized;
    sanitized.reserve(name.length() + 10); // Pre-allocate memory
    
    sanitized += "jsonlog_";
    for (char c : name) {
        sanitized += (std::isalnum(c) || c == '_') ? c : '_';
    }
    
    return sanitized;
}
```

#### **2. MetricStore Component (`metric_store.hpp/cpp`)**

**Purpose**: Thread-safe storage and retrieval of metrics

**Key Implementation Details:**

```cpp
class MetricStore {
private:
    mutable std::mutex mutex_;                              // Thread synchronization
    std::unordered_map<std::string, double> metrics_;      // O(1) average lookup
    
public:
    // Thread-safe metric operations
    void updateMetric(const std::string& name, double value);
    void incrementMetric(const std::string& name, double increment = 1.0);
    double getMetric(const std::string& name) const;
    std::unordered_map<std::string, double> getAllMetrics() const;
    void clear();
    size_t size() const;
};
```

**Threading Model:**
```cpp
void MetricStore::updateMetric(const std::string& name, double value) {
    std::lock_guard<std::mutex> lock(mutex_);  // RAII-based locking
    metrics_[name] = value;                    // Atomic update
}

// Read operations also need locking for consistency
double MetricStore::getMetric(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);  // Mutable mutex in const method
    auto it = metrics_.find(name);
    return it != metrics_.end() ? it->second : 0.0;
}
```

**Advanced Patterns Used:**
- **Reader-Writer Synchronization**: Mutex-based protection for concurrent access
- **RAII Lock Management**: `std::lock_guard` for exception-safe locking
- **Const-Correctness**: Mutable mutex allows const methods to provide thread safety
- **Copy-on-Read**: `getAllMetrics()` returns a copy to avoid external mutation

#### **3. Exporter Component (`exporter.hpp/cpp`)**

**Purpose**: Format metrics in Prometheus exposition format

**Key Implementation Details:**

```cpp
class Exporter {
private:
    int precision_;  // Floating-point precision control
    
    // Individual metric line formatting
    std::string formatMetricLine(const std::string& name, double value) const;
    
    // Metric name validation and sanitization
    std::string sanitizeMetricName(const std::string& name) const;
    
public:
    explicit Exporter(int precision = 3);
    
    // Main formatting function with sorted output
    std::string formatMetrics(const std::unordered_map<std::string, double>& metrics) const;
    
    // Configuration
    void setPrecision(int precision);
    int getPrecision() const;
};
```

**Output Format Compliance:**
```cpp
std::string Exporter::formatMetrics(const std::unordered_map<std::string, double>& metrics) const {
    if (metrics.empty()) {
        return "";
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision_);
    
    // Sort metrics for consistent output
    std::map<std::string, double> sortedMetrics(metrics.begin(), metrics.end());
    
    for (const auto& [name, value] : sortedMetrics) {
        oss << sanitizeMetricName(name) << " " << value << "\n";
    }
    
    return oss.str();
}
```

**Advanced Patterns Used:**
- **Template Streaming**: `std::ostringstream` for efficient string building
- **Consistent Ordering**: Map-based sorting for deterministic output
- **Precision Control**: Configurable floating-point formatting
- **Immutable Design**: Const methods preserve object state

#### **4. LogIngestor Component (`log_ingestor.hpp/cpp`)**

**Purpose**: High-level orchestration of the processing pipeline

**Key Implementation Details:**

```cpp
class LogIngestor {
private:
    std::shared_ptr<MetricStore> metricStore_;
    Parser parser_;
    bool strictMode_;
    
    // Statistics tracking
    std::atomic<size_t> successCount_{0};
    std::atomic<size_t> errorCount_{0};
    
    // Event callbacks for monitoring
    std::function<void(size_t)> successCallback_;
    std::function<void(const std::string&, const std::string&)> errorCallback_;
    
public:
    explicit LogIngestor(std::shared_ptr<MetricStore> metricStore);
    
    // Single log processing
    bool ingestLog(const std::string& jsonLog);
    
    // Batch processing for performance
    size_t ingestLogBatch(const std::vector<std::string>& jsonLogs);
    
    // Configuration and monitoring
    void setStrictMode(bool strict);
    void setSuccessCallback(std::function<void(size_t)> callback);
    void setErrorCallback(std::function<void(const std::string&, const std::string&)> callback);
    std::pair<size_t, size_t> getStats() const;
};
```

**Error Handling Strategy:**
```cpp
bool LogIngestor::ingestLog(const std::string& jsonLog) {
    try {
        auto metrics = parser_.parseJsonString(jsonLog);
        
        if (metrics.empty()) {
            throw std::runtime_error("No metrics extracted from JSON");
        }
        
        // Batch update for atomicity
        for (const auto& [name, value] : metrics) {
            metricStore_->updateMetric(name, value);
        }
        
        successCount_.fetch_add(1, std::memory_order_relaxed);
        
        if (successCallback_) {
            successCallback_(metrics.size());
        }
        
        return true;
        
    } catch (const std::exception& e) {
        errorCount_.fetch_add(1, std::memory_order_relaxed);
        
        if (errorCallback_) {
            errorCallback_(e.what(), jsonLog);
        }
        
        if (strictMode_) {
            throw;  // Re-throw in strict mode
        }
        
        return false;  // Continue processing in non-strict mode
    }
}
```

**Advanced Patterns Used:**
- **Dependency Injection**: `shared_ptr<MetricStore>` for loose coupling
- **Observer Pattern**: Callback functions for event notification
- **Atomic Operations**: Thread-safe statistics without heavy synchronization
- **Strategy Pattern**: Strict vs. non-strict error handling modes
- **Batch Processing**: Vector-based bulk operations for performance

#### **5. Server Component (`server.hpp/cpp`)**

**Purpose**: HTTP server for metrics exposition

**Key Implementation Details:**

```cpp
class Server {
private:
    struct Impl;  // Pimpl idiom for implementation hiding
    std::unique_ptr<Impl> pImpl_;
    
    std::shared_ptr<MetricStore> metricStore_;
    int port_;
    std::string host_;
    std::atomic<bool> running_{false};
    
public:
    Server(std::shared_ptr<MetricStore> metricStore, int port, const std::string& host);
    ~Server();
    
    // Asynchronous server lifecycle
    bool startAsync();
    void stop();
    bool isRunning() const;
    std::string getMetricsUrl() const;
    
    // Request handling (private implementation)
private:
    void handleMetricsRequest(/* HTTP request parameters */);
    void handleHealthCheck(/* HTTP request parameters */);
};
```

**Asynchronous Design:**
```cpp
bool Server::startAsync() {
    if (running_.load()) {
        return false;  // Already running
    }
    
    try {
        // Start HTTP server in background thread
        std::thread serverThread([this]() {
            runServerLoop();
        });
        
        serverThread.detach();  // Detach for background operation
        running_.store(true);
        
        return true;
        
    } catch (const std::exception& e) {
        return false;
    }
}
```

**Advanced Patterns Used:**
- **Pimpl Idiom**: Hide implementation details and reduce compile dependencies
- **Atomic Flags**: Lock-free state management for server status
- **Thread Detachment**: Background server operation without blocking
- **RAII Resource Management**: Automatic cleanup in destructor

---

## ⚡ Performance Optimization Techniques

### **1. Memory Management**

#### **String Optimization**
```cpp
// Avoid unnecessary string copies
class OptimizedParser {
private:
    // Use string_view for read-only operations
    std::string sanitizeMetricName(std::string_view name) const {
        std::string result;
        result.reserve(name.size() + 10);  // Pre-allocate
        
        result += "jsonlog_";
        for (char c : name) {
            result += (std::isalnum(c) || c == '_') ? c : '_';
        }
        
        return result;
    }
    
    // Move semantics for expensive operations
    std::unordered_map<std::string, double> extractMetrics(nlohmann::json&& json) const {
        // Process moved JSON object
        return processJson(std::move(json));
    }
};
```

#### **Container Optimization**
```cpp
class OptimizedMetricStore {
private:
    // Reserve capacity to avoid rehashing
    std::unordered_map<std::string, double> metrics_;
    
public:
    OptimizedMetricStore() {
        metrics_.reserve(1000);  // Expected metric count
    }
    
    // Bulk operations for efficiency
    void updateMetrics(const std::unordered_map<std::string, double>& newMetrics) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        // Batch update to minimize lock time
        for (const auto& [name, value] : newMetrics) {
            metrics_[name] = value;
        }
    }
};
```

### **2. Concurrency Optimization**

#### **Lock-Free Programming**
```cpp
class LockFreeMetricStore {
private:
    // Atomic pointers for lock-free reads
    std::atomic<std::unordered_map<std::string, double>*> metrics_{nullptr};
    std::mutex writeMutex_;  // Only for writers
    
public:
    void updateMetric(const std::string& name, double value) {
        std::lock_guard<std::mutex> lock(writeMutex_);
        
        // Copy-on-write for thread safety
        auto newMetrics = std::make_unique<std::unordered_map<std::string, double>>();
        
        auto* oldMetrics = metrics_.load();
        if (oldMetrics) {
            *newMetrics = *oldMetrics;  // Copy existing metrics
        }
        
        (*newMetrics)[name] = value;  // Update new copy
        
        auto* oldPtr = metrics_.exchange(newMetrics.release());
        delete oldPtr;  // Clean up old version
    }
    
    double getMetric(const std::string& name) const {
        auto* currentMetrics = metrics_.load();
        if (!currentMetrics) return 0.0;
        
        auto it = currentMetrics->find(name);
        return it != currentMetrics->end() ? it->second : 0.0;
    }
};
```

#### **Thread Pool Pattern**
```cpp
class ThreadPoolIngestor {
private:
    std::vector<std::thread> workers_;
    std::queue<std::string> taskQueue_;
    std::mutex queueMutex_;
    std::condition_variable condition_;
    std::atomic<bool> stop_{false};
    
public:
    ThreadPoolIngestor(size_t numThreads, std::shared_ptr<MetricStore> store) 
        : metricStore_(store) {
        
        for (size_t i = 0; i < numThreads; ++i) {
            workers_.emplace_back([this] {
                workerLoop();
            });
        }
    }
    
    void submitLog(const std::string& jsonLog) {
        {
            std::lock_guard<std::mutex> lock(queueMutex_);
            taskQueue_.push(jsonLog);
        }
        condition_.notify_one();
    }
    
private:
    void workerLoop() {
        while (!stop_) {
            std::unique_lock<std::mutex> lock(queueMutex_);
            condition_.wait(lock, [this] { return !taskQueue_.empty() || stop_; });
            
            if (stop_) break;
            
            std::string task = taskQueue_.front();
            taskQueue_.pop();
            lock.unlock();
            
            // Process task without holding lock
            processLog(task);
        }
    }
};
```

### **3. I/O Optimization**

#### **Buffered Reading**
```cpp
class BufferedLogReader {
private:
    std::ifstream file_;
    std::vector<char> buffer_;
    static constexpr size_t BUFFER_SIZE = 64 * 1024;  // 64KB buffer
    
public:
    BufferedLogReader(const std::string& filename) 
        : file_(filename), buffer_(BUFFER_SIZE) {
        
        // Configure for optimal I/O
        file_.rdbuf()->pubsetbuf(buffer_.data(), BUFFER_SIZE);
    }
    
    std::vector<std::string> readBatch(size_t batchSize) {
        std::vector<std::string> batch;
        batch.reserve(batchSize);
        
        std::string line;
        while (batch.size() < batchSize && std::getline(file_, line)) {
            if (!line.empty()) {
                batch.emplace_back(std::move(line));
            }
        }
        
        return batch;
    }
};
```

#### **Asynchronous I/O**
```cpp
class AsyncLogProcessor {
private:
    std::thread readerThread_;
    std::queue<std::vector<std::string>> batchQueue_;
    std::mutex queueMutex_;
    std::condition_variable condition_;
    
public:
    void startAsyncProcessing(const std::string& filename) {
        readerThread_ = std::thread([this, filename] {
            BufferedLogReader reader(filename);
            
            while (true) {
                auto batch = reader.readBatch(100);
                if (batch.empty()) break;
                
                {
                    std::lock_guard<std::mutex> lock(queueMutex_);
                    batchQueue_.push(std::move(batch));
                }
                condition_.notify_one();
            }
        });
    }
    
    std::vector<std::string> getNextBatch() {
        std::unique_lock<std::mutex> lock(queueMutex_);
        condition_.wait(lock, [this] { return !batchQueue_.empty(); });
        
        auto batch = std::move(batchQueue_.front());
        batchQueue_.pop();
        
        return batch;
    }
};
```

---

## 🛡️ Error Handling & Resilience

### **1. Exception Safety Guarantees**

#### **Strong Exception Safety**
```cpp
class SafeMetricStore {
private:
    std::unordered_map<std::string, double> metrics_;
    mutable std::mutex mutex_;
    
public:
    void updateMetrics(const std::vector<std::pair<std::string, double>>& updates) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        // Create a copy for rollback capability
        auto backup = metrics_;
        
        try {
            // Apply all updates
            for (const auto& [name, value] : updates) {
                metrics_[name] = value;
            }
        } catch (...) {
            // Rollback on any failure
            metrics_ = std::move(backup);
            throw;  // Re-throw the exception
        }
    }
};
```

#### **RAII Resource Management**
```cpp
class FileLogProcessor {
private:
    class FileGuard {
    private:
        std::FILE* file_;
        
    public:
        explicit FileGuard(const std::string& filename) 
            : file_(std::fopen(filename.c_str(), "r")) {
            if (!file_) {
                throw std::runtime_error("Failed to open file: " + filename);
            }
        }
        
        ~FileGuard() {
            if (file_) {
                std::fclose(file_);
            }
        }
        
        std::FILE* get() const { return file_; }
        
        // Non-copyable, movable
        FileGuard(const FileGuard&) = delete;
        FileGuard& operator=(const FileGuard&) = delete;
        FileGuard(FileGuard&& other) noexcept : file_(other.file_) {
            other.file_ = nullptr;
        }
    };
    
public:
    void processFile(const std::string& filename) {
        FileGuard file(filename);  // Automatic cleanup on scope exit
        
        // Process file content
        // No need to manually close - handled by destructor
    }
};
```

### **2. Circuit Breaker Pattern**

```cpp
class CircuitBreaker {
private:
    enum class State { CLOSED, OPEN, HALF_OPEN };
    
    State state_ = State::CLOSED;
    size_t failureCount_ = 0;
    size_t successCount_ = 0;
    std::chrono::steady_clock::time_point lastFailureTime_;
    
    static constexpr size_t FAILURE_THRESHOLD = 5;
    static constexpr size_t SUCCESS_THRESHOLD = 3;
    static constexpr auto TIMEOUT = std::chrono::seconds(60);
    
public:
    template<typename Func>
    auto execute(Func&& func) -> decltype(func()) {
        if (state_ == State::OPEN) {
            auto now = std::chrono::steady_clock::now();
            if (now - lastFailureTime_ < TIMEOUT) {
                throw std::runtime_error("Circuit breaker is OPEN");
            }
            state_ = State::HALF_OPEN;
            successCount_ = 0;
        }
        
        try {
            auto result = func();
            onSuccess();
            return result;
        } catch (...) {
            onFailure();
            throw;
        }
    }
    
private:
    void onSuccess() {
        if (state_ == State::HALF_OPEN) {
            successCount_++;
            if (successCount_ >= SUCCESS_THRESHOLD) {
                state_ = State::CLOSED;
                failureCount_ = 0;
            }
        }
    }
    
    void onFailure() {
        failureCount_++;
        lastFailureTime_ = std::chrono::steady_clock::now();
        
        if (failureCount_ >= FAILURE_THRESHOLD) {
            state_ = State::OPEN;
        }
    }
};
```

### **3. Retry Mechanisms**

```cpp
class RetryableLogIngestor {
private:
    static constexpr size_t MAX_RETRIES = 3;
    static constexpr auto INITIAL_DELAY = std::chrono::milliseconds(100);
    
public:
    bool ingestLogWithRetry(const std::string& jsonLog) {
        auto delay = INITIAL_DELAY;
        
        for (size_t attempt = 0; attempt <= MAX_RETRIES; ++attempt) {
            try {
                return ingestLog(jsonLog);
            } catch (const std::exception& e) {
                if (attempt == MAX_RETRIES) {
                    throw;  // Give up after max retries
                }
                
                // Exponential backoff
                std::this_thread::sleep_for(delay);
                delay *= 2;
            }
        }
        
        return false;
    }
};
```

---

## 📊 Monitoring & Observability Implementation

### **1. Metrics Collection**

```cpp
class MetricsCollector {
private:
    std::unordered_map<std::string, std::atomic<uint64_t>> counters_;
    std::unordered_map<std::string, std::atomic<double>> gauges_;
    mutable std::shared_mutex mutex_;
    
public:
    void incrementCounter(const std::string& name, uint64_t value = 1) {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        counters_[name].fetch_add(value, std::memory_order_relaxed);
    }
    
    void setGauge(const std::string& name, double value) {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        gauges_[name].store(value, std::memory_order_relaxed);
    }
    
    std::string exportPrometheusMetrics() const {
        std::ostringstream oss;
        
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);
            
            // Export counters
            for (const auto& [name, counter] : counters_) {
                oss << "# TYPE " << name << " counter\n";
                oss << name << " " << counter.load() << "\n";
            }
            
            // Export gauges
            for (const auto& [name, gauge] : gauges_) {
                oss << "# TYPE " << name << " gauge\n";
                oss << name << " " << gauge.load() << "\n";
            }
        }
        
        return oss.str();
    }
};
```

### **2. Structured Logging**

```cpp
class StructuredLogger {
private:
    std::ofstream logFile_;
    std::mutex logMutex_;
    
public:
    explicit StructuredLogger(const std::string& filename) 
        : logFile_(filename, std::ios::app) {}
    
    template<typename... Args>
    void log(const std::string& level, const std::string& message, Args&&... args) {
        auto now = std::chrono::system_clock::now();
        auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count();
        
        nlohmann::json logEntry;
        logEntry["timestamp"] = timestamp;
        logEntry["level"] = level;
        logEntry["message"] = message;
        logEntry["component"] = "jsonmetrics";
        
        // Add additional fields
        addFields(logEntry, std::forward<Args>(args)...);
        
        std::lock_guard<std::mutex> lock(logMutex_);
        logFile_ << logEntry.dump() << "\n";
        logFile_.flush();
    }
    
private:
    template<typename T>
    void addFields(nlohmann::json& entry, const std::string& key, T&& value) {
        entry[key] = std::forward<T>(value);
    }
    
    template<typename T, typename... Args>
    void addFields(nlohmann::json& entry, const std::string& key, T&& value, Args&&... args) {
        entry[key] = std::forward<T>(value);
        addFields(entry, std::forward<Args>(args)...);
    }
};
```

### **3. Health Checks**

```cpp
class HealthChecker {
private:
    std::vector<std::function<bool()>> healthChecks_;
    
public:
    void addHealthCheck(const std::string& name, std::function<bool()> check) {
        healthChecks_.emplace_back([name, check = std::move(check)]() {
            try {
                return check();
            } catch (...) {
                return false;
            }
        });
    }
    
    nlohmann::json getHealthStatus() const {
        nlohmann::json health;
        health["status"] = "UP";
        health["checks"] = nlohmann::json::array();
        
        bool allHealthy = true;
        
        for (size_t i = 0; i < healthChecks_.size(); ++i) {
            nlohmann::json checkResult;
            checkResult["name"] = "check_" + std::to_string(i);
            
            bool isHealthy = healthChecks_[i]();
            checkResult["status"] = isHealthy ? "UP" : "DOWN";
            
            health["checks"].push_back(checkResult);
            allHealthy = allHealthy && isHealthy;
        }
        
        if (!allHealthy) {
            health["status"] = "DOWN";
        }
        
        return health;
    }
};
```

---

## 🚀 Advanced Patterns & Techniques

### **1. Template Metaprogramming**

```cpp
// Compile-time metric type validation
template<typename T>
struct is_numeric : std::false_type {};

template<>
struct is_numeric<int> : std::true_type {};

template<>
struct is_numeric<double> : std::true_type {};

template<>
struct is_numeric<float> : std::true_type {};

template<typename T>
constexpr bool is_numeric_v = is_numeric<T>::value;

// SFINAE-based metric updating
template<typename T>
std::enable_if_t<is_numeric_v<T>, void>
updateMetric(const std::string& name, T value) {
    metricStore_->updateMetric(name, static_cast<double>(value));
}

template<typename T>
std::enable_if_t<!is_numeric_v<T>, void>
updateMetric(const std::string& name, T value) {
    static_assert(is_numeric_v<T>, "Metric values must be numeric types");
}
```

### **2. Policy-Based Design**

```cpp
// Storage policies
struct InMemoryStorage {
    using ContainerType = std::unordered_map<std::string, double>;
    
    static void store(ContainerType& container, const std::string& key, double value) {
        container[key] = value;
    }
    
    static double retrieve(const ContainerType& container, const std::string& key) {
        auto it = container.find(key);
        return it != container.end() ? it->second : 0.0;
    }
};

struct RedisStorage {
    // Redis-based storage implementation
    static void store(RedisClient& client, const std::string& key, double value);
    static double retrieve(RedisClient& client, const std::string& key);
};

// Generic metric store with pluggable storage
template<typename StoragePolicy>
class GenericMetricStore {
private:
    typename StoragePolicy::ContainerType storage_;
    
public:
    void updateMetric(const std::string& name, double value) {
        StoragePolicy::store(storage_, name, value);
    }
    
    double getMetric(const std::string& name) const {
        return StoragePolicy::retrieve(storage_, name);
    }
};

using InMemoryMetricStore = GenericMetricStore<InMemoryStorage>;
using RedisMetricStore = GenericMetricStore<RedisStorage>;
```

### **3. Visitor Pattern for JSON Processing**

```cpp
class JsonVisitor {
public:
    virtual ~JsonVisitor() = default;
    virtual void visitNumber(const std::string& path, double value) = 0;
    virtual void visitString(const std::string& path, const std::string& value) = 0;
    virtual void visitArray(const std::string& path, const nlohmann::json& array) = 0;
    virtual void visitObject(const std::string& path, const nlohmann::json& object) = 0;
};

class MetricExtractorVisitor : public JsonVisitor {
private:
    std::unordered_map<std::string, double> metrics_;
    
public:
    void visitNumber(const std::string& path, double value) override {
        metrics_[sanitizePath(path)] = value;
    }
    
    void visitString(const std::string& path, const std::string& value) override {
        // Try to parse as number
        try {
            double numValue = std::stod(value);
            metrics_[sanitizePath(path)] = numValue;
        } catch (...) {
            // Ignore non-numeric strings
        }
    }
    
    void visitArray(const std::string& path, const nlohmann::json& array) override {
        for (size_t i = 0; i < array.size(); ++i) {
            std::string indexPath = path + "_" + std::to_string(i);
            processJson(array[i], indexPath);
        }
    }
    
    void visitObject(const std::string& path, const nlohmann::json& object) override {
        for (auto it = object.begin(); it != object.end(); ++it) {
            std::string newPath = path.empty() ? it.key() : path + "_" + it.key();
            processJson(it.value(), newPath);
        }
    }
    
    const std::unordered_map<std::string, double>& getMetrics() const {
        return metrics_;
    }
    
private:
    void processJson(const nlohmann::json& json, const std::string& path) {
        if (json.is_number()) {
            visitNumber(path, json.get<double>());
        } else if (json.is_string()) {
            visitString(path, json.get<std::string>());
        } else if (json.is_array()) {
            visitArray(path, json);
        } else if (json.is_object()) {
            visitObject(path, json);
        }
    }
};
```

---

## 🔧 Build System & Deployment

### **1. Advanced CMake Configuration**

```cmake
# Advanced CMakeLists.txt with all features
cmake_minimum_required(VERSION 3.12)
project(JsonLogToPrometheusMetrics 
    VERSION 1.0.0 
    DESCRIPTION "High-performance JSON to Prometheus metrics converter"
    LANGUAGES CXX)

# Feature options
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_BENCHMARKS "Build performance benchmarks" OFF)
option(ENABLE_COVERAGE "Enable code coverage" OFF)
option(ENABLE_SANITIZERS "Enable address/memory sanitizers" OFF)
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

# C++ standard and compiler features
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler-specific flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall -Wextra -Wpedantic
        -Wconversion -Wsign-conversion
        -Wno-unused-parameter
        $<$<CONFIG:Debug>:-g -O0 -DDEBUG>
        $<$<CONFIG:Release>:-O3 -DNDEBUG -march=native>
    )
endif()

# Sanitizers
if(ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
endif()

# Coverage
if(ENABLE_COVERAGE)
    add_compile_options(--coverage)
    add_link_options(--coverage)
endif()

# Find or fetch dependencies
find_package(Threads REQUIRED)

include(FetchContent)

# nlohmann/json
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.2
    GIT_SHALLOW TRUE
)

# Catch2 for testing
if(BUILD_TESTS)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.4.0
        GIT_SHALLOW TRUE
    )
endif()

# Google Benchmark for performance testing
if(BUILD_BENCHMARKS)
    FetchContent_Declare(
        benchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG v1.8.3
        GIT_SHALLOW TRUE
    )
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
endif()

FetchContent_MakeAvailable(nlohmann_json)
if(BUILD_TESTS)
    FetchContent_MakeAvailable(Catch2)
endif()
if(BUILD_BENCHMARKS)
    FetchContent_MakeAvailable(benchmark)
endif()

# Library target
add_library(jsonmetrics ${JSONMETRICS_SOURCES})
target_include_directories(jsonmetrics PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_link_libraries(jsonmetrics PUBLIC nlohmann_json::nlohmann_json Threads::Threads)

# Set library properties
set_target_properties(jsonmetrics PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES)

# Main executable
add_executable(jsonmetrics_app src/main.cpp)
target_link_libraries(jsonmetrics_app PRIVATE jsonmetrics)

# Testing
if(BUILD_TESTS)
    enable_testing()
    add_executable(jsonmetrics_tests ${TEST_SOURCES})
    target_link_libraries(jsonmetrics_tests PRIVATE jsonmetrics Catch2::Catch2WithMain)
    
    include(CTest)
    include(Catch)
    catch_discover_tests(jsonmetrics_tests)
endif()

# Benchmarks
if(BUILD_BENCHMARKS)
    add_executable(jsonmetrics_benchmarks ${BENCHMARK_SOURCES})
    target_link_libraries(jsonmetrics_benchmarks PRIVATE jsonmetrics benchmark::benchmark)
endif()

# Installation
include(GNUInstallDirs)
install(TARGETS jsonmetrics jsonmetrics_app
    EXPORT JsonMetricsTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Export configuration
install(EXPORT JsonMetricsTargets
    FILE JsonMetricsTargets.cmake
    NAMESPACE JsonMetrics::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/JsonMetrics)

# Package configuration
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    JsonMetricsConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)

install(FILES 
    ${CMAKE_CURRENT_BINARY_DIR}/JsonMetricsConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/JsonMetrics)
```

### **2. Docker Multi-Stage Build**

```dockerfile
# Multi-stage Dockerfile for optimal image size
ARG BUILD_TYPE=Release

# Build stage
FROM alpine:3.18 AS builder

# Install build dependencies
RUN apk add --no-cache \
    g++ \
    cmake \
    make \
    git \
    ninja \
    ccache

# Set up build environment
WORKDIR /src
ENV CCACHE_DIR=/tmp/ccache
ENV CMAKE_GENERATOR=Ninja

# Copy source code
COPY . .

# Build application
RUN mkdir -p build && cd build && \
    cmake .. \
        -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
        -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
        -DBUILD_TESTS=OFF \
        -DBUILD_SHARED_LIBS=OFF && \
    ninja jsonmetrics_app

# Test stage (optional)
FROM builder AS tester
RUN cd build && \
    cmake .. -DBUILD_TESTS=ON && \
    ninja jsonmetrics_tests && \
    ./jsonmetrics_tests

# Runtime stage
FROM alpine:3.18 AS runtime

# Install runtime dependencies only
RUN apk add --no-cache \
    libstdc++ \
    libgcc \
    ca-certificates && \
    adduser -D -s /bin/sh jsonmetrics

# Copy binary from build stage
COPY --from=builder /src/build/jsonmetrics_app /usr/local/bin/

# Security: run as non-root user
USER jsonmetrics

# Health check
HEALTHCHECK --interval=30s --timeout=3s --start-period=5s --retries=3 \
    CMD curl -f http://localhost:8080/health || exit 1

# Expose metrics port
EXPOSE 8080

# Default command
ENTRYPOINT ["jsonmetrics_app"]
CMD ["--port", "8080"]

# Metadata
LABEL maintainer="your-email@example.com"
LABEL version="1.0.0"
LABEL description="JSON Log to Prometheus Metrics Converter"
```

### **3. Kubernetes Deployment**

```yaml
# kubernetes/deployment.yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: jsonmetrics
  labels:
    app: jsonmetrics
    version: v1.0.0
spec:
  replicas: 3
  selector:
    matchLabels:
      app: jsonmetrics
  template:
    metadata:
      labels:
        app: jsonmetrics
        version: v1.0.0
      annotations:
        prometheus.io/scrape: "true"
        prometheus.io/port: "8080"
        prometheus.io/path: "/metrics"
    spec:
      securityContext:
        runAsNonRoot: true
        runAsUser: 1000
        fsGroup: 1000
      containers:
      - name: jsonmetrics
        image: jsonmetrics:1.0.0
        ports:
        - containerPort: 8080
          name: metrics
          protocol: TCP
        env:
        - name: PORT
          value: "8080"
        - name: LOG_LEVEL
          value: "INFO"
        resources:
          requests:
            memory: "64Mi"
            cpu: "50m"
          limits:
            memory: "128Mi"
            cpu: "100m"
        livenessProbe:
          httpGet:
            path: /health
            port: 8080
          initialDelaySeconds: 30
          periodSeconds: 10
        readinessProbe:
          httpGet:
            path: /health
            port: 8080
          initialDelaySeconds: 5
          periodSeconds: 5
        volumeMounts:
        - name: logs
          mountPath: /var/log/app
          readOnly: true
      volumes:
      - name: logs
        hostPath:
          path: /var/log/applications
---
apiVersion: v1
kind: Service
metadata:
  name: jsonmetrics-service
  labels:
    app: jsonmetrics
spec:
  selector:
    app: jsonmetrics
  ports:
  - port: 8080
    targetPort: 8080
    name: metrics
  type: ClusterIP
---
apiVersion: monitoring.coreos.com/v1
kind: ServiceMonitor
metadata:
  name: jsonmetrics-monitor
  labels:
    app: jsonmetrics
spec:
  selector:
    matchLabels:
      app: jsonmetrics
  endpoints:
  - port: metrics
    path: /metrics
    interval: 15s
```

---

This technical implementation guide provides deep insights into the advanced patterns, optimization techniques, and production deployment strategies used in the JSON-Log-To-Prometheus-Metrics project. Each section demonstrates professional-grade C++ development practices and modern software engineering principles.
