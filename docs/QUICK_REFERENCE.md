# 🚀 Quick Reference & Examples

![Quick Start](https://img.shields.io/badge/Quick-Start-28a745?style=for-the-badge&logo=rocket&logoColor=white)
![Examples](https://img.shields.io/badge/Examples-Ready-17a2b8?style=for-the-badge&logo=code&logoColor=white)
![Cheat Sheet](https://img.shields.io/badge/Cheat-Sheet-ffc107?style=for-the-badge&logo=bookmark&logoColor=white)

Quick reference guide with practical examples for the JSON-Log-To-Prometheus-Metrics project.

## 📖 Table of Contents

- [Installation](#-installation)
- [Basic Usage](#-basic-usage) 
- [Advanced Examples](#-advanced-examples)
- [CLI Cheat Sheet](#-cli-cheat-sheet)
- [JSON Patterns](#-json-patterns)
- [Troubleshooting](#-troubleshooting)

---

## 🔧 Installation

### Option 1: Build from Source
```bash
git clone https://github.com/username/JSON-Log-To-Prometheus-Metrics.git
cd JSON-Log-To-Prometheus-Metrics
mkdir build && cd build
cmake .. && make -j$(nproc)
```

### Option 2: Docker
```bash
docker build -t jsonmetrics .
docker run -p 8080:8080 jsonmetrics
```

### Option 3: One-liner
```bash
curl -sSL https://raw.githubusercontent.com/username/JSON-Log-To-Prometheus-Metrics/main/install.sh | bash
```

---

## 💡 Basic Usage

### 🎯 Convert JSON to Metrics (Output Mode)
```bash
# Single JSON log
echo '{"cpu": 45.2, "memory": 1024}' | ./jsonmetrics_app --output

# Multiple logs
echo -e '{"cpu": 45.2}\n{"memory": 1024}\n{"errors": 3}' | ./jsonmetrics_app --output

# From file
./jsonmetrics_app --input app.jsonl --output
```

### 🌐 Start HTTP Server
```bash
# Default port 8080
./jsonmetrics_app --input app.jsonl

# Custom port and host
./jsonmetrics_app --port 9090 --host 0.0.0.0 --input app.jsonl

# Access metrics
curl http://localhost:8080/metrics
```

### 📊 Real-time Monitoring
```bash
# Tail logs and serve metrics
tail -f /var/log/app.jsonl | ./jsonmetrics_app --verbose

# Batch processing with custom size
./jsonmetrics_app --input large.jsonl --batch-size 500 --verbose
```

---

## 🚀 Advanced Examples

### 📈 E-commerce Application Monitoring

**Input JSON:**
```json
{
  "timestamp": "2025-08-13T15:30:00Z",
  "service": "checkout",
  "request_id": "req-12345",
  "user_id": 67890,
  "metrics": {
    "processing_time_ms": 245.7,
    "database_queries": 12,
    "cache_hits": 8,
    "cache_misses": 4
  },
  "business": {
    "cart_value": 99.99,
    "items_count": 3,
    "discount_applied": 10.00
  },
  "performance": {
    "cpu_usage": 34.5,
    "memory_mb": 256,
    "response_codes": [200, 200, 404, 200]
  }
}
```

**Command:**
```bash
echo '$JSON' | ./jsonmetrics_app --output --verbose
```

**Output:**
```prometheus
jsonlog_business_cart_value 99.990
jsonlog_business_discount_applied 10.000
jsonlog_business_items_count 3.000
jsonlog_metrics_cache_hits 8.000
jsonlog_metrics_cache_misses 4.000
jsonlog_metrics_database_queries 12.000
jsonlog_metrics_processing_time_ms 245.700
jsonlog_performance_cpu_usage 34.500
jsonlog_performance_memory_mb 256.000
jsonlog_performance_response_codes_0 200.000
jsonlog_performance_response_codes_1 200.000
jsonlog_performance_response_codes_2 404.000
jsonlog_performance_response_codes_3 200.000
jsonlog_request_id 12345.000
jsonlog_user_id 67890.000
```

### 🔧 Microservices Monitoring

**Service A - API Gateway:**
```bash
echo '{
  "service": "api-gateway",
  "requests_per_second": 1250,
  "avg_response_time": 45.2,
  "error_rate": 0.02,
  "upstream_services": {
    "auth": {"latency": 12.5, "errors": 0},
    "user": {"latency": 23.1, "errors": 1},
    "order": {"latency": 156.7, "errors": 2}
  }
}' | ./jsonmetrics_app --output
```

**Service B - Database:**
```bash
echo '{
  "service": "postgres",
  "connections": {"active": 45, "idle": 15, "max": 100},
  "queries": {"select": 1250, "insert": 89, "update": 45, "delete": 12},
  "performance": {"avg_query_time": 2.3, "slow_queries": 3}
}' | ./jsonmetrics_app --output
```

### 📱 IoT Device Monitoring

**Temperature Sensor:**
```bash
echo '{
  "device_id": "temp-sensor-001",
  "location": "warehouse-a",
  "readings": {
    "temperature_c": 23.5,
    "humidity_pct": 65.2,
    "pressure_hpa": 1013.25
  },
  "status": {
    "battery_pct": 87,
    "signal_strength": -45,
    "uptime_hours": 168.5
  }
}' | ./jsonmetrics_app --output
```

### 🚗 Vehicle Telemetry

**Fleet Management:**
```bash
echo '{
  "vehicle_id": "truck-042",
  "location": {"lat": 40.7128, "lon": -74.0060},
  "engine": {
    "rpm": 2100,
    "fuel_level": 67.5,
    "temperature_c": 89.2,
    "oil_pressure": 45.6
  },
  "performance": {
    "speed_kmh": 75.0,
    "mileage_total": 125678.9,
    "fuel_consumption_lph": 12.3
  }
}' | ./jsonmetrics_app --output
```

---

## 📋 CLI Cheat Sheet

### 🔧 Common Commands

```bash
# Basic conversion
./jsonmetrics_app --output < input.jsonl

# Server mode with logging
./jsonmetrics_app --verbose --port 9090

# Strict mode (fail on errors)
./jsonmetrics_app --strict --input critical.jsonl

# High-performance batch processing
./jsonmetrics_app --batch-size 1000 --input huge.jsonl

# Custom host binding
./jsonmetrics_app --host 0.0.0.0 --port 8080
```

### 🎛️ Configuration Options

| Option | Short | Default | Description |
|--------|-------|---------|-------------|
| `--port` | `-p` | `8080` | HTTP server port |
| `--host` | `-h` | `localhost` | HTTP server host |
| `--input` | `-i` | `stdin` | Input file path |
| `--batch-size` | `-b` | `100` | Batch processing size |
| `--strict` | `-s` | `false` | Strict JSON parsing |
| `--verbose` | `-v` | `false` | Verbose logging |
| `--output` | `-o` | `false` | Output mode (no server) |
| `--help` | | | Show help message |
| `--version` | | | Show version info |

### 🚀 Performance Tuning

```bash
# High throughput
./jsonmetrics_app --batch-size 500 --input large.jsonl

# Low latency
./jsonmetrics_app --batch-size 1 --verbose

# Memory efficient
./jsonmetrics_app --batch-size 50 --input memory_constrained.jsonl

# Maximum performance
./jsonmetrics_app --batch-size 1000 --input /dev/stdin < massive.jsonl
```

---

## 📝 JSON Patterns

### ✅ Supported Patterns

#### Simple Values
```json
{"cpu": 45.2, "memory": 1024, "errors": 3}
```
→ `jsonlog_cpu 45.200`, `jsonlog_memory 1024.000`, `jsonlog_errors 3.000`

#### Nested Objects
```json
{"server": {"cpu": 45.2, "memory": {"used": 1024, "free": 2048}}}
```
→ `jsonlog_server_cpu 45.200`, `jsonlog_server_memory_used 1024.000`, `jsonlog_server_memory_free 2048.000`

#### Arrays
```json
{"response_times": [100, 150, 200], "status_codes": [200, 404, 500]}
```
→ `jsonlog_response_times_0 100.000`, `jsonlog_response_times_1 150.000`, etc.

#### Mixed Types
```json
{"service": "api", "port": 8080, "healthy": true, "uptime": 3600.5}
```
→ `jsonlog_port 8080.000`, `jsonlog_uptime 3600.500` (non-numeric fields ignored)

#### Deep Nesting
```json
{"app": {"db": {"pool": {"active": 10, "idle": 5}}}}
```
→ `jsonlog_app_db_pool_active 10.000`, `jsonlog_app_db_pool_idle 5.000`

### ❌ Limitations

- **String values**: Ignored unless they're numeric strings
- **Boolean values**: Ignored (not converted to 0/1)
- **Null values**: Ignored
- **Complex arrays**: Only numeric values are extracted

---

## 🩺 Troubleshooting

### Common Issues

#### 1. **No metrics extracted**
```bash
# Problem: Only strings in JSON
echo '{"name": "server", "status": "running"}' | ./jsonmetrics_app --output
# Output: (empty)

# Solution: Include numeric values
echo '{"name": "server", "port": 8080, "uptime": 3600}' | ./jsonmetrics_app --output
```

#### 2. **Invalid JSON errors**
```bash
# Problem: Malformed JSON
echo '{"cpu": 45.2, "memory":}' | ./jsonmetrics_app --strict
# Error: JSON parse error

# Solution: Use non-strict mode or fix JSON
echo '{"cpu": 45.2}' | ./jsonmetrics_app --output
```

#### 3. **Server won't start**
```bash
# Problem: Port already in use
./jsonmetrics_app --port 8080
# Error: Failed to start HTTP server

# Solution: Use different port
./jsonmetrics_app --port 9090
```

#### 4. **Performance issues**
```bash
# Problem: Processing very large files slowly
./jsonmetrics_app --input huge.jsonl

# Solution: Increase batch size
./jsonmetrics_app --batch-size 1000 --input huge.jsonl
```

### Debug Commands

```bash
# Check if binary works
./jsonmetrics_app --version

# Test with simple JSON
echo '{"test": 123}' | ./jsonmetrics_app --output --verbose

# Validate JSON syntax
echo '$JSON' | python -m json.tool

# Monitor resource usage
top -p $(pgrep jsonmetrics_app)

# Check network binding
netstat -tlnp | grep :8080
```

### Log Analysis

```bash
# Enable verbose logging
./jsonmetrics_app --verbose --input app.jsonl 2>&1 | tee debug.log

# Filter errors only
./jsonmetrics_app --verbose --input app.jsonl 2>&1 | grep -i error

# Count processed logs
./jsonmetrics_app --verbose --input app.jsonl 2>&1 | grep "Final Statistics" -A 3
```

---

## 📊 Monitoring Examples

### Prometheus Config

```yaml
# prometheus.yml
global:
  scrape_interval: 15s

scrape_configs:
  - job_name: 'jsonmetrics'
    static_configs:
      - targets: ['localhost:8080']
    metrics_path: '/metrics'
    scrape_interval: 10s
    scrape_timeout: 5s
```

### Grafana Queries

```promql
# Request rate
rate(jsonlog_requests_total[5m])

# Error rate
rate(jsonlog_errors_total[5m]) / rate(jsonlog_requests_total[5m])

# 95th percentile response time
histogram_quantile(0.95, rate(jsonlog_response_time_bucket[5m]))

# Memory usage
jsonlog_memory_usage_bytes / 1024 / 1024
```

### Alert Rules

```yaml
# alerts.yml
groups:
  - name: jsonmetrics
    rules:
      - alert: HighErrorRate
        expr: rate(jsonlog_errors_total[5m]) > 0.1
        for: 2m
        labels:
          severity: warning
        annotations:
          summary: High error rate detected
          
      - alert: HighMemoryUsage
        expr: jsonlog_memory_usage_bytes > 1073741824  # 1GB
        for: 5m
        labels:
          severity: critical
        annotations:
          summary: Memory usage exceeded 1GB
```

---

## 🎯 Best Practices

### 1. **JSON Structure Design**
```json
// ✅ Good: Clear numeric metrics
{
  "service": "api",
  "metrics": {
    "requests_per_second": 120.5,
    "avg_response_time_ms": 45.2,
    "error_count": 3
  }
}

// ❌ Avoid: Unclear or non-numeric values  
{
  "service": "api",
  "status": "good",
  "performance": "excellent"
}
```

### 2. **Metric Naming**
```json
// ✅ Good: Descriptive names with units
{
  "cpu_usage_percent": 45.2,
  "memory_usage_mb": 512,
  "response_time_ms": 123.5
}

// ❌ Avoid: Ambiguous names
{
  "cpu": 45.2,
  "mem": 512,
  "time": 123.5
}
```

### 3. **Performance Optimization**
```bash
# ✅ Good: Batch processing for large files
./jsonmetrics_app --batch-size 500 --input large.jsonl

# ✅ Good: Use output mode for one-time processing
./jsonmetrics_app --input logs.jsonl --output > metrics.txt

# ❌ Avoid: Processing huge files without batching
./jsonmetrics_app --batch-size 1 --input huge.jsonl
```

### 4. **Error Handling**
```bash
# ✅ Good: Use strict mode for critical logs
./jsonmetrics_app --strict --input critical.jsonl

# ✅ Good: Use verbose mode for debugging
./jsonmetrics_app --verbose --input problematic.jsonl

# ❌ Avoid: Ignoring errors in production
./jsonmetrics_app --input logs.jsonl 2>/dev/null
```

---

<div align="center">

**🎉 Happy Monitoring! 🎉**

*Need help? Check out our [Documentation](../docs/) or open an [Issue](https://github.com/username/JSON-Log-To-Prometheus-Metrics/issues)*

</div>
