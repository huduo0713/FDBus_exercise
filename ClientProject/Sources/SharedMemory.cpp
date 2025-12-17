#include "SharedMemory.h"
#include <glog/logging.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>

namespace ipc {
namespace fdbus {

SharedMemory::SharedMemory()
    : m_fd(-1)
    , m_ptr(nullptr)
    , m_size(0)
    , m_is_creator(false) {
}

SharedMemory::~SharedMemory() {
    Close();
}

bool SharedMemory::Create(const std::string& name, size_t size) {
    if (IsOpen()) {
        LOG(WARNING) << "SharedMemory already open, close first";
        return false;
    }
    
    if (name.empty() || name[0] != '/') {
        LOG(ERROR) << "SharedMemory name must start with '/'";
        return false;
    }
    
    if (size == 0) {
        LOG(ERROR) << "SharedMemory size cannot be zero";
        return false;
    }
    
    LOG(INFO) << "Creating shared memory: " << name << ", size: " << size;
    
    // 创建共享内存对象
    m_fd = shm_open(name.c_str(), O_CREAT | O_RDWR, 0666);
    if (m_fd == -1) {
        LOG(ERROR) << "shm_open failed: " << strerror(errno);
        return false;
    }
    
    // 设置共享内存大小
    if (ftruncate(m_fd, size) == -1) {
        LOG(ERROR) << "ftruncate failed: " << strerror(errno);
        close(m_fd);
        m_fd = -1;
        shm_unlink(name.c_str());
        return false;
    }
    
    // 映射到进程地址空间
    m_ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, m_fd, 0);
    if (m_ptr == MAP_FAILED) {
        LOG(ERROR) << "mmap failed: " << strerror(errno);
        close(m_fd);
        m_fd = -1;
        shm_unlink(name.c_str());
        return false;
    }
    
    // 初始化为0
    memset(m_ptr, 0, size);
    
    m_name = name;
    m_size = size;
    m_is_creator = true;
    
    LOG(INFO) << "SharedMemory created successfully: " << name;
    return true;
}

bool SharedMemory::Open(const std::string& name, size_t size) {
    if (IsOpen()) {
        LOG(WARNING) << "SharedMemory already open, close first";
        return false;
    }
    
    if (name.empty() || name[0] != '/') {
        LOG(ERROR) << "SharedMemory name must start with '/'";
        return false;
    }
    
    if (size == 0) {
        LOG(ERROR) << "SharedMemory size cannot be zero";
        return false;
    }
    
    LOG(INFO) << "Opening shared memory: " << name << ", size: " << size;
    
    // 打开现有共享内存对象
    m_fd = shm_open(name.c_str(), O_RDWR, 0666);
    if (m_fd == -1) {
        LOG(ERROR) << "shm_open failed: " << strerror(errno);
        return false;
    }
    
    // 映射到进程地址空间
    m_ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, m_fd, 0);
    if (m_ptr == MAP_FAILED) {
        LOG(ERROR) << "mmap failed: " << strerror(errno);
        close(m_fd);
        m_fd = -1;
        return false;
    }
    
    m_name = name;
    m_size = size;
    m_is_creator = false;
    
    LOG(INFO) << "SharedMemory opened successfully: " << name;
    return true;
}

bool SharedMemory::Write(const void* data, size_t size, size_t offset) {
    if (!IsOpen()) {
        LOG(ERROR) << "SharedMemory not open";
        return false;
    }
    
    if (data == nullptr) {
        LOG(ERROR) << "Write data is null";
        return false;
    }
    
    if (offset + size > m_size) {
        LOG(ERROR) << "Write out of bounds: offset=" << offset 
                   << ", size=" << size << ", total=" << m_size;
        return false;
    }
    
    LOG(INFO) << "Writing to shared memory: offset=" << offset << ", size=" << size;
    
    // 写入数据
    memcpy(static_cast<char*>(m_ptr) + offset, data, size);
    
    // 确保数据同步到共享内存
    if (msync(m_ptr, m_size, MS_SYNC) == -1) {
        LOG(WARNING) << "msync failed: " << strerror(errno);
        // 不返回失败，因为数据已经写入
    }
    
    return true;
}

bool SharedMemory::Read(void* buffer, size_t size, size_t offset) {
    if (!IsOpen()) {
        LOG(ERROR) << "SharedMemory not open";
        return false;
    }
    
    if (buffer == nullptr) {
        LOG(ERROR) << "Read buffer is null";
        return false;
    }
    
    if (offset + size > m_size) {
        LOG(ERROR) << "Read out of bounds: offset=" << offset 
                   << ", size=" << size << ", total=" << m_size;
        return false;
    }
    
    LOG(INFO) << "Reading from shared memory: offset=" << offset << ", size=" << size;
    
    // 读取数据
    memcpy(buffer, static_cast<const char*>(m_ptr) + offset, size);
    
    return true;
}

void SharedMemory::Close() {
    if (m_ptr != nullptr) {
        LOG(INFO) << "Closing shared memory: " << m_name;
        
        if (munmap(m_ptr, m_size) == -1) {
            LOG(ERROR) << "munmap failed: " << strerror(errno);
        }
        m_ptr = nullptr;
    }
    
    if (m_fd != -1) {
        close(m_fd);
        m_fd = -1;
    }
    
    m_size = 0;
}

void SharedMemory::Destroy() {
    Close();
    
    if (!m_name.empty()) {
        LOG(INFO) << "Destroying shared memory: " << m_name;
        
        if (shm_unlink(m_name.c_str()) == -1) {
            LOG(ERROR) << "shm_unlink failed: " << strerror(errno);
        }
        
        m_name.clear();
    }
    
    m_is_creator = false;
}

}  // namespace fdbus
}  // namespace ipc
