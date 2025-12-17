#pragma once

#include <string>
#include <cstddef>
#include <sys/mman.h>

namespace ipc {
namespace fdbus {

/**
 * @brief POSIX 共享内存封装类
 * 
 * 封装 shm_open/mmap 等系统调用，提供简单易用的接口
 */
class SharedMemory {
public:
    /**
     * @brief 构造函数
     */
    SharedMemory();
    
    /**
     * @brief 析构函数（自动清理资源）
     */
    ~SharedMemory();
    
    /**
     * @brief 创建共享内存（生产者调用）
     * @param name 共享内存名称（必须以 / 开头）
     * @param size 共享内存大小（字节）
     * @return 是否创建成功
     */
    bool Create(const std::string& name, size_t size);
    
    /**
     * @brief 打开现有共享内存（消费者调用）
     * @param name 共享内存名称
     * @param size 共享内存大小（必须与创建时一致）
     * @return 是否打开成功
     */
    bool Open(const std::string& name, size_t size);
    
    /**
     * @brief 写入数据到共享内存
     * @param data 数据缓冲区
     * @param size 数据大小
     * @param offset 写入偏移量（默认从头开始）
     * @return 是否写入成功
     */
    bool Write(const void* data, size_t size, size_t offset = 0);
    
    /**
     * @brief 从共享内存读取数据
     * @param buffer 读取缓冲区
     * @param size 读取大小
     * @param offset 读取偏移量（默认从头开始）
     * @return 是否读取成功
     */
    bool Read(void* buffer, size_t size, size_t offset = 0);
    
    /**
     * @brief 关闭共享内存
     */
    void Close();
    
    /**
     * @brief 销毁共享内存（生产者调用，从系统中删除）
     */
    void Destroy();
    
    /**
     * @brief 获取共享内存指针（直接访问）
     */
    void* GetPtr() const { return m_ptr; }
    
    /**
     * @brief 获取共享内存大小
     */
    size_t GetSize() const { return m_size; }
    
    /**
     * @brief 获取共享内存名称
     */
    const std::string& GetName() const { return m_name; }
    
    /**
     * @brief 检查是否已打开
     */
    bool IsOpen() const { return m_ptr != nullptr; }

private:
    std::string m_name;   ///< 共享内存名称
    int m_fd;             ///< 文件描述符
    void* m_ptr;          ///< 映射的内存指针
    size_t m_size;        ///< 共享内存大小
    bool m_is_creator;    ///< 是否是创建者（用于判断是否需要销毁）
};

}  // namespace fdbus
}  // namespace ipc
