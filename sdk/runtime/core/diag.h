#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>

// diagnostics switched on by environment variables, read once
namespace diag {

// XBE_PERF set: perf log lines once a second and the read-backs named
inline bool Perf() {
    static const bool on = std::getenv("XBE_PERF") != nullptr;
    return on;
}

// XBE_CAPTURE_DIR: where F3 saves a frame, empty: captures beside the exe
inline const std::filesystem::path& CaptureDir() {
    static const std::filesystem::path dir = [] {
#ifdef _WIN32
        const wchar_t* v = _wgetenv(L"XBE_CAPTURE_DIR");
#else
        const char* v = std::getenv("XBE_CAPTURE_DIR");
#endif
        return v ? std::filesystem::path(v) : std::filesystem::path();
    }();
    return dir;
}

// what this thread waited for since the counts were last cleared
struct Waits {
    double ms = 0, longest = 0;
    uint32_t count = 0, what = 0;  // what: the guest object or address of the longest one
    const char* kind = "";
};
inline thread_local Waits t_waits;

// pictures not shown because a shader or pipeline of theirs was still being built
inline std::atomic<uint32_t> g_held{0};

struct WaitTimer {
    const char* kind;
    uint32_t what;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    WaitTimer(const char* k, uint32_t w) : kind(k), what(w) {}
    ~WaitTimer() {
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        Waits& t = t_waits;
        t.ms += ms;
        t.count++;
        if (ms <= t.longest) return;
        t.longest = ms;
        t.kind = kind;
        t.what = what;
    }
};

}  // namespace diag
