#include <catch2/catch_test_macros.hpp>
#include "../include/jsonmetrics/exporter.hpp"
#include <sstream>
#include <unordered_map>

using namespace jsonmetrics;

TEST_CASE("Exporter formats single metric correctly", "[exporter]") {
    std::unordered_map<std::string, double> metrics;
    metrics["test_metric"] = 42.5;
    
    std::string result = Exporter::formatMetrics(metrics);
    
    REQUIRE(result == "test_metric 42.500\n");
}

TEST_CASE("Exporter formats multiple metrics", "[exporter]") {
    std::unordered_map<std::string, double> metrics;
    metrics["metric_a"] = 10.0;
    metrics["metric_b"] = 20.5;
    
    std::string result = Exporter::formatMetrics(metrics);
    
    // Should be sorted alphabetically
    std::string expected = "metric_a 10.000\nmetric_b 20.500\n";
    REQUIRE(result == expected);
}

TEST_CASE("Exporter handles empty metrics map", "[exporter]") {
    std::unordered_map<std::string, double> metrics;
    
    std::string result = Exporter::formatMetrics(metrics);
    
    REQUIRE(result.empty());
}

TEST_CASE("Exporter formats metric line correctly", "[exporter]") {
    std::string line = Exporter::formatMetricLine("test_metric", 123.456);
    
    REQUIRE(line == "test_metric 123.456");
}

TEST_CASE("Exporter handles various numeric values", "[exporter]") {
    std::unordered_map<std::string, double> metrics;
    metrics["integer_metric"] = 42.0;
    metrics["float_metric"] = 3.14159;
    metrics["zero_metric"] = 0.0;
    metrics["negative_metric"] = -15.5;
    
    std::string result = Exporter::formatMetrics(metrics);
    
    REQUIRE(result.find("float_metric 3.142") != std::string::npos);
    REQUIRE(result.find("integer_metric 42.000") != std::string::npos);
    REQUIRE(result.find("negative_metric -15.500") != std::string::npos);
    REQUIRE(result.find("zero_metric 0.000") != std::string::npos);
}

TEST_CASE("Exporter sanitizes metric names", "[exporter]") {
    std::unordered_map<std::string, double> metrics;
    metrics["metric-with-dashes"] = 1.0;
    metrics["metric with spaces"] = 2.0;
    metrics["metric@with!special#chars"] = 3.0;
    
    std::string result = Exporter::formatMetrics(metrics);
    
    REQUIRE(result.find("metric_with_dashes") != std::string::npos);
    REQUIRE(result.find("metric_with_spaces") != std::string::npos);
    REQUIRE(result.find("metric_with_special_chars") != std::string::npos);
}

TEST_CASE("Exporter precision can be configured", "[exporter]") {
    std::unordered_map<std::string, double> metrics;
    metrics["pi"] = 3.14159265359;
    
    // Test default precision (3)
    std::string result1 = Exporter::formatMetrics(metrics);
    REQUIRE(result1 == "pi 3.142\n");
    
    // Test custom precision
    Exporter::setPrecision(5);
    std::string result2 = Exporter::formatMetrics(metrics);
    REQUIRE(result2 == "pi 3.14159\n");
    
    // Test zero precision
    Exporter::setPrecision(0);
    std::string result3 = Exporter::formatMetrics(metrics);
    REQUIRE(result3 == "pi 3\n");
    
    // Reset to default
    Exporter::setPrecision(3);
}

TEST_CASE("Exporter handles invalid metric names gracefully", "[exporter]") {
    std::unordered_map<std::string, double> metrics;
    metrics[""] = 1.0;  // Empty name
    metrics["123numeric"] = 2.0;  // Starts with number
    
    std::string result = Exporter::formatMetrics(metrics);
    
    REQUIRE(result.find("invalid_metric") != std::string::npos);
    REQUIRE(result.find("metric_123numeric") != std::string::npos);
}

TEST_CASE("Exporter produces consistent sorted output", "[exporter]") {
    std::unordered_map<std::string, double> metrics;
    metrics["z_metric"] = 1.0;
    metrics["a_metric"] = 2.0;
    metrics["m_metric"] = 3.0;
    
    std::string result = Exporter::formatMetrics(metrics);
    
    // Should be sorted alphabetically
    std::string expected = "a_metric 2.000\nm_metric 3.000\nz_metric 1.000\n";
    REQUIRE(result == expected);
}

TEST_CASE("Exporter handles large numbers correctly", "[exporter]") {
    std::unordered_map<std::string, double> metrics;
    metrics["large_number"] = 1e12;
    metrics["small_number"] = 1e-6;
    
    std::string result = Exporter::formatMetrics(metrics);
    
    REQUIRE(result.find("large_number 1000000000000.000") != std::string::npos);
    REQUIRE(result.find("small_number 0.000") != std::string::npos);
}