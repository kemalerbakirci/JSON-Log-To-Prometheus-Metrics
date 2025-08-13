#include <catch2/catch_test_macros.hpp>
#include "../include/jsonmetrics/parser.hpp"
#include <stdexcept>

using namespace jsonmetrics;

TEST_CASE("Parser extracts simple numeric fields", "[parser]") {
    std::string json = R"({"latency_ms": 123.5, "user_count": 42})";
    
    auto metrics = Parser::parseJsonString(json);
    
    REQUIRE(metrics.size() == 2);
    REQUIRE(metrics["jsonlog_latency_ms"] == 123.5);
    REQUIRE(metrics["jsonlog_user_count"] == 42.0);
}

TEST_CASE("Parser handles nested JSON objects", "[parser]") {
    std::string json = R"({
        "memory": {
            "usage": 85.5,
            "available": 1024
        },
        "cpu": {
            "utilization": 67.2
        }
    })";
    
    auto metrics = Parser::parseJsonString(json);
    
    REQUIRE(metrics.size() == 3);
    REQUIRE(metrics["jsonlog_memory_usage"] == 85.5);
    REQUIRE(metrics["jsonlog_memory_available"] == 1024.0);
    REQUIRE(metrics["jsonlog_cpu_utilization"] == 67.2);
}

TEST_CASE("Parser skips non-numeric fields", "[parser]") {
    std::string json = R"({
        "message": "Hello World",
        "timestamp": "2025-01-01T00:00:00Z",
        "success": true,
        "count": 10,
        "ratio": 3.14
    })";
    
    auto metrics = Parser::parseJsonString(json);
    
    REQUIRE(metrics.size() == 2);
    REQUIRE(metrics["jsonlog_count"] == 10.0);
    REQUIRE(metrics["jsonlog_ratio"] == 3.14);
}

TEST_CASE("Parser handles arrays with numeric values", "[parser]") {
    std::string json = R"({
        "values": [1.0, 2.5, 3.7],
        "scores": [100, 95, 87]
    })";
    
    auto metrics = Parser::parseJsonString(json);
    
    REQUIRE(metrics.size() == 6);
    REQUIRE(metrics["jsonlog_values_0"] == 1.0);
    REQUIRE(metrics["jsonlog_values_1"] == 2.5);
    REQUIRE(metrics["jsonlog_values_2"] == 3.7);
    REQUIRE(metrics["jsonlog_scores_0"] == 100.0);
    REQUIRE(metrics["jsonlog_scores_1"] == 95.0);
    REQUIRE(metrics["jsonlog_scores_2"] == 87.0);
}

TEST_CASE("Parser sanitizes metric names correctly", "[parser]") {
    std::string json = R"({
        "special-chars!": 123,
        "dots.and.spaces ": 456,
        "123numeric": 789
    })";
    
    auto metrics = Parser::parseJsonString(json);
    
    REQUIRE(metrics.size() == 3);
    REQUIRE(metrics.count("jsonlog_special_chars") == 1);
    REQUIRE(metrics.count("jsonlog_dots_and_spaces") == 1);
    REQUIRE(metrics.count("jsonlog_123numeric") == 1);
}

TEST_CASE("Parser handles malformed JSON gracefully", "[parser]") {
    std::string invalidJson = R"({"invalid": json syntax})";
    
    REQUIRE_THROWS_AS(Parser::parseJsonString(invalidJson), std::runtime_error);
}

TEST_CASE("Parser handles empty JSON object", "[parser]") {
    std::string json = "{}";
    
    auto metrics = Parser::parseJsonString(json);
    
    REQUIRE(metrics.empty());
}

TEST_CASE("Parser handles deeply nested structures", "[parser]") {
    std::string json = R"({
        "level1": {
            "level2": {
                "level3": {
                    "deep_value": 999.9
                }
            }
        }
    })";
    
    auto metrics = Parser::parseJsonString(json);
    
    REQUIRE(metrics.size() == 1);
    REQUIRE(metrics["jsonlog_level1_level2_level3_deep_value"] == 999.9);
}

TEST_CASE("Parser handles mixed types in arrays", "[parser]") {
    std::string json = R"({
        "mixed_array": [1, "string", 2.5, true, {"nested": 10}]
    })";
    
    auto metrics = Parser::parseJsonString(json);
    
    REQUIRE(metrics.size() == 3);
    REQUIRE(metrics["jsonlog_mixed_array_0"] == 1.0);
    REQUIRE(metrics["jsonlog_mixed_array_2"] == 2.5);
    REQUIRE(metrics["jsonlog_mixed_array_4_nested"] == 10.0);
}