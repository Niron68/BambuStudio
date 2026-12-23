#include "PerfTrace.hpp"
#include "libslic3r/Log.hpp"

#include <cstdio>
#include <cstdlib>

namespace Slic3r {

namespace {

std::chrono::steady_clock::time_point &perf_epoch()
{
    static std::chrono::steady_clock::time_point epoch = std::chrono::steady_clock::now();
    return epoch;
}

long long ms_since_startup()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now() - perf_epoch())
        .count();
}

// The log files of release builds are encrypted: BAMBU_STUDIO_PERF=1 prints the timings to stderr as well.
void perf_print(const std::string &message)
{
    static const bool enabled = std::getenv("BAMBU_STUDIO_PERF") != nullptr;
    if (enabled)
        std::fprintf(stderr, "[perf] +%lldms %s\n", ms_since_startup(), message.c_str());
}

} // namespace

void perf_startup_begin(const std::string &label)
{
    perf_epoch() = std::chrono::steady_clock::now();
    BOOST_LOG_TRIVIAL(info) << "[perf] +0ms " << label << " begin";
    flush_logs();
}

void perf_mark(const std::string &label)
{
    BOOST_LOG_TRIVIAL(info) << "[perf] +" << ms_since_startup() << "ms " << label;
    perf_print(label);
    flush_logs();
}

PerfTimer::PerfTimer(const std::string &name, bool enabled)
    : m_name(name), m_start(std::chrono::steady_clock::now()), m_enabled(enabled)
{
    if (m_enabled)
        BOOST_LOG_TRIVIAL(info) << "[perf] +" << ms_since_startup() << "ms " << m_name << " begin";
}

PerfTimer::~PerfTimer()
{
    if (!m_enabled)
        return;
    const auto cost = std::chrono::duration_cast<std::chrono::milliseconds>(
                          std::chrono::steady_clock::now() - m_start)
                          .count();
    BOOST_LOG_TRIVIAL(info) << "[perf] +" << ms_since_startup() << "ms " << m_name << " cost " << cost
                            << " ms";
    perf_print(m_name + " cost " + std::to_string(cost) + " ms");
    flush_logs();
}

} // namespace Slic3r
