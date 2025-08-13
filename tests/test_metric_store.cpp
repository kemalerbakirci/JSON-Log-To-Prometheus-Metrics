#include <catch2/catch_test_macros.hpp>
#include "../include/jsonmetrics/metric_store.hpp"
#include <thread>
#include <vector>
#include <chrono>

using namespace jsonmetrics;

TEST_CASE("MetricStore updates and retrieves metrics", "[metric_store]") {
    MetricStore store;
    
    store.updateMetric("test_metric", 42.5);
    
    REQUIRE(store.getMetric("test_metric") == 42.5);
    REQUIRE(store.size() == 1);
}

TEST_CASE("MetricStore overwrites existing values", "[metric_store]") {
    MetricStore store;
    
    store.updateMetric("metric1", 10.0);
    store.updateMetric("metric1", 20.0);
    
    REQUIRE(store.getMetric("metric1") == 20.0);
    REQUIRE(store.size() == 1);
}

TEST_CASE("MetricStore increments counters correctly", "[metric_store]") {
    MetricStore store;
    
    // Increment non-existing metric (should start from 0)
    store.incrementMetric("counter", 5.0);
    REQUIRE(store.getMetric("counter") == 5.0);
    
    // Increment existing metric
    store.incrementMetric("counter", 3.0);
    REQUIRE(store.getMetric("counter") == 8.0);
    
    // Default increment by 1
    store.incrementMetric("counter");
    REQUIRE(store.getMetric("counter") == 9.0);
}

TEST_CASE("MetricStore returns zero for non-existing metrics", "[metric_store]") {
    MetricStore store;
    
    REQUIRE(store.getMetric("non_existing") == 0.0);
}

TEST_CASE("MetricStore getAllMetrics returns copy", "[metric_store]") {
    MetricStore store;
    
    store.updateMetric("metric1", 10.0);
    store.updateMetric("metric2", 20.0);
    
    auto metrics = store.getAllMetrics();
    
    REQUIRE(metrics.size() == 2);
    REQUIRE(metrics["metric1"] == 10.0);
    REQUIRE(metrics["metric2"] == 20.0);
    
    // Modify the returned map - shouldn't affect the store
    metrics["metric1"] = 999.0;
    REQUIRE(store.getMetric("metric1") == 10.0);
}

TEST_CASE("MetricStore clears all metrics", "[metric_store]") {
    MetricStore store;
    
    store.updateMetric("metric1", 10.0);
    store.updateMetric("metric2", 20.0);
    
    REQUIRE(store.size() == 2);
    
    store.clear();
    
    REQUIRE(store.size() == 0);
    REQUIRE(store.getMetric("metric1") == 0.0);
    REQUIRE(store.getMetric("metric2") == 0.0);
}

TEST_CASE("MetricStore is thread-safe", "[metric_store][threadsafe]") {
    MetricStore store;
    const int numThreads = 10;
    const int incrementsPerThread = 100;
    
    std::vector<std::thread> threads;
    
    // Launch multiple threads that increment the same metric
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([&store]() {
            for (int j = 0; j < incrementsPerThread; ++j) {
                store.incrementMetric("threadsafe_counter", 1.0);
            }
        });
    }
    
    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Check that all increments were properly counted
    double expectedValue = numThreads * incrementsPerThread;
    REQUIRE(store.getMetric("threadsafe_counter") == expectedValue);
}

TEST_CASE("MetricStore handles concurrent reads and writes", "[metric_store][threadsafe]") {
    MetricStore store;
    store.updateMetric("test_metric", 100.0);
    
    bool writerDone = false;
    std::vector<double> readValues;
    
    // Writer thread
    std::thread writer([&store, &writerDone]() {
        for (int i = 0; i < 50; ++i) {
            store.updateMetric("test_metric", i);
            std::this_thread::sleep_for(std::chrono::microseconds(1));
        }
        writerDone = true;
    });
    
    // Reader thread
    std::thread reader([&store, &writerDone, &readValues]() {
        while (!writerDone) {
            readValues.push_back(store.getMetric("test_metric"));
            std::this_thread::sleep_for(std::chrono::microseconds(1));
        }
    });
    
    writer.join();
    reader.join();
    
    // Should have read some values without crashing
    REQUIRE(!readValues.empty());
}