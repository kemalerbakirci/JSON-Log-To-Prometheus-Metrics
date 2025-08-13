#include <iostream>
#include <fstream>
#include <string>
#include <memory>
#include <thread>
#include <chrono>
#include <signal.h>
#include <getopt.h>

#include "jsonmetrics/log_ingestor.hpp"
#include "jsonmetrics/metric_store.hpp"
#include "jsonmetrics/server.hpp"
#include "jsonmetrics/exporter.hpp"

using namespace jsonmetrics;

// Global flag for graceful shutdown
volatile sig_atomic_t shutdown_requested = 0;

void signal_handler(int signal) {
    std::cout << "\nReceived signal " << signal << ", shutting down gracefully..." << std::endl;
    shutdown_requested = 1;
}

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]\n\n";
    std::cout << "Options:\n";
    std::cout << "  -p, --port PORT       HTTP server port (default: 8080)\n";
    std::cout << "  -h, --host HOST       HTTP server host (default: localhost)\n";
    std::cout << "  -i, --input FILE      Input file (default: stdin)\n";
    std::cout << "  -b, --batch-size N    Batch processing size (default: 100)\n";
    std::cout << "  -s, --strict          Strict JSON parsing mode\n";
    std::cout << "  -v, --verbose         Verbose output\n";
    std::cout << "  -o, --output          Output metrics and exit (no server)\n";
    std::cout << "  --help               Show this help message\n";
    std::cout << "  --version            Show version information\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << program_name << " --port 9090\n";
    std::cout << "  echo '{\"count\": 42}' | " << program_name << "\n";
    std::cout << "  " << program_name << " --input /var/log/app.log --output\n";
}

void print_version() {
    std::cout << "JSON Log to Prometheus Metrics v1.0.0\n";
    std::cout << "Build date: " << __DATE__ << " " << __TIME__ << "\n";
    std::cout << "C++ standard: " << __cplusplus << "\n";
}

struct Config {
    int port = 8080;
    std::string host = "localhost";
    std::string input_file = "";  // Empty means stdin
    int batch_size = 100;
    bool strict_mode = false;
    bool verbose = false;
    bool output_only = false;  // Output metrics and exit
};

Config parse_arguments(int argc, char* argv[]) {
    Config config;
    
    static struct option long_options[] = {
        {"port", required_argument, 0, 'p'},
        {"host", required_argument, 0, 'h'},
        {"input", required_argument, 0, 'i'},
        {"batch-size", required_argument, 0, 'b'},
        {"strict", no_argument, 0, 's'},
        {"verbose", no_argument, 0, 'v'},
        {"output", no_argument, 0, 'o'},
        {"help", no_argument, 0, 0},
        {"version", no_argument, 0, 0},
        {0, 0, 0, 0}
    };
    
    int option_index = 0;
    int c;
    
    while ((c = getopt_long(argc, argv, "p:h:i:b:svo", long_options, &option_index)) != -1) {
        switch (c) {
            case 'p':
                config.port = std::stoi(optarg);
                break;
            case 'h':
                config.host = optarg;
                break;
            case 'i':
                config.input_file = optarg;
                break;
            case 'b':
                config.batch_size = std::stoi(optarg);
                break;
            case 's':
                config.strict_mode = true;
                break;
            case 'v':
                config.verbose = true;
                break;
            case 'o':
                config.output_only = true;
                break;
            case 0:
                if (option_index == 7) {  // --help
                    print_usage(argv[0]);
                    exit(0);
                } else if (option_index == 8) {  // --version
                    print_version();
                    exit(0);
                }
                break;
            case '?':
                print_usage(argv[0]);
                exit(1);
                break;
        }
    }
    
    return config;
}

