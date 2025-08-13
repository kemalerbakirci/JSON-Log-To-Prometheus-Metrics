#pragma once

#include <string>
#include <map>
#include <unordered_map>
#include <nlohmann/json.hpp>

namespace jsonmetrics {

/**
 * @brief JSON log parser that extracts numeric metrics from JSON strings
 * 
 * This class parses JSON logs and extracts all numeric fields (int, float, double)
 * from both top-level and nested fields. Field paths are converted into 
 * Prometheus-friendly metric names.
 * 
 * Example: 
 * - latency_ms → jsonlog_latency_ms
 * - memory.usage → jsonlog_memory_usage
 */
class Parser {
public:
    /**
     * @brief Parse a JSON string and extract numeric metrics
     * @param jsonString The JSON string to parse
     * @return std::map<std::string, double> mapping metric name to value
     * @throws std::runtime_error if JSON is malformed
     */
    static std::map<std::string, double> parseJsonString(const std::string& jsonString);
    
    /**
     * @brief Parse a nlohmann::json object and extract numeric metrics
     * @param jsonObj The JSON object to parse
     * @return std::map<std::string, double> mapping metric name to value
     */
    static std::map<std::string, double> parseJsonObject(const nlohmann::json& jsonObj);

private:
    /**
     * @brief Recursively extract numeric values from JSON object
     * @param jsonObj The JSON object to traverse
     * @param prefix Current field path prefix
     * @param metrics Output map to populate
     */
    static void extractMetrics(const nlohmann::json& jsonObj, 
                              const std::string& prefix, 
                              std::map<std::string, double>& metrics);
    
    /**
     * @brief Convert field path to Prometheus-friendly metric name
     * @param fieldPath The original field path (e.g., "memory.usage")
     * @return Prometheus-safe metric name (e.g., "jsonlog_memory_usage")
     */
    static std::string sanitizeMetricName(const std::string& fieldPath);
};

} // namespace jsonmetrics