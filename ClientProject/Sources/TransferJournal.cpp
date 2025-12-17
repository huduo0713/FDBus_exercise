#include "TransferJournal.h"
#include <glog/logging.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <algorithm>
#include <random>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace ipc {
namespace fdbus {

TransferJournal::TransferJournal(const std::string& journal_file)
    : m_journal_file(journal_file)
    , m_dirty(false) {
    LOG(INFO) << "TransferJournal initialized with file: " << journal_file;
}

TransferJournal::~TransferJournal() {
}

bool TransferJournal::Load() {
    LOG(INFO) << "Loading transfer journal from: " << m_journal_file;
    
    std::ifstream file(m_journal_file);
    if (!file) {
        LOG(WARNING) << "Journal file not found, will create new one";
        return true;  // 不存在文件时也算成功（首次运行）
    }
    
    try {
        json j;
        file >> j;
        
        m_records.clear();
        
        if (j.contains("records") && j["records"].is_array()) {
            for (const auto& record_json : j["records"]) {
                FileTransferRecord record;
                record.session_id = record_json.value("session_id", "");
                record.file_path = record_json.value("file_path", "");
                record.file_name = record_json.value("file_name", "");
                record.file_md5 = record_json.value("file_md5", "");
                record.file_size = record_json.value("file_size", 0);
                record.total_chunks = record_json.value("total_chunks", 0);
                record.completed_chunks = record_json.value("completed_chunks", 0);
                record.status = StringToStatus(record_json.value("status", "PENDING"));
                record.start_time = record_json.value("start_time", 0);
                record.last_update_time = record_json.value("last_update_time", 0);
                record.error_message = record_json.value("error_message", "");
                
                // 加载块状态
                if (record_json.contains("chunk_status") && record_json["chunk_status"].is_array()) {
                    for (bool status : record_json["chunk_status"]) {
                        record.chunk_status.push_back(status);
                    }
                }
                
                m_records.push_back(record);
            }
        }
        
        LOG(INFO) << "Loaded " << m_records.size() << " transfer records";
        return true;
        
    } catch (const std::exception& e) {
        LOG(ERROR) << "Failed to parse journal file: " << e.what();
        return false;
    }
}

bool TransferJournal::Save() {
    LOG(INFO) << "Saving transfer journal to: " << m_journal_file;
    
    try {
        json j;
        j["version"] = "1.0";
        j["records"] = json::array();
        
        size_t incomplete_count = 0;
        for (const auto& record : m_records) {
            // 只保存未完成的传输记录
            if (record.status == TransferStatus::COMPLETED) {
                continue;
            }
            
            json record_json;
            record_json["session_id"] = record.session_id;
            record_json["file_path"] = record.file_path;
            record_json["file_name"] = record.file_name;
            record_json["file_md5"] = record.file_md5;
            record_json["file_size"] = record.file_size;
            record_json["total_chunks"] = record.total_chunks;
            record_json["completed_chunks"] = record.completed_chunks;
            record_json["status"] = StatusToString(record.status);
            record_json["start_time"] = record.start_time;
            record_json["last_update_time"] = record.last_update_time;
            record_json["error_message"] = record.error_message;
            record_json["chunk_status"] = record.chunk_status;
            
            j["records"].push_back(record_json);
            incomplete_count++;
        }
        
        // 如果没有未完成的记录，删除journal文件
        if (incomplete_count == 0) {
            std::remove(m_journal_file.c_str());
            LOG(INFO) << "No incomplete transfers, journal file removed";
            return true;
        }
        
        std::ofstream file(m_journal_file);
        if (!file) {
            LOG(ERROR) << "Failed to open journal file for writing: " << m_journal_file;
            return false;
        }
        
        file << std::setw(4) << j << std::endl;
        
        LOG(INFO) << "Saved " << incomplete_count << " incomplete transfer records";
        return true;
        
    } catch (const std::exception& e) {
        LOG(ERROR) << "Failed to save journal file: " << e.what();
        return false;
    }
}

bool TransferJournal::AddRecord(const FileTransferRecord& record) {
    LOG(INFO) << "Adding transfer record: " << record.session_id;
    
    // 检查是否已存在
    auto it = std::find_if(m_records.begin(), m_records.end(),
                           [&record](const FileTransferRecord& r) {
                               return r.session_id == record.session_id;
                           });
    
    if (it != m_records.end()) {
        LOG(WARNING) << "Record already exists: " << record.session_id;
        return false;
    }
    
    m_records.push_back(record);
    m_dirty = true;  // 只标记为脏，不立即保存
    return true;
}

bool TransferJournal::UpdateRecord(const std::string& session_id, const FileTransferRecord& record) {
    auto it = std::find_if(m_records.begin(), m_records.end(),
                           [&session_id](const FileTransferRecord& r) {
                               return r.session_id == session_id;
                           });
    
    if (it == m_records.end()) {
        return false;
    }
    
    *it = record;
    m_dirty = true;  // 只标记为脏，不立即保存
    return true;
}

bool TransferJournal::GetRecord(const std::string& session_id, FileTransferRecord& record) const {
    auto it = std::find_if(m_records.begin(), m_records.end(),
                           [&session_id](const FileTransferRecord& r) {
                               return r.session_id == session_id;
                           });
    
    if (it == m_records.end()) {
        return false;
    }
    
    record = *it;
    return true;
}

bool TransferJournal::DeleteRecord(const std::string& session_id) {
    LOG(INFO) << "Deleting transfer record: " << session_id;
    
    auto it = std::find_if(m_records.begin(), m_records.end(),
                           [&session_id](const FileTransferRecord& r) {
                               return r.session_id == session_id;
                           });
    
    if (it == m_records.end()) {
        LOG(WARNING) << "Record not found: " << session_id;
        return false;
    }
    
    m_records.erase(it);
    m_dirty = false;  // 正常完成，清除dirty标志
    return Save();  // 正常完成时立即保存（清空日志文件）
}

std::vector<FileTransferRecord> TransferJournal::GetIncompleteRecords() const {
    std::vector<FileTransferRecord> incomplete;
    
    for (const auto& record : m_records) {
        if (record.status != TransferStatus::COMPLETED && 
            record.status != TransferStatus::FAILED) {
            incomplete.push_back(record);
        }
    }
    
    LOG(INFO) << "Found " << incomplete.size() << " incomplete transfer records";
    return incomplete;
}

size_t TransferJournal::CleanupCompletedRecords() {
    LOG(INFO) << "Cleaning up completed transfer records";
    
    size_t initial_size = m_records.size();
    
    m_records.erase(
        std::remove_if(m_records.begin(), m_records.end(),
                      [](const FileTransferRecord& r) {
                          return r.status == TransferStatus::COMPLETED;
                      }),
        m_records.end()
    );
    
    size_t removed = initial_size - m_records.size();
    
    if (removed > 0) {
        Save();
        LOG(INFO) << "Removed " << removed << " completed records";
    }
    
    return removed;
}

void TransferJournal::Clear() {
    LOG(INFO) << "Clearing all transfer records";
    m_records.clear();
    Save();
}

std::string TransferJournal::GenerateSessionId() {
    // 生成格式: timestamp_random
    auto now = std::time(nullptr);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(1000, 9999);
    
    std::ostringstream oss;
    oss << now << "_" << dis(gen);
    
    return oss.str();
}

std::string TransferJournal::StatusToString(TransferStatus status) {
    switch (status) {
        case TransferStatus::PENDING:
            return "PENDING";
        case TransferStatus::IN_PROGRESS:
            return "IN_PROGRESS";
        case TransferStatus::PAUSED:
            return "PAUSED";
        case TransferStatus::COMPLETED:
            return "COMPLETED";
        case TransferStatus::FAILED:
            return "FAILED";
        default:
            return "UNKNOWN";
    }
}

TransferStatus TransferJournal::StringToStatus(const std::string& str) {
    if (str == "PENDING") return TransferStatus::PENDING;
    if (str == "IN_PROGRESS") return TransferStatus::IN_PROGRESS;
    if (str == "PAUSED") return TransferStatus::PAUSED;
    if (str == "COMPLETED") return TransferStatus::COMPLETED;
    if (str == "FAILED") return TransferStatus::FAILED;
    return TransferStatus::PENDING;
}

void TransferJournal::SetDirty() {
    m_dirty = true;
}

void TransferJournal::ForceSave() {
    // 检查是否有未完成的传输记录
    if (!m_dirty || m_records.empty()) {
        return;
    }
    
    size_t incomplete_count = 0;
    for (const auto& record : m_records) {
        if (record.status != TransferStatus::COMPLETED) {
            incomplete_count++;
        }
    }
    
    if (incomplete_count > 0) {
        std::cout << "\n\n⚠️  Interrupted! Saving " << incomplete_count << " incomplete transfer(s)..." << std::endl;
        LOG(WARNING) << "Abnormal exit detected, force saving " << incomplete_count << " incomplete transfer records";
        Save();
        m_dirty = false;
    } else {
        LOG(INFO) << "All transfers completed, no need to save journal";
    }
}

}  // namespace fdbus
}  // namespace ipc
