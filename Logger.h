#pragma once
#include <windows.h>
#include <string>
#include <fstream>
#include <sstream>
#include <ctime>
#include <iomanip>

class Logger {
public:
    static Logger& Instance() {
        static Logger instance;
        return instance;
    }

    void Init(const std::string& logDir = "logs") {
        // Create logs directory if it doesn't exist
        CreateDirectoryA(logDir.c_str(), NULL);
        
        // Generate timestamp for log filename
        time_t now = time(nullptr);
        tm tm;
        localtime_s(&tm, &now);
        
        std::ostringstream oss;
        oss << logDir << "/cheat_" 
            << std::put_time(&tm, "%Y%m%d_%H%M%S") 
            << ".log";
        
        m_logPath = oss.str();
        m_logFile.open(m_logPath, std::ios::out);
        
        if (m_logFile.is_open()) {
            Log("=== Fortnite Cheat Log Started ===");
            Log("Log file: " + m_logPath);
        }
    }

    void Log(const std::string& message) {
        if (m_logFile.is_open()) {
            time_t now = time(nullptr);
            tm tm;
            localtime_s(&tm, &now);
            
            m_logFile << "[" << std::put_time(&tm, "%H:%M:%S") << "] " << message << std::endl;
            m_logFile.flush();
        }
    }

    void LogError(const std::string& message) {
        Log("[ERROR] " + message);
    }

    void LogWarning(const std::string& message) {
        Log("[WARNING] " + message);
    }

    void LogSuccess(const std::string& message) {
        Log("[SUCCESS] " + message);
    }

    void LogHex(const std::string& label, uintptr_t value) {
        std::ostringstream oss;
        oss << label << ": 0x" << std::hex << std::uppercase << value;
        Log(oss.str());
    }

    std::string GetLogPath() const {
        return m_logPath;
    }

private:
    Logger() = default;
    ~Logger() {
        if (m_logFile.is_open()) {
            m_logFile.close();
        }
    }
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::ofstream m_logFile;
    std::string m_logPath;
};

#define LOG(msg) Logger::Instance().Log(msg)
#define LOG_ERROR(msg) Logger::Instance().LogError(msg)
#define LOG_WARNING(msg) Logger::Instance().LogWarning(msg)
#define LOG_SUCCESS(msg) Logger::Instance().LogSuccess(msg)
#define LOG_HEX(label, value) Logger::Instance().LogHex(label, value)
