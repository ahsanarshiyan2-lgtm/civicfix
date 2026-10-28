#include <iostream>
#include <fstream>
#include <csignal>
#include <memory>
#include <filesystem>
#include "db/Database.hpp"
#include "server/Server.hpp"
#include "../third_party/nlohmann/json.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;

static std::unique_ptr<server::Server> g_server = nullptr;

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\n[Main] Shutdown signal received. Stopping server..." << std::endl;
        if (g_server) {
            g_server->stop();
        }
    }
}

int main(int argc, char* argv[]) {
    std::cout << "==================================================" << std::endl;
    std::cout << "  CivicFix Backend - Phase A Foundation" << std::endl;
    std::cout << "==================================================" << std::endl;

    std::string config_path = "config.json";
    if (argc > 1) {
        config_path = argv[1];
    }

    std::string host = "0.0.0.0";
    int port = 8080;
    std::string static_dir = "public";
    std::string db_path = "data/civicfix.db";
    int64_t session_timeout = 604800; // 7 days as per master brief
    int overdue_days = 7;

    if (fs::exists(config_path)) {
        std::cout << "[Config] Loading configuration from " << config_path << "..." << std::endl;
        std::ifstream f(config_path);
        if (f.is_open()) {
            try {
                json cfg = json::parse(f);
                if (cfg.contains("server")) {
                    host = cfg["server"].value("host", host);
                    port = cfg["server"].value("port", port);
                    static_dir = cfg["server"].value("static_dir", static_dir);
                }
                if (cfg.contains("database")) {
                    db_path = cfg["database"].value("path", db_path);
                }
                if (cfg.contains("session")) {
                    session_timeout = cfg["session"].value("timeout_seconds", session_timeout);
                }
                if (cfg.contains("issues")) {
                    overdue_days = cfg["issues"].value("overdue_days", overdue_days);
                }
            } catch (const std::exception& e) {
                std::cerr << "[Config] Warning: Failed to parse config.json (" << e.what() << "). Using defaults." << std::endl;
            }
        }
    } else {
        std::cout << "[Config] config.json not found, using default settings." << std::endl;
    }

    // Allow PORT environment variable override (standard for cloud platforms like Render, Koyeb, Railway)
    if (const char* env_p = std::getenv("PORT")) {
        try {
            int p = std::stoi(env_p);
            if (p > 0 && p < 65536) {
                port = p;
                std::cout << "[Config] Overriding port from environment PORT=" << port << std::endl;
            }
        } catch (...) {}
    }

    // Ensure data directory exists
    fs::path p(db_path);
    if (p.has_parent_path()) {
        fs::create_directories(p.parent_path());
    }

    // Register signal handlers for clean shutdown
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    try {
        std::cout << "[Database] Initializing SQLite database at: " << db_path << std::endl;
        db::Database database(db_path);

        std::cout << "[Server] Initializing HTTP Server on port " << port << "..." << std::endl;
        g_server = std::make_unique<server::Server>(host, port, static_dir, session_timeout, database, overdue_days);

        std::cout << "[Server] Serving static files from: " << fs::absolute(static_dir).string() << std::endl;
        std::cout << "[Server] Ready. Listening on http://localhost:" << port << std::endl;

        g_server->start();
    } catch (const std::exception& ex) {
        std::cerr << "[Fatal Error] " << ex.what() << std::endl;
        return 1;
    }

    std::cout << "[Main] Server exited cleanly." << std::endl;
    return 0;
}
