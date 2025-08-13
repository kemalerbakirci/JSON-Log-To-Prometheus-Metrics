#pragma once

#include <string>
#include <unordered_map>
#include <mutex>

namespace jsonmetrics {

/**
 * @brief Thread-safe metric storage for Prometheus metrics
 * 
 * This class stores metrics extracted from parsed logs in memory.
 * Supports updating latest values and incrementing counters.
 * Thread-safe implementation using std::mutex.
 */
class MetricStore {
public:
    MetricStore() = default;
    ~MetricStore() = default;

    // Non-copyable, non-movable for thread safety
    MetricStore(const MetricStore&) = delete;
    MetricStore& operator=(const MetricStore&) = delete;
    MetricStore(MetricStore&&) = delete;
    MetricStore& operator=(MetricStore&&) = delete;

    /**
     * @brief Update or set a metric value
     * @param name The metric name
     * @param value The new value to set
     */
    void updateMetric(const std::string& name, double value);

    /**
     * @brief Increment a metric by a delta value (for counters)
     * @param name The metric name
     * @param delta The value to add (default: 1.0)
     */
    void incrementMetric(const std::string& name, double delta = 1.0);

    /**
     * @brief Get the current value of a metric
     * @param name The metric name
     * @return The metric value, or 0.0 if not found
     */
    double getMetric(const std::string& name) const;

    /**
     * @brief Get all current metrics
     * @return Copy of all metrics as unordered_map
     */
    std::unordered_map<std::string, double> getAllMetrics() const;

    /**
     * @brief Clear all metrics
     */
    void clear();

    /**
     * @brief Get the number of stored metrics
     * @return Number of metrics
     */
    size_t size() const;

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, double> metrics_;
};

} // namespace jsonmetrics