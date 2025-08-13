#pragma once

#include <string>
#include <memory>
#include <functional>
#include "metric_store.hpp"

namespace jsonmetrics {

/**
 * @brief Lightweight HTTP server for Prometheus metrics endpoint
 * 
 * This class provides a simple HTTP server that exposes a GET /metrics endpoint
 * on localhost:port. Returns Prometheus exposition format from MetricStore.
 * Uses cpp-httplib for simplicity and ease of integration.
 */
class Server {
public:
    /**
     * @brief Constructor
     * @param metricStore Shared pointer to the metric store
     * @param port Port to bind the server (default: 8080)
     * @param host Host to bind the server (default: "localhost")
     */
    explicit Server(std::shared_ptr<MetricStore> metricStore, 
                   int port = 8080, 
                   const std::string& host = "localhost");

    /**
     * @brief Destructor - stops the server if running
     */
    ~Server();

    // Non-copyable, non-movable
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;
    Server(Server&&) = delete;
    Server& operator=(Server&&) = delete;

    /**
     * @brief Start the HTTP server (blocking call)
     * @return true if server started successfully, false otherwise
     */
    bool start();

    /**
     * @brief Start the HTTP server in a separate thread (non-blocking)
     * @return true if server started successfully, false otherwise
     */
    bool startAsync();

    /**
     * @brief Stop the HTTP server
     */
    void stop();

    /**
     * @brief Check if server is running
     * @return true if server is running, false otherwise
     */
    bool isRunning() const;

    /**
     * @brief Get the server URL
     * @return Complete URL (e.g., "http://localhost:8080")
     */
    std::string getUrl() const;

    /**
     * @brief Get the metrics endpoint URL
     * @return Complete metrics URL (e.g., "http://localhost:8080/metrics")
     */
    std::string getMetricsUrl() const;

private:
    std::shared_ptr<MetricStore> metricStore_;
    std::string host_;
    int port_;
    bool running_;
    
    // Implementation details hidden (pimpl pattern for httplib dependency)
    class Impl;
    std::unique_ptr<Impl> impl_;

    /**
     * @brief Handle GET /metrics endpoint
     * @return HTTP response with Prometheus exposition format
     */
    std::string handleMetricsRequest();
};

} // namespace jsonmetrics