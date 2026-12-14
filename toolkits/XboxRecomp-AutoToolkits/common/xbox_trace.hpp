#pragma once
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <unordered_set>

class XboxTraceLogger {
    std::mutex mtx_;
    std::unordered_set<uint64_t> seen_;
    std::ofstream out_;

public:
    explicit XboxTraceLogger(const char* path = "xbox_trace_misses.jsonl")
        : out_(path, std::ios::app) {}

    void log_miss(const char* console, const char* kind, uint64_t pc, uint64_t detail) {
        std::lock_guard<std::mutex> lock(mtx_);
        uint64_t key = (pc << 16) ^ detail;
        if (seen_.insert(key).second && out_) {
            char buf[256];
            std::snprintf(buf, sizeof(buf),
                "{\"console\":\"%s\",\"kind\":\"%s\",\"pc\":\"0x%llX\",\"detail\":\"0x%llX\"}\n",
                console, kind, static_cast<unsigned long long>(pc), static_cast<unsigned long long>(detail));
            out_ << buf;
            out_.flush();
        }
    }
};
