# JSON-Log-To-Prometheus-Metrics

![C++](https://img.shields.io/badge/c++-%2300599C.svg?style=for-the-badge&logo=c%2B%2B&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-%23008FBA.svg?style=for-the-badge&logo=cmake&logoColor=white)
![Prometheus](https://img.shields.io/badge/Prometheus-E6522C?style=for-the-badge&logo=Prometheus&logoColor=white)

A high-performance C++17 application that converts JSON log files into Prometheus metrics with real-time HTTP exposition.

## ✨ Features

- **Real-time Processing**: Process JSON logs from files or stdin
- **Prometheus Compatible**: Outputs metrics in Prometheus format  
- **HTTP Server**: Built-in HTTP server with `/metrics` endpoint
- **High Performance**: Multi-threaded processing
- **Thread Safe**: Concurrent metric storage and retrieval
- **Smart Parsing**: Recursive JSON parsing with array support

## � Quick Start

```bash
# Clone and build
git clone https://github.com/kemalerbakirci/JSON-Log-To-Prometheus-Metrics.git
cd JSON-Log-To-Prometheus-Metrics
mkdir build && cd build
cmake .. && make -j$(nproc)

# Basic usage
echo '{"cpu_usage": 75.5, "memory_mb": 1024}' | ./jsonmetrics_app --output
```

**Output:**
```prometheus
jsonlog_cpu_usage 75.500
jsonlog_memory_mb 1024.000
```

## 📦 Installation

```bash
# Prerequisites: C++17, CMake 3.12+
git clone https://github.com/kemalerbakirci/JSON-Log-To-Prometheus-Metrics.git
cd JSON-Log-To-Prometheus-Metrics

mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Run tests
make test
```

## 💡 Usage Examples

### Process JSON from stdin
```bash
echo '{"requests": 1500, "errors": 5, "response_time": 125.7}' | ./jsonmetrics_app --output
```

### Process JSON log file
```bash
./jsonmetrics_app --input /var/log/app.jsonl --output
```

### Start HTTP metrics server
```bash
./jsonmetrics_app --port 9090 --input /var/log/app.jsonl
# Metrics available at: http://localhost:9090/metrics
```

## ️ CLI Reference

```bash
Usage: ./jsonmetrics_app [options]

Options:
  -p, --port PORT       HTTP server port (default: 8080)
  -h, --host HOST       HTTP server host (default: localhost)  
  -i, --input FILE      Input file (default: stdin)
  -b, --batch-size N    Batch processing size (default: 100)
  -s, --strict          Strict JSON parsing mode
  -v, --verbose         Verbose output
  -o, --output          Output metrics and exit (no server)
  --help               Show this help message
  --version            Show version information
```

## 🏗️ Architecture

```
JSON Logs → Parser → Metric Store → HTTP Server → Prometheus
```

- **Parser**: Recursive JSON extraction with Prometheus-safe naming
- **MetricStore**: Thread-safe in-memory storage
- **Exporter**: Prometheus exposition format
- **Server**: Asynchronous HTTP server with `/metrics` endpoint

## 📚 Documentation

- [📖 Learning Topics](docs/LEARNING_TOPICS.md) - C++17 and architecture guide
- [🔧 Technical Guide](docs/TECHNICAL_GUIDE.md) - Implementation details
- [📊 Quick Reference](docs/QUICK_REFERENCE.md) - Usage examples

## 🧪 Testing

```bash
cd build
make test          # All tests
./jsonmetrics_tests # Unit tests
```

## 🙏 Acknowledgments

- [nlohmann/json](https://github.com/nlohmann/json) - JSON parsing library
- [Catch2](https://github.com/catchorg/Catch2) - Testing framework

---

**⭐ Star this repository if it helped you!**