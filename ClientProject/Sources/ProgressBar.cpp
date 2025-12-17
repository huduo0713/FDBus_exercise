#include "ProgressBar.h"
#include <glog/logging.h>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>

namespace ipc {
namespace fdbus {

ProgressBar::ProgressBar(size_t total, const std::string& desc, size_t bar_width)
    : m_total(total)
    , m_current(0)
    , m_desc(desc)
    , m_bar_width(bar_width)
    , m_start_time(std::time(nullptr))
    , m_last_update_time(m_start_time)
    , m_last_current(0)
    , m_completed(false) {
}

ProgressBar::~ProgressBar() {
    if (!m_completed) {
        // 确保换行
        std::cout << std::endl;
    }
}

void ProgressBar::Update(size_t current) {
    m_current = current;
    Show();
}

void ProgressBar::Increment(size_t delta) {
    m_current += delta;
    Show();
}

void ProgressBar::Complete() {
    m_current = m_total;
    m_completed = true;
    Show();
    std::cout << std::endl;
}

void ProgressBar::SetDescription(const std::string& desc) {
    m_desc = desc;
}

void ProgressBar::Show() {
    if (m_total == 0) {
        return;
    }
    
    // 计算百分比
    double percentage = static_cast<double>(m_current) / m_total * 100.0;
    size_t filled = static_cast<size_t>(percentage / 100.0 * m_bar_width);
    
    // 构建进度条
    std::ostringstream bar;
    bar << "\r";
    
    // 描述
    if (!m_desc.empty()) {
        bar << m_desc << ": ";
    }
    
    // 进度条 [████████░░░░]
    bar << "[";
    for (size_t i = 0; i < m_bar_width; ++i) {
        if (i < filled) {
            bar << "█";
        } else {
            bar << "░";
        }
    }
    bar << "] ";
    
    // 百分比
    bar << std::fixed << std::setprecision(1) << percentage << "% ";
    
    // 数量
    bar << "(" << m_current << "/" << m_total << ")";
    
    // 速度
    double speed = CalculateSpeed();
    if (speed > 0) {
        bar << " | Speed: " << FormatBytes(static_cast<size_t>(speed)) << "/s";
    }
    
    // ETA
    if (!m_completed && m_current > 0 && m_current < m_total) {
        double eta = CalculateETA();
        if (eta > 0) {
            bar << " | ETA: " << FormatTime(eta);
        }
    }
    
    // 输出进度条
    std::cout << bar.str() << std::flush;
    
    // 更新最后更新时间
    m_last_update_time = std::time(nullptr);
}

void ProgressBar::Reset() {
    m_current = 0;
    m_start_time = std::time(nullptr);
    m_last_update_time = m_start_time;
    m_last_current = 0;
    m_completed = false;
}

double ProgressBar::CalculateSpeed() const {
    auto current_time = std::time(nullptr);
    double elapsed = std::difftime(current_time, m_start_time);
    
    if (elapsed <= 0) {
        return 0;
    }
    
    return static_cast<double>(m_current) / elapsed;
}

double ProgressBar::CalculateETA() const {
    double speed = CalculateSpeed();
    
    if (speed <= 0) {
        return 0;
    }
    
    size_t remaining = m_total - m_current;
    return remaining / speed;
}

std::string ProgressBar::FormatBytes(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unit_index = 0;
    double size = static_cast<double>(bytes);
    
    while (size >= 1024.0 && unit_index < 4) {
        size /= 1024.0;
        unit_index++;
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << units[unit_index];
    return oss.str();
}

std::string ProgressBar::FormatTime(double seconds) {
    if (seconds < 0) {
        return "N/A";
    }
    
    if (seconds < 60) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(0) << seconds << "s";
        return oss.str();
    }
    
    int minutes = static_cast<int>(seconds) / 60;
    int secs = static_cast<int>(seconds) % 60;
    
    if (minutes < 60) {
        std::ostringstream oss;
        oss << minutes << "m " << secs << "s";
        return oss.str();
    }
    
    int hours = minutes / 60;
    minutes = minutes % 60;
    
    std::ostringstream oss;
    oss << hours << "h " << minutes << "m";
    return oss.str();
}

}  // namespace fdbus
}  // namespace ipc
