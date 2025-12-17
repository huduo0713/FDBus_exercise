#pragma once

#include <string>
#include <cstddef>
#include <ctime>

namespace ipc {
namespace fdbus {

/**
 * @brief 进度条显示类
 * 
 * 提供 tqdm 风格的进度条显示，支持速度和 ETA 计算
 */
class ProgressBar {
public:
    /**
     * @brief 构造函数
     * @param total 总任务量
     * @param desc 描述文本
     * @param bar_width 进度条宽度（字符数）
     */
    ProgressBar(size_t total, const std::string& desc = "", size_t bar_width = 40);
    
    /**
     * @brief 析构函数
     */
    ~ProgressBar();
    
    /**
     * @brief 更新进度
     * @param current 当前进度
     */
    void Update(size_t current);
    
    /**
     * @brief 增加进度
     * @param delta 增加量（默认为1）
     */
    void Increment(size_t delta = 1);
    
    /**
     * @brief 完成进度条（显示为100%）
     */
    void Complete();
    
    /**
     * @brief 设置描述文本
     * @param desc 描述文本
     */
    void SetDescription(const std::string& desc);
    
    /**
     * @brief 显示进度条（立即刷新）
     */
    void Show();
    
    /**
     * @brief 重置进度条
     */
    void Reset();

private:
    size_t m_total;           ///< 总任务量
    size_t m_current;         ///< 当前进度
    std::string m_desc;       ///< 描述文本
    size_t m_bar_width;       ///< 进度条宽度
    std::time_t m_start_time; ///< 开始时间
    std::time_t m_last_update_time; ///< 最后更新时间
    size_t m_last_current;    ///< 上次更新时的进度
    bool m_completed;         ///< 是否已完成
    
    /**
     * @brief 计算传输速度（bytes/秒）
     * @return 速度值
     */
    double CalculateSpeed() const;
    
    /**
     * @brief 计算剩余时间（秒）
     * @return 剩余时间
     */
    double CalculateETA() const;
    
    /**
     * @brief 格式化字节大小
     * @param bytes 字节数
     * @return 格式化字符串（如 "1.5 MB"）
     */
    static std::string FormatBytes(size_t bytes);
    
    /**
     * @brief 格式化时间
     * @param seconds 秒数
     * @return 格式化字符串（如 "1m 30s"）
     */
    static std::string FormatTime(double seconds);
};

}  // namespace fdbus
}  // namespace ipc
