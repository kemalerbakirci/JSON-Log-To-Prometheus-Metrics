#pragma once

#include <string>
#include <unordered_map>

namespace jsonmetrics {

/**
 * @brief Prometheus exposition format exporter
 * 
 * This class formats metrics into Prometheus exposition text format.
 * Handles proper escaping and formatting according to Prometheus standards.
 */
class Exporter {
public:
    /**
     * @brief Format metrics into Prometheus exposition format
     * @param metrics Map of metric names to values
     * @return Prometheus-formatted string ready for /metrics endpoint
     * 
     * Example output:
     * jsonlog_latency_ms 123.5
     * jsonlog_user_count 42
     */
    static std::string formatMetrics(const std::unordered_map<std::string, double>& metrics);

    /**
     * @brief Format a single metric line
     * @param name The metric name
     * @param value The metric value
     * @return Single formatted line (without newline)
     */
    static std::string formatMetricLine(const std::string& name, double value);

    /**
     * @brief Set the floating point precision for metric values
     * @param precision Number of decimal places (default: 3)
     */
    static void setPrecision(int precision);

private:
    /**
     * @brief Sanitize metric name for Prometheus format
     * @param name The metric name to sanitize
     * @return Prometheus-safe metric name
     */
    static std::string sanitizeMetricName(const std::string& name);

    static int precision_;
};

} // namespace jsonmetrics