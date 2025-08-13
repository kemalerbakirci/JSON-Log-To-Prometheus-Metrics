#include "../include/jsonmetrics/exporter.hpp"
#include <sstream>
#include <iomanip>
#include <regex>
#include <algorithm>

namespace jsonmetrics {

// Static member initialization
int Exporter::precision_ = 3;

std::string Exporter::formatMetrics(const std::unordered_map<std::string, double>& metrics) {
    if (metrics.empty()) {
        return "";
    }
    
    std::stringstream ss;
    
    // Sort metrics by name for consistent output
    std::vector<std::pair<std::string, double>> sortedMetrics(metrics.begin(), metrics.end());
    std::sort(sortedMetrics.begin(), sortedMetrics.end());
    
    for (const auto& metric : sortedMetrics) {
        ss << formatMetricLine(metric.first, metric.second) << "\n";
    }
    
    return ss.str();
}

std::string Exporter::formatMetricLine(const std::string& name, double value) {
    std::stringstream ss;
    std::string sanitizedName = sanitizeMetricName(name);
    
    ss << sanitizedName << " " << std::fixed << std::setprecision(precision_) << value;
    
    return ss.str();
}

void Exporter::setPrecision(int precision) {
    precision_ = std::max(0, precision);  // Ensure non-negative precision
}

std::string Exporter::sanitizeMetricName(const std::string& name) {
    std::string result = name;
    
    // Prometheus metric names must match [a-zA-Z_:][a-zA-Z0-9_:]*
    // Replace any invalid characters with underscores
    std::regex invalidChars(R"([^a-zA-Z0-9_:])");
    result = std::regex_replace(result, invalidChars, "_");
    
    // Remove consecutive underscores
    std::regex multiUnderscore(R"(_+)");
    result = std::regex_replace(result, multiUnderscore, "_");
    
    // Remove leading/trailing underscores
    while (!result.empty() && result.front() == '_') {
        result.erase(0, 1);
    }
    while (!result.empty() && result.back() == '_') {
        result.pop_back();
    }
    
    // Ensure it starts with a letter or underscore
    if (!result.empty() && std::isdigit(result[0])) {
        result = "metric_" + result;
    }
    
    // If result is empty or invalid, provide a default
    if (result.empty()) {
        result = "invalid_metric";
    }
    
    return result;
}

} // namespace jsonmetrics