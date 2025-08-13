#include "../include/jsonmetrics/metric_store.hpp"
#include <algorithm>

namespace jsonmetrics {

void MetricStore::updateMetric(const std::string& name, double value) {
    std::lock_guard<std::mutex> lock(mutex_);
    metrics_[name] = value;
}

void MetricStore::incrementMetric(const std::string& name, double delta) {
    std::lock_guard<std::mutex> lock(mutex_);
    metrics_[name] += delta;  // If key doesn't exist, it's initialized to 0.0
}

double MetricStore::getMetric(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = metrics_.find(name);
    return (it != metrics_.end()) ? it->second : 0.0;
}

std::unordered_map<std::string, double> MetricStore::getAllMetrics() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return metrics_;  // Return a copy for thread safety
}

void MetricStore::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    metrics_.clear();
}

size_t MetricStore::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return metrics_.size();
}

} // namespace jsonmetrics