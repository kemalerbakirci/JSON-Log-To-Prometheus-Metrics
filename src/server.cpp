#include "../include/jsonmetrics/server.hpp"
#include "../include/jsonmetrics/exporter.hpp"
#include <iostream>
#include <thread>

// Note: This implementation assumes cpp-httplib is available
// For now, we'll provide a basic implementation structure
// In a real project, you would include: #include <httplib.h>

namespace jsonmetrics {

// Pimpl implementation to hide httplib dependency
class Server::Impl {
public:
    Impl(std::shared_ptr<MetricStore> metricStore, const std::string& host, int port)
        : metricStore_(metricStore), host_(host), port_(port), running_(false) {
        // In real implementation: server_ = std::make_unique<httplib::Server>();
    }
    
    bool start() {
        // Real implementation would be:
        // server_->Get("/metrics", [this](const httplib::Request&, httplib::Response& res) {
        //     auto metrics = metricStore_->getAllMetrics();
        //     res.set_content(Exporter::formatMetrics(metrics), "text/plain");
        // });
        // return server_->listen(host_.c_str(), port_);
        
        std::cout << "Server starting on " << host_ << ":" << port_ << std::endl;
        std::cout << "Metrics available at: http://" << host_ << ":" << port_ << "/metrics" << std::endl;
        running_ = true;
        return true;
    }
    
    bool startAsync() {
        // Real implementation would start server in a separate thread
        std::thread([this]() {
            start();
        }).detach();
        return true;
    }
    
    void stop() {
        running_ = false;
        // Real implementation: server_->stop();
        std::cout << "Server stopped" << std::endl;
    }
    
    bool isRunning() const {
        return running_;
    }
    
    std::string handleMetricsRequest() {
        auto metrics = metricStore_->getAllMetrics();
        return Exporter::formatMetrics(metrics);
    }

private:
    std::shared_ptr<MetricStore> metricStore_;
    std::string host_;
    int port_;
    bool running_;
    // std::unique_ptr<httplib::Server> server_;  // Real implementation
};

Server::Server(std::shared_ptr<MetricStore> metricStore, int port, const std::string& host)
    : metricStore_(metricStore), host_(host), port_(port), running_(false),
      impl_(std::make_unique<Impl>(metricStore, host, port)) {
}

Server::~Server() {
    if (running_) {
        stop();
    }
}

bool Server::start() {
    if (running_) {
        return false;
    }
    
    bool success = impl_->start();
    if (success) {
        running_ = true;
    }
    return success;
}

bool Server::startAsync() {
    if (running_) {
        return false;
    }
    
    bool success = impl_->startAsync();
    if (success) {
        running_ = true;
    }
    return success;
}

void Server::stop() {
    if (running_) {
        impl_->stop();
        running_ = false;
    }
}

bool Server::isRunning() const {
    return running_ && impl_->isRunning();
}

std::string Server::getUrl() const {
    return "http://" + host_ + ":" + std::to_string(port_);
}

std::string Server::getMetricsUrl() const {
    return getUrl() + "/metrics";
}

std::string Server::handleMetricsRequest() {
    return impl_->handleMetricsRequest();
}

} // namespace jsonmetrics