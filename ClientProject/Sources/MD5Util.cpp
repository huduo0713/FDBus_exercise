#include "MD5Util.h"
#include <glog/logging.h>
#include <openssl/md5.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>

namespace ipc {
namespace fdbus {

std::string MD5Util::CalculateFileMD5(const std::string& file_path) {
    LOG(INFO) << "Calculating MD5 for file: " << file_path;
    
    std::ifstream file(file_path, std::ios::binary);
    if (!file) {
        LOG(ERROR) << "Failed to open file: " << file_path;
        return "";
    }
    
    MD5_CTX md5_ctx;
    if (MD5_Init(&md5_ctx) != 1) {
        LOG(ERROR) << "MD5_Init failed";
        return "";
    }
    
    // 分块读取文件并计算 MD5
    constexpr size_t BUFFER_SIZE = 8192;
    char buffer[BUFFER_SIZE];
    
    while (file.read(buffer, BUFFER_SIZE) || file.gcount() > 0) {
        size_t bytes_read = file.gcount();
        if (MD5_Update(&md5_ctx, buffer, bytes_read) != 1) {
            LOG(ERROR) << "MD5_Update failed";
            return "";
        }
    }
    
    if (file.bad()) {
        LOG(ERROR) << "Error reading file: " << file_path;
        return "";
    }
    
    unsigned char md5_binary[MD5_DIGEST_LENGTH];
    if (MD5_Final(md5_binary, &md5_ctx) != 1) {
        LOG(ERROR) << "MD5_Final failed";
        return "";
    }
    
    std::string md5_hex = BinaryToHex(md5_binary);
    LOG(INFO) << "File MD5: " << md5_hex;
    
    return md5_hex;
}

std::string MD5Util::CalculateBufferMD5(const unsigned char* data, size_t size) {
    if (data == nullptr || size == 0) {
        LOG(ERROR) << "Invalid buffer for MD5 calculation";
        return "";
    }
    
    LOG(INFO) << "Calculating MD5 for buffer of size: " << size;
    
    unsigned char md5_binary[MD5_DIGEST_LENGTH];
    if (MD5(data, size, md5_binary) == nullptr) {
        LOG(ERROR) << "MD5 calculation failed";
        return "";
    }
    
    std::string md5_hex = BinaryToHex(md5_binary);
    LOG(INFO) << "Buffer MD5: " << md5_hex;
    
    return md5_hex;
}

bool MD5Util::CompareMD5(const std::string& md5_1, const std::string& md5_2) {
    if (md5_1.length() != 32 || md5_2.length() != 32) {
        LOG(WARNING) << "Invalid MD5 format for comparison";
        return false;
    }
    
    // 忽略大小写比较
    std::string md5_1_lower = md5_1;
    std::string md5_2_lower = md5_2;
    
    std::transform(md5_1_lower.begin(), md5_1_lower.end(), md5_1_lower.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    std::transform(md5_2_lower.begin(), md5_2_lower.end(), md5_2_lower.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    
    return md5_1_lower == md5_2_lower;
}

std::string MD5Util::BinaryToHex(const unsigned char* md5_binary) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    
    for (int i = 0; i < MD5_DIGEST_LENGTH; ++i) {
        oss << std::setw(2) << static_cast<int>(md5_binary[i]);
    }
    
    return oss.str();
}

}  // namespace fdbus
}  // namespace ipc
