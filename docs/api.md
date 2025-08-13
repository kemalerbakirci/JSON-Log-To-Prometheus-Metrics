# API Documentation

Complete API reference for the JSON-Log-To-Prometheus-Metrics service.

## HTTP Endpoints

### GET /metrics

Returns all current metrics in Prometheus exposition format.

**URL**: `/metrics`  
**Method**: `GET`  
**Content-Type**: `text/plain`  
**Cache-Control**: `no-cache`

**Response Format**:
```
metric_name value
metric_name value
...
```

**Example Request**:
```bash
curl http://localhost:8080/metrics
```

**Example Response**:
```
jsonlog_cpu_usage 45.200
jsonlog_memory_usage 512.000
jsonlog_response_time_ms 123.500
jsonlog_user_count 42.000
```

**HTTP Status Codes**:
- `200 OK`: Success
- `500 Internal Server Error`: Server error
- `503 Service Unavailable`: Server not ready

---

### GET /status (Future Enhancement)

Returns server status and statistics.

**URL**: `/status`  
**Method**: `GET`  
**Content-Type**: `application/json`

**Example Response**:
```json
{
  "status": "healthy",
  "uptime_seconds": 3600,
  "metrics_count": 42,
  "total_logs_processed": 1234,
  "processing_rate_per_second": 10.5,
  "memory_usage_mb": 64,
  "last_log_timestamp": "2025-01-01T12:00:00Z"
}
```

---

### POST /logs (Future Enhancement)

Accept JSON logs via HTTP POST for batch processing.

**URL**: `/logs`  
**Method**: `POST`  
**Content-Type**: `application/json` or `application/x-ndjson`

**Request Body** (Single log):
```json
{"response_time": 123, "status_code": 200}
```

**Request Body** (Batch - NDJSON):
```
{"response_time": 123, "status_code": 200}
{"response_time": 156, "status_code": 404}
{"response_time": 89, "status_code": 200}
```

**Response**:
```json
{
  "processed": 3,
  "failed": 0,
  "metrics_extracted": 6
}
```

---

## Input JSON Format Specification

### General Requirements

- **Valid JSON**: Must be well-formed JSON according to RFC 7159
- **Encoding**: UTF-8 encoding required
- **Size Limit**: Maximum 1MB per JSON log entry
- **Line Format**: One JSON object per line (NDJSON format for streaming)

### Supported Data Types

| JSON Type | Processed | Notes |
|-----------|-----------|-------|
| `number` | ✅ Yes | Converted to double precision |
| `string` | ❌ No | Ignored during metric extraction |
| `boolean` | ❌ No | Ignored during metric extraction |
| `null` | ❌ No | Ignored during metric extraction |
| `object` | 🔄 Recursive | Processed recursively for nested numbers |
| `array` | 🔄 Partial | Only numeric elements extracted |

### Numeric Value Processing

**Integer Values**:
```json
{"count": 42, "user_id": 12345}
```
→ `jsonlog_count 42.000`, `jsonlog_user_id 12345.000`

**Floating Point Values**:
```json
{"ratio": 3.14159, "percentage": 85.5}
```
→ `jsonlog_ratio 3.142`, `jsonlog_percentage 85.500`

**Scientific Notation**:
```json
{"large_number": 1e6, "small_number": 1.5e-3}
```
→ `jsonlog_large_number 1000000.000`, `jsonlog_small_number 0.002`

**Edge Cases**:
```json
{"zero": 0, "negative": -123.45, "infinity": "Infinity"}
```
→ `jsonlog_zero 0.000`, `jsonlog_negative -123.450` (Infinity ignored)

### Nested Object Processing

**Example Input**:
```json
{
  "service": "user-api",
  "metrics": {
    "performance": {
      "cpu": 45.2,
      "memory": 512
    },
    "counters": {
      "requests": 1234,
      "errors": 5
    }
  },
  "metadata": {
    "version": "1.2.3",
    "uptime": 3600
  }
}
```

**Extracted Metrics**:
```
jsonlog_metrics_performance_cpu 45.200
jsonlog_metrics_performance_memory 512.000
jsonlog_metrics_counters_requests 1234.000
jsonlog_metrics_counters_errors 5.000
jsonlog_metadata_uptime 3600.000
```

### Array Processing

**Numeric Arrays**:
```json
{"response_times": [100, 150, 200], "scores": [95.5, 87.2]}
```
→
```
jsonlog_response_times_0 100.000
jsonlog_response_times_1 150.000
jsonlog_response_times_2 200.000
jsonlog_scores_0 95.500
jsonlog_scores_1 87.200
```

**Mixed Arrays**:
```json
{"mixed": [1, "string", 2.5, true, {"nested": 10}]}
```
→
```
jsonlog_mixed_0 1.000
jsonlog_mixed_2 2.500
jsonlog_mixed_4_nested 10.000
```

**Object Arrays**:
```json
{
  "users": [
    {"id": 1, "score": 95.5},
    {"id": 2, "score": 87.2}
  ]
}
```
→
```
jsonlog_users_0_id 1.000
jsonlog_users_0_score 95.500
jsonlog_users_1_id 2.000
jsonlog_users_1_score 87.200
```

## Metric Naming Conventions

### Naming Rules

