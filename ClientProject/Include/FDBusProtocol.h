#ifndef FDBUS_PROTOCOL_H
#define FDBUS_PROTOCOL_H

/**
 * @brief FDBus 服务名称
 */
#define TEST_SERVICE_NAME "TestService"

/**
 * @brief FDBus 方法 ID
 * 用于 Client 调用 Server 的方法
 */
enum class MethodId {
    METHOD_SET_BOOL = 1,
    METHOD_SET_INT = 2,
    METHOD_SET_DOUBLE = 3,
    METHOD_SET_STRING = 4,
    METHOD_SET_INFO = 5,
    
    METHOD_GET_BOOL = 10,
    METHOD_GET_INT = 11,
    METHOD_GET_DOUBLE = 12,
    METHOD_GET_STRING = 13,
    METHOD_GET_INFO = 14,
    
    // 文件传输方法
    METHOD_SEND_FILE = 100
};

/**
 * @brief FDBus 广播事件 ID
 * 用于 Server 向 Client 广播数据变更
 */
enum class BroadcastId {
    BROADCAST_BOOL_CHANGED = 100,
    BROADCAST_INT_CHANGED = 101,
    BROADCAST_DOUBLE_CHANGED = 102,
    BROADCAST_STRING_CHANGED = 103,
    BROADCAST_INFO_CHANGED = 104
};

#endif // FDBUS_PROTOCOL_H