int main(int argc, char* argv[]) {
    // Parse command line arguments
    Config config = parse_arguments(argc, argv);
    
    // Set up signal handlers for graceful shutdown
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    try {
        // Create metric store
        auto metricStore = std::make_shared<MetricStore>();
        
        // Create log ingestor
        LogIngestor ingestor(metricStore);
        ingestor.setStrictMode(config.strict_mode);
        
        // Set up callbacks if verbose mode is enabled
        if (config.verbose) {
            ingestor.setSuccessCallback([](size_t metrics_count) {
                std::cout << "Extracted " << metrics_count << " metrics" << std::endl;
            });
            
            ingestor.setErrorCallback([](const std::string& error, const std::string& line) {
                std::cerr << "Error: " << error << std::endl;
                std::cerr << "Line: " << line.substr(0, 100) << (line.length() > 100 ? "..." : "") << std::endl;
            });
        }
        
        // Initialize server only if not in output-only mode
        std::unique_ptr<Server> server;
        if (!config.output_only) {
            server = std::make_unique<Server>(metricStore, config.port, config.host);
            if (config.verbose) {
                std::cout << "Starting HTTP server on " << config.host << ":" << config.port << std::endl;
            }
            
            if (!server->startAsync()) {
                std::cerr << "Failed to start HTTP server" << std::endl;
                return 1;
            }
            
            std::cout << "Server started successfully!" << std::endl;
            std::cout << "Metrics available at: " << server->getMetricsUrl() << std::endl;
        }
        
        if (config.verbose || config.output_only) {
            std::cout << "Processing JSON logs from " << (config.input_file.empty() ? "stdin" : config.input_file) << "..." << std::endl;
        } else {
            std::cout << "Waiting for JSON logs on " << (config.input_file.empty() ? "stdin" : config.input_file) << "..." << std::endl;
            std::cout << "Press Ctrl+C to stop" << std::endl;
        }
        
        // Processing loop
        std::string line;
        std::vector<std::string> batch;
        
        // Open input stream (file or stdin)
        std::ifstream file_stream;
        std::istream* input_stream = &std::cin;
        
        if (!config.input_file.empty()) {
            file_stream.open(config.input_file);
            if (!file_stream.is_open()) {
                throw std::runtime_error("Failed to open input file: " + config.input_file);
            }
            input_stream = &file_stream;
        }
        
        while (!shutdown_requested && std::getline(*input_stream, line)) {
            if (line.empty()) {
                continue;  // Skip empty lines
            }
            
            batch.push_back(line);
            
            // Process batch when it reaches the configured size
            if (batch.size() >= static_cast<size_t>(config.batch_size)) {
                size_t processed = ingestor.ingestLogBatch(batch);
                
                if (config.verbose) {
                    std::cout << "Processed batch: " << processed << "/" << batch.size() << " logs" << std::endl;
                }
                
                batch.clear();
            }
        }
        
        // Process remaining logs in batch
        if (!batch.empty()) {
            size_t processed = ingestor.ingestLogBatch(batch);
            if (config.verbose) {
                std::cout << "Final batch: " << processed << "/" << batch.size() << " logs" << std::endl;
            }
        }
        
        // Print final statistics
        auto stats = ingestor.getStats();
        std::cout << "\n=== Final Statistics ===" << std::endl;
        std::cout << "Total logs processed: " << stats.first << std::endl;
        std::cout << "Total logs failed: " << stats.second << std::endl;
        std::cout << "Current metrics count: " << metricStore->size() << std::endl;
        
        // Output metrics if in output-only mode
        if (config.output_only) {
            std::cout << "\n=== Prometheus Metrics ===" << std::endl;
            Exporter exporter;
            auto metrics = metricStore->getAllMetrics();
            std::cout << exporter.formatMetrics(metrics) << std::endl;
        } else {
            // Keep server running for a bit to allow final metric scraping
            if (config.verbose) {
                std::cout << "Server will continue running for 5 seconds..." << std::endl;
            }
            std::this_thread::sleep_for(std::chrono::seconds(5));
            
            // Stop server
            server->stop();
            std::cout << "Server stopped" << std::endl;
        }
        
        std::cout << "Shutdown complete." << std::endl;
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown fatal error occurred" << std::endl;
        return 1;
    }
}
