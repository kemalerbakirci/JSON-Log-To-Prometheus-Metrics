# Usage Guide

Comprehensive guide for using the JSON-Log-To-Prometheus-Metrics application.

## Command Line Interface

### Basic Usage

```bash
# Start the metrics server
./jsonmetrics --port 8080 --host localhost

# With custom configuration
./jsonmetrics --port 9090 --host 0.0.0.0 --precision 2
```

### Command Line Options

| Option | Description | Default | Example |
|--------|-------------|---------|---------|
| `--port` | HTTP server port | 8080 | `--port 9090` |
| `--host` | HTTP server host | localhost | `--host 0.0.0.0` |
| `--precision` | Metric value precision | 3 | `--precision 2` |
| `--input` | Input source | stdin | `--input /var/log/app.log` |
| `--batch-size` | Batch processing size | 100 | `--batch-size 500` |
| `--strict` | Strict JSON parsing | false | `--strict` |
| `--help` | Show help message | - | `--help` |
| `--version` | Show version info | - | `--version` |

### Environment Variables

```bash
# Alternative configuration via environment
export JSONMETRICS_PORT=8080
export JSONMETRICS_HOST=localhost
export JSONMETRICS_PRECISION=3
export JSONMETRICS_BATCH_SIZE=100
export JSONMETRICS_STRICT_MODE=false

./jsonmetrics
```

## Input Methods

### 1. Standard Input (stdin)

Feed JSON logs line by line:

```bash
# From pipe
echo '{"latency_ms": 123, "users": 42}' | ./jsonmetrics

# From file
cat /var/log/app.log | ./jsonmetrics

# From tail (real-time processing)
tail -f /var/log/app.log | ./jsonmetrics
```

### 2. File Input

Process log files directly:

```bash
# Single file
./jsonmetrics --input /var/log/application.log

# Multiple files
./jsonmetrics --input "/var/log/app*.log"

# Watch mode (follow file changes)
./jsonmetrics --input /var/log/app.log --follow
```

### 3. Network Input (Future Enhancement)

```bash
# TCP listener
./jsonmetrics --tcp-port 5140

# UDP listener
./jsonmetrics --udp-port 5140

# HTTP POST endpoint
./jsonmetrics --http-input-port 8081
```

## Running the HTTP Server

### Basic Server Startup

```bash
# Start server on default port
./jsonmetrics
# Server available at: http://localhost:8080/metrics

# Custom port and host
./jsonmetrics --port 9090 --host 0.0.0.0
# Server available at: http://0.0.0.0:9090/metrics
```

### Server Health Check

```bash
# Check if server is responding
curl http://localhost:8080/metrics

# Expected response format:
# HTTP/1.1 200 OK
# Content-Type: text/plain
# 
# jsonlog_metric_name 123.456
# jsonlog_another_metric 789.012
```

### Server Status

```bash
# Get server information
curl http://localhost:8080/status

# Response includes:
# - Uptime
# - Total metrics count
# - Processing statistics
# - Memory usage
```

## Processing JSON Logs

### Supported JSON Formats

**Simple flat JSON:**
```json
{"timestamp": "2025-01-01T12:00:00Z", "response_time": 245, "status_code": 200}
```

**Nested JSON:**
```json
{
  "service": "user-api",
  "metrics": {
    "cpu": 45.2,
    "memory": 512,
    "disk": {"usage": 78.5, "free": 1024}
  }
}
```

**Arrays with numeric values:**
```json
{
  "response_times": [100, 150, 200],
  "scores": [95, 87, 92]
}
```

**Mixed data types:**
```json
{
  "message": "Request processed",
  "success": true,
  "duration_ms": 123.5,
  "retry_count": 2,
  "metadata": {
    "user_id": 12345,
    "session_score": 98.7
  }
}
```

### Metric Extraction Examples

| Input JSON | Extracted Metrics |
|------------|-------------------|
| `{"latency": 100}` | `jsonlog_latency 100.000` |
| `{"cpu": {"usage": 75}}` | `jsonlog_cpu_usage 75.000` |
| `{"values": [1, 2, 3]}` | `jsonlog_values_0 1.000`<br>`jsonlog_values_1 2.000`<br>`jsonlog_values_2 3.000` |

## Viewing Metrics Output

### Metrics Endpoint

```bash
# View all current metrics
curl http://localhost:8080/metrics

# Sample output:
jsonlog_cpu_usage 45.200
jsonlog_memory_usage 512.000
jsonlog_response_time_ms 123.500
jsonlog_user_count 42.000
```

### Filtering Metrics

```bash
# Filter specific metrics with grep
curl -s http://localhost:8080/metrics | grep "cpu"

# Filter by value range
curl -s http://localhost:8080/metrics | awk '$2 > 100'
```

### Monitoring Script

```bash
#!/bin/bash
# monitor_metrics.sh - Simple monitoring script

while true; do
    echo "=== $(date) ==="
    curl -s http://localhost:8080/metrics | head -10
    echo ""
    sleep 5
done
```

## Prometheus Integration

### Prometheus Configuration

Add to your `prometheus.yml`:

