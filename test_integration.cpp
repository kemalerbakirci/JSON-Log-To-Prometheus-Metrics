#include <iostream>
#include "../include/jsonmetrics/parser.hpp"
#include "../include/jsonmetrics/metric_store.hpp"
#include "../include/jsonmetrics/exporter.hpp"
#include "../include/jsonmetrics/log_ingestor.hpp"

int main() {
    // Create metric store
    auto metricStore = std::make_shared<jsonmetrics::MetricStore>();
    
    // Create log ingestor
    jsonmetrics::LogIngestor ingestor(metricStore);
    
    // Test JSON logs
    std::vector<std::string> testLogs = {
        R"({"latency_ms": 123.5, "user_count": 42})",
        R"({"memory": {"usage": 85.5, "available": 1024}})",
        R"({"response_times": [100, 150, 200], "status_codes": [200, 404, 200]})",
        R"({"service": "api", "cpu": 45.2, "errors": 3})"
    };
    
    std::cout << "=== Processing JSON Logs ===" << std::endl;
    
    // Process each log
    for (size_t i = 0; i < testLogs.size(); ++i) {
        std::cout << "Processing log " << (i+1) << ": " << testLogs[i] << std::endl;
        bool success = ingestor.ingestLog(testLogs[i]);
        std::cout << "Result: " << (success ? "SUCCESS" : "FAILED") << std::endl;
        std::cout << "Current metric count: " << metricStore->size() << std::endl;
        std::cout << std::endl;
    }
    
    std::cout << "=== Final Metrics (Prometheus Format) ===" << std::endl;
    auto allMetrics = metricStore->getAllMetrics();
    std::string prometheusOutput = jsonmetrics::Exporter::formatMetrics(allMetrics);
    std::cout << prometheusOutput << std::endl;
    
    std::cout << "=== Statistics ===" << std::endl;
    auto stats = ingestor.getStats();
    std::cout << "Total successful: " << stats.first << std::endl;
    std::cout << "Total failed: " << stats.second << std::endl;
    std::cout << "Total metrics: " << metricStore->size() << std::endl;
    
    return 0;
}
