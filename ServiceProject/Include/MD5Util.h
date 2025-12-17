#pragma once

#include <string>
#include <cstddef>

namespace ipc {
namespace fdbus {

/**
 * @brief MD5 工具类
 * 
 * 封装 OpenSSL MD5 计算，用于文件完整性校验
 */
class MD5Util {
public:
    /**
     * @brief 计算文件的 MD5 值
     * @param file_path 文件路径
     * @return MD5 字符串（32位十六进制），失败返回空字符串
     */
    static std::string CalculateFileMD5(const std::string& file_path);
    
    /**
     * @brief 计算内存数据的 MD5 值
     * @param data 数据缓冲区
     * @param size 数据大小
     * @return MD5 字符串（32位十六进制），失败返回空字符串
     */
    static std::string CalculateBufferMD5(const unsigned char* data, size_t size);
    
    /**
     * @brief 比较两个 MD5 值是否相等（忽略大小写）
     * @param md5_1 第一个 MD5 值
     * @param md5_2 第二个 MD5 值
     * @return 是否相等
     */
    static bool CompareMD5(const std::string& md5_1, const std::string& md5_2);

private:
    /**
     * @brief 将二进制 MD5 转换为十六进制字符串
     * @param md5_binary 二进制 MD5（16字节）
     * @return 十六进制字符串（32字符）
     */
    static std::string BinaryToHex(const unsigned char* md5_binary);
};

}  // namespace fdbus
}  // namespace ipc
