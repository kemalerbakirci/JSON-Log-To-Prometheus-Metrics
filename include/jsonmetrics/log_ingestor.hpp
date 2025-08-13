#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include "metric_store.hpp"

namespace jsonmetrics {

/**
 * @brief JSON log ingestor that processes logs and updates metrics
 * 
 * This class receives JSON logs as strings, parses them to extract metrics,
 * and updates the MetricStore with new values. Supports both single log
 * processing and batch ingestion with graceful error handling.
 */
class LogIngestor {
public:
    /**
     * @brief Constructor
     * @param metricStore Shared pointer to the metric store to update
     */
    explicit LogIngestor(std::shared_ptr<MetricStore> metricStore);

    /**
     * @brief Destructor
     */
    ~LogIngestor() = default;

    // Copyable and movable
    LogIngestor(const LogIngestor&) = default;
    LogIngestor& operator=(const LogIngestor&) = default;
    LogIngestor(LogIngestor&&) = default;
    LogIngestor& operator=(LogIngestor&&) = default;

    /**
     * @brief Ingest a single JSON log line
     * @param jsonLine JSON string to parse and ingest
     * @return true if successfully processed, false if malformed JSON
     */
    bool ingestLog(const std::string& jsonLine);

    /**
     * @brief Ingest multiple JSON log lines in batch
     * @param jsonLines Vector of JSON strings to process
     * @return Number of successfully processed lines
     */
    size_t ingestLogBatch(const std::vector<std::string>& jsonLines);

    /**
     * @brief Set error callback for malformed JSON handling
     * @param callback Function to call when JSON parsing fails
     */
    void setErrorCallback(std::function<void(const std::string& error, const std::string& jsonLine)> callback);

    /**
     * @brief Set success callback for successful ingestion
     * @param callback Function to call when metrics are successfully extracted
     */
    void setSuccessCallback(std::function<void(size_t metricsExtracted)> callback);

    /**
     * @brief Get statistics about ingestion performance
     * @return Pair of (successful_ingestions, failed_ingestions)
     */
    std::pair<size_t, size_t> getStats() const;

    /**
     * @brief Reset ingestion statistics
     */
    void resetStats();

    /**
     * @brief Enable or disable strict mode (throw on malformed JSON)
     * @param strict If true, throws exceptions on malformed JSON
     */
    void setStrictMode(bool strict);

private:
    std::shared_ptr<MetricStore> metricStore_;
    std::function<void(const std::string&, const std::string&)> errorCallback_;
    std::function<void(size_t)> successCallback_;
    
    // Statistics
    mutable size_t successfulIngestions_;
    mutable size_t failedIngestions_;
    
    bool strictMode_;

    /**
     * @brief Process a single JSON line and extract metrics
     * @param jsonLine The JSON string to process
     * @return Number of metrics extracted, or 0 if failed
     */
    size_t processJsonLine(const std::string& jsonLine);

    /**
     * @brief Handle ingestion error
     * @param error Error message
     * @param jsonLine The problematic JSON line
     */
    void handleError(const std::string& error, const std::string& jsonLine);
};

} // namespace jsonmetrics