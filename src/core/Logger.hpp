#pragma once
#include <iostream>
#include <mutex>
#include <string>

namespace bm {

// PATRÓN SINGLETON (Meyers): una única instancia, creada al primer uso y thread-safe.
class Logger {
public:
    static Logger& instance() {
        static Logger logger;
        return logger;
    }
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void info(const std::string& msg) { write(std::cout, "INFO", msg); }
    void warn(const std::string& msg) { write(std::cout, "WARN", msg); }
    void error(const std::string& msg) { write(std::cerr, "ERROR", msg); }

private:
    Logger() = default;
    void write(std::ostream& os, const char* level, const std::string& msg) {
        std::lock_guard<std::mutex> lock(mutex_);
        os << "[" << level << "] " << msg << '\n';
    }
    std::mutex mutex_;
};

}  // namespace bm