```yaml
global:
  scrape_interval: 15s
  evaluation_interval: 15s

rule_files:
  # - "first_rules.yml"
  # - "second_rules.yml"

scrape_configs:
  - job_name: 'json-log-metrics'
    static_configs:
      - targets: ['localhost:8080']
    scrape_interval: 10s
    metrics_path: /metrics
    honor_labels: true
    
  # Multiple instances
  - job_name: 'json-log-metrics-cluster'
    static_configs:
      - targets: 
          - 'server1:8080'
          - 'server2:8080'
          - 'server3:8080'
    scrape_interval: 10s
    metrics_path: /metrics
```

### Grafana Dashboard

Sample Grafana queries:

```promql
# Average response time over 5 minutes
rate(jsonlog_response_time_ms[5m])

# 95th percentile response time
histogram_quantile(0.95, rate(jsonlog_response_time_ms_bucket[5m]))

# Error rate (assuming status codes)
rate(jsonlog_status_code{status_code!~"2.."}[5m]) / rate(jsonlog_status_code[5m]) * 100

# CPU usage trend
jsonlog_cpu_usage

# Memory usage growth
increase(jsonlog_memory_usage[1h])
```

### Alert Rules

Example Prometheus alerting rules:

```yaml
# alerts.yml
groups:
  - name: json-log-metrics
    rules:
      - alert: HighResponseTime
        expr: jsonlog_response_time_ms > 1000
        for: 2m
        labels:
          severity: warning
        annotations:
          summary: "High response time detected"
          description: "Response time is {{ $value }}ms"
          
      - alert: HighCPUUsage
        expr: jsonlog_cpu_usage > 80
        for: 5m
        labels:
          severity: critical
        annotations:
          summary: "High CPU usage detected"
          description: "CPU usage is {{ $value }}%"
```

## Production Deployment

### Systemd Service

Create `/etc/systemd/system/jsonmetrics.service`:

```ini
[Unit]
Description=JSON Log to Prometheus Metrics
After=network.target

[Service]
Type=simple
User=jsonmetrics
Group=jsonmetrics
WorkingDirectory=/opt/jsonmetrics
ExecStart=/opt/jsonmetrics/bin/jsonmetrics --port 8080 --input /var/log/app.log
Restart=always
RestartSec=5
StandardOutput=journal
StandardError=journal

[Install]
WantedBy=multi-user.target
```

Enable and start:

```bash
sudo systemctl enable jsonmetrics
sudo systemctl start jsonmetrics
sudo systemctl status jsonmetrics
```

### Docker Deployment

```dockerfile
# Dockerfile
FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

COPY jsonmetrics /usr/local/bin/
COPY config/ /etc/jsonmetrics/

EXPOSE 8080

USER nobody

ENTRYPOINT ["/usr/local/bin/jsonmetrics"]
CMD ["--port", "8080", "--host", "0.0.0.0"]
```

Build and run:

```bash
docker build -t jsonmetrics:latest .
docker run -d -p 8080:8080 -v /var/log:/var/log:ro jsonmetrics:latest
```

### Kubernetes Deployment

```yaml
# deployment.yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: jsonmetrics
spec:
  replicas: 3
  selector:
    matchLabels:
      app: jsonmetrics
  template:
    metadata:
      labels:
        app: jsonmetrics
    spec:
      containers:
      - name: jsonmetrics
        image: jsonmetrics:latest
        ports:
        - containerPort: 8080
        volumeMounts:
        - name: logs
          mountPath: /var/log
          readOnly: true
        resources:
          requests:
            memory: "64Mi"
            cpu: "100m"
          limits:
            memory: "128Mi"
            cpu: "200m"
      volumes:
      - name: logs
        hostPath:
          path: /var/log

---
apiVersion: v1
kind: Service
metadata:
  name: jsonmetrics-service
spec:
  selector:
    app: jsonmetrics
  ports:
  - port: 8080
    targetPort: 8080
  type: ClusterIP
```

## Performance Tuning

### Batch Processing

```bash
# Increase batch size for high-throughput scenarios
./jsonmetrics --batch-size 1000

# Decrease for low-latency requirements
./jsonmetrics --batch-size 10
```

### Memory Management

```bash
# Monitor memory usage
./jsonmetrics --memory-limit 1GB

# Enable periodic cleanup (future enhancement)
./jsonmetrics --cleanup-interval 3600
```

### CPU Optimization

```bash
# Multi-threaded processing (future enhancement)
./jsonmetrics --threads 4

# CPU affinity
taskset -c 0,1 ./jsonmetrics
```

## Troubleshooting

### Common Issues

**Server won't start:**
```bash
# Check if port is already in use
netstat -tlnp | grep 8080

# Use different port
./jsonmetrics --port 8081
```

**No metrics appearing:**
```bash
# Test JSON parsing
echo '{"test": 123}' | ./jsonmetrics --dry-run

# Check input format
./jsonmetrics --validate-json
```

**High memory usage:**
```bash
# Monitor metrics count
curl -s http://localhost:8080/status | grep metrics_count

# Enable debug logging
./jsonmetrics --log-level debug
```

### Debug Mode

```bash
# Enable verbose logging
./jsonmetrics --debug

# Validate JSON without processing
./jsonmetrics --validate-only < input.log

# Dry run mode
./jsonmetrics --dry-run < input.log
```

### Health Monitoring

```bash
# Health check script
#!/bin/bash
RESPONSE=$(curl -s -o /dev/null -w "%{http_code}" http://localhost:8080/metrics)
if [ $RESPONSE -eq 200 ]; then
    echo "Service is healthy"
    exit 0
else
    echo "Service is unhealthy (HTTP $RESPONSE)"
    exit 1
fi
```