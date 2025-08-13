#include "../include/jsonmetrics/parser.hpp"
#include <stdexcept>
#include <regex>
#include <sstream>

namespace jsonmetrics {

std::map<std::string, double> Parser::parseJsonString(const std::string& jsonString) {
    try {
        nlohmann::json jsonObj = nlohmann::json::parse(jsonString);
        return parseJsonObject(jsonObj);
    } catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error("Failed to parse JSON: " + std::string(e.what()));
    }
}

std::map<std::string, double> Parser::parseJsonObject(const nlohmann::json& jsonObj) {
    std::map<std::string, double> metrics;
    extractMetrics(jsonObj, "", metrics);
    return metrics;
}

void Parser::extractMetrics(const nlohmann::json& jsonObj, 
                           const std::string& prefix, 
                           std::map<std::string, double>& metrics) {
    for (auto it = jsonObj.begin(); it != jsonObj.end(); ++it) {
        std::string currentPath = prefix.empty() ? it.key() : prefix + "." + it.key();
        
        if (it.value().is_number()) {
            // Extract numeric values (int, float, double)
            double value = it.value().get<double>();
            std::string metricName = sanitizeMetricName(currentPath);
            metrics[metricName] = value;
        } else if (it.value().is_object()) {
            // Recursively process nested objects
            extractMetrics(it.value(), currentPath, metrics);
        } else if (it.value().is_array()) {
            // Process arrays - extract numeric elements with index
            for (size_t i = 0; i < it.value().size(); ++i) {
                if (it.value()[i].is_number()) {
                    std::string arrayPath = currentPath + "[" + std::to_string(i) + "]";
                    double value = it.value()[i].get<double>();
                    std::string metricName = sanitizeMetricName(arrayPath);
                    metrics[metricName] = value;
                } else if (it.value()[i].is_object()) {
                    std::string arrayPath = currentPath + "[" + std::to_string(i) + "]";
                    extractMetrics(it.value()[i], arrayPath, metrics);
                }
            }
        }
        // Skip non-numeric, non-object, non-array values (strings, booleans, null)
    }
}

std::string Parser::sanitizeMetricName(const std::string& fieldPath) {
    std::string result = "jsonlog_" + fieldPath;
    
    // Replace dots with underscores
    std::regex dotPattern(R"(\.)");
    result = std::regex_replace(result, dotPattern, "_");
    
    // Replace array brackets with underscores
    std::regex bracketPattern(R"(\[|\])");
    result = std::regex_replace(result, bracketPattern, "_");
    
    // Replace any remaining special characters with underscores
    std::regex specialChars(R"([^a-zA-Z0-9_])");
    result = std::regex_replace(result, specialChars, "_");
    
    // Remove consecutive underscores
    std::regex multiUnderscore(R"(_+)");
    result = std::regex_replace(result, multiUnderscore, "_");
    
    // Remove trailing underscores
    while (!result.empty() && result.back() == '_') {
        result.pop_back();
    }
    
    // Ensure it starts with a letter or underscore (Prometheus requirement)
    if (!result.empty() && std::isdigit(result[0])) {
        result = "metric_" + result;
    }
    
    return result;
}

} // namespace jsonmetrics