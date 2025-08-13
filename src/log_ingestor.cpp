#include "../include/jsonmetrics/log_ingestor.hpp"
#include "../include/jsonmetrics/parser.hpp"
#include <iostream>

namespace jsonmetrics {

LogIngestor::LogIngestor(std::shared_ptr<MetricStore> metricStore)
    : metricStore_(metricStore), successfulIngestions_(0), failedIngestions_(0), strictMode_(false) {
}

bool LogIngestor::ingestLog(const std::string& jsonLine) {
    try {
        size_t metricsExtracted = processJsonLine(jsonLine);
        if (metricsExtracted > 0) {
            ++successfulIngestions_;
            if (successCallback_) {
                successCallback_(metricsExtracted);
            }
            return true;
        } else {
            ++failedIngestions_;
            handleError("No metrics extracted from JSON", jsonLine);
            return false;
        }
    } catch (const std::exception& e) {
        ++failedIngestions_;
        handleError(e.what(), jsonLine);
        if (strictMode_) {
            throw;
        }
        return false;
    }
}

size_t LogIngestor::ingestLogBatch(const std::vector<std::string>& jsonLines) {
    size_t successCount = 0;
    
    for (const auto& jsonLine : jsonLines) {
        if (ingestLog(jsonLine)) {
            ++successCount;
        }
    }
    
    return successCount;
}

void LogIngestor::setErrorCallback(std::function<void(const std::string&, const std::string&)> callback) {
    errorCallback_ = std::move(callback);
}

void LogIngestor::setSuccessCallback(std::function<void(size_t)> callback) {
    successCallback_ = std::move(callback);
}

std::pair<size_t, size_t> LogIngestor::getStats() const {
    return {successfulIngestions_, failedIngestions_};
}

void LogIngestor::resetStats() {
    successfulIngestions_ = 0;
    failedIngestions_ = 0;
}

void LogIngestor::setStrictMode(bool strict) {
    strictMode_ = strict;
}

size_t LogIngestor::processJsonLine(const std::string& jsonLine) {
    if (jsonLine.empty() || jsonLine.find_first_not_of(" \t\n\r") == std::string::npos) {
        return 0;  // Skip empty lines
    }
    
    // Parse JSON and extract metrics
    auto metrics = Parser::parseJsonString(jsonLine);
    
    // Update metric store with extracted metrics
    for (const auto& metric : metrics) {
        metricStore_->updateMetric(metric.first, metric.second);
    }
    
    return metrics.size();
}

void LogIngestor::handleError(const std::string& error, const std::string& jsonLine) {
    if (errorCallback_) {
        errorCallback_(error, jsonLine);
    } else {
        // Default error handling - log to stderr
        std::cerr << "JSON ingestion error: " << error << std::endl;
        std::cerr << "Problematic line: " << jsonLine << std::endl;
    }
}

} // namespace jsonmetrics