1. **Prefix**: All metrics start with `jsonlog_`
2. **Path Construction**: JSON field paths become metric suffixes
3. **Separator**: Dots (`.`) become underscores (`_`)
4. **Array Indices**: Brackets (`[0]`) become underscore-number (`_0`)
5. **Special Characters**: Non-alphanumeric chars become underscores
6. **Validation**: Final names must match `[a-zA-Z_:][a-zA-Z0-9_:]*`

### Naming Examples

| JSON Path | Metric Name |
|-----------|-------------|
| `latency` | `jsonlog_latency` |
| `memory.usage` | `jsonlog_memory_usage` |
| `values[0]` | `jsonlog_values_0` |
| `user-count` | `jsonlog_user_count` |
| `special@chars!` | `jsonlog_special_chars` |
| `123numeric` | `metric_jsonlog_123numeric` |
| `nested.array[1].value` | `jsonlog_nested_array_1_value` |

### Reserved Names

The following metric names are reserved and will be prefixed with `reserved_`:

- `up`, `job`, `instance` (Prometheus reserved)
- `jsonmetrics_*` (Internal service metrics)

## Prometheus Integration

### Exposition Format Compliance

The service produces metrics in [Prometheus exposition format](https://prometheus.io/docs/instrumenting/exposition_formats/):

```
# HELP metric_name Description of the metric
# TYPE metric_name gauge
metric_name{label="value"} 123.456 1609459200000
```

**Current Implementation**:
- Only gauge metrics (latest value)
- No labels (future enhancement)
- No timestamps (Prometheus adds scrape time)
- No HELP/TYPE comments (future enhancement)

### Metric Types

**Currently Supported**:
- **Gauge**: Latest value (all numeric fields become gauges)

**Future Enhancements**:
- **Counter**: Monotonically increasing values
- **Histogram**: Distribution of values
- **Summary**: Quantiles and total count

### Labels (Future Enhancement)

Support for metric labels based on JSON structure:

```json
{
  "response_time": 123,
  "labels": {
    "service": "user-api",
    "environment": "production",
    "region": "us-west-2"
  }
}
```

Would produce:
```
jsonlog_response_time{service="user-api",environment="production",region="us-west-2"} 123.000
```

## Error Handling

### JSON Parsing Errors

**Malformed JSON**:
```bash
# Input: {"invalid": json}
# Result: Error logged, line skipped, processing continues
```

**Error Response** (if via HTTP POST):
```json
{
  "error": "JSON parse error",
  "message": "Unexpected token at position 12",
  "line": 42,
  "processed": 41,
  "failed": 1
}
```

### Server Errors

**500 Internal Server Error**:
```json
{
  "error": "Internal server error",
  "message": "Failed to retrieve metrics from store",
  "timestamp": "2025-01-01T12:00:00Z"
}
```

**503 Service Unavailable**:
```json
{
  "error": "Service unavailable",
  "message": "Server is starting up",
  "retry_after": 5
}
```

## Performance Characteristics

### Response Times

| Endpoint | Typical Response Time | Notes |
|----------|----------------------|-------|
| `/metrics` | < 10ms | For < 1000 metrics |
| `/metrics` | < 100ms | For < 10000 metrics |
| `/status` | < 5ms | Lightweight endpoint |

### Throughput

| Operation | Rate | Conditions |
|-----------|------|------------|
| Log Ingestion | 1000-5000 logs/sec | Single thread, simple JSON |
| HTTP Requests | 500-1000 req/sec | `/metrics` endpoint |
| Memory Usage | ~64 bytes/metric | Steady state |

### Limits

| Resource | Limit | Configurable |
|----------|-------|--------------|
| Max JSON size | 1MB | Yes |
| Max metrics count | 100,000 | Yes (memory limited) |
| Max concurrent connections | 1000 | Yes |
| Max request rate | 10,000/sec | Yes |

## Client Libraries (Future Enhancement)

### Python Client

```python
import requests
import json

class JsonMetricsClient:
    def __init__(self, base_url="http://localhost:8080"):
        self.base_url = base_url
    
    def get_metrics(self):
        response = requests.get(f"{self.base_url}/metrics")
        return response.text
    
    def send_log(self, log_data):
        response = requests.post(
            f"{self.base_url}/logs",
            json=log_data,
            headers={"Content-Type": "application/json"}
        )
        return response.json()
```

### Go Client

```go
package jsonmetrics

import (
    "bytes"
    "encoding/json"
    "net/http"
)

type Client struct {
    BaseURL string
    client  *http.Client
}

func (c *Client) GetMetrics() (string, error) {
    resp, err := c.client.Get(c.BaseURL + "/metrics")
    if err != nil {
        return "", err
    }
    defer resp.Body.Close()
    
    // Read response body
    // Return metrics text
}

func (c *Client) SendLog(logData map[string]interface{}) error {
    jsonData, _ := json.Marshal(logData)
    resp, err := c.client.Post(
        c.BaseURL+"/logs",
        "application/json",
        bytes.NewBuffer(jsonData),
    )
    return err
}
```

## Versioning

### API Version Header

```bash
curl -H "Accept: application/vnd.jsonmetrics.v1+json" http://localhost:8080/metrics
```

### Version Information

```bash
curl http://localhost:8080/version
```

Response:
```json
{
  "version": "1.0.0",
  "api_version": "v1",
  "build_date": "2025-01-01T00:00:00Z",
  "git_commit": "abc123def456",
  "go_version": "1.21.0"
}
```