#!/bin/bash
# ================================================
# 项目功能演示脚本 - 使用 tmux 多窗格演示
# ================================================

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 项目根目录
PROJECT_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SESSION_NAME="fdbus_demo"

# 可执行文件路径（优先使用 Debug 版本以便查看详细日志）
SERVER_BIN="${PROJECT_ROOT}/ServiceProject/build-debug/server"
CLIENT_BIN="${PROJECT_ROOT}/ClientProject/build-debug/client"
NAME_SERVER_BIN="/home/linux/software/fdbus/build/name_server"

# 日志目录
LOG_DIR="${PROJECT_ROOT}/log"
SERVER_LOG="${LOG_DIR}/server"
CLIENT_LOG="${LOG_DIR}/client"

# ==================== 辅助函数 ====================

print_info() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warn() {
    echo -e "${YELLOW}[WARN]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

check_file() {
    if [ ! -f "$1" ]; then
        print_error "文件不存在: $1"
        return 1
    fi
    return 0
}

# ==================== 检查环境 ====================

print_info "检查演示环境..."

# 检查 tmux
if ! command -v tmux &> /dev/null; then
    print_error "tmux 未安装，请先安装: sudo apt-get install tmux"
    exit 1
fi

# 检查二进制文件
if [ ! -f "$SERVER_BIN" ] || [ ! -f "$CLIENT_BIN" ]; then
    print_warn "未找到 Debug 版本可执行文件，正在构建..."
    "${PROJECT_ROOT}/scripts/build.sh" Debug
    if [ $? -ne 0 ]; then
        print_error "构建失败"
        exit 1
    fi
fi

check_file "$SERVER_BIN" || exit 1
check_file "$CLIENT_BIN" || exit 1

# 检查 name_server（FDBus 名称服务）
if [ ! -f "$NAME_SERVER_BIN" ]; then
    print_warn "name_server 不在标准路径，尝试查找..."
    NAME_SERVER_BIN=$(which name_server 2>/dev/null)
    if [ -z "$NAME_SERVER_BIN" ]; then
        print_error "未找到 name_server，请确保 FDBus 已正确安装"
        exit 1
    fi
fi

print_info "环境检查完成"
print_info "Server: $SERVER_BIN"
print_info "Client: $CLIENT_BIN"
print_info "NameServer: $NAME_SERVER_BIN"

# ==================== 清理旧进程 ====================

print_info "清理旧进程..."
pkill -f name_server 2>/dev/null
pkill -f "${SERVER_BIN}" 2>/dev/null
pkill -f "${CLIENT_BIN}" 2>/dev/null
sleep 1

# ==================== 检查是否已有会话 ====================

if tmux has-session -t "$SESSION_NAME" 2>/dev/null; then
    print_warn "会话 '$SESSION_NAME' 已存在"
    read -p "是否关闭旧会话并重新创建？(y/n): " -n 1 -r
    echo
    if [[ $REPLY =~ ^[Yy]$ ]]; then
        tmux kill-session -t "$SESSION_NAME"
        print_info "已关闭旧会话"
    else
        print_info "附加到现有会话..."
        tmux attach-session -t "$SESSION_NAME"
        exit 0
    fi
fi

# ==================== 创建 tmux 会话 ====================

print_info "创建 tmux 会话: $SESSION_NAME"

# 创建会话（后台运行，不立即附加）
tmux new-session -d -s "$SESSION_NAME" -n "demo"

# 分割窗口为 4 个 pane（2x2 布局）
# Pane 0: 左上 - Client 1 (主要操作)
# Pane 1: 右上 - Client 2 (接收广播)
# Pane 2: 左下 - Client 3 (延迟启动，看广播缓存)
# Pane 3: 右下 - 日志查看

tmux split-window -h -t "$SESSION_NAME:0.0"  # 水平分割 -> Pane 1
tmux split-window -v -t "$SESSION_NAME:0.0"  # 垂直分割 Pane 0 -> Pane 2
tmux split-window -v -t "$SESSION_NAME:0.1"  # 垂直分割 Pane 1 -> Pane 3

# 调整窗格大小（均等分布）
tmux select-layout -t "$SESSION_NAME:0" tiled

# ==================== Pane 0: 启动基础服务和 Client 1 ====================

tmux send-keys -t "$SESSION_NAME:0.0" "cd $PROJECT_ROOT" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "clear" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "echo '=== Pane 0: 基础服务 + Client 1 ==='" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "echo ''" C-m

# 启动 name_server（后台）
tmux send-keys -t "$SESSION_NAME:0.0" "echo '🚀 启动 FDBus Name Server...'" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "$NAME_SERVER_BIN &" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "sleep 1" C-m

# 启动 Server（后台）
tmux send-keys -t "$SESSION_NAME:0.0" "echo '🚀 启动 Service...'" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "$SERVER_BIN &" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "sleep 2" C-m

# 等待 Client 2 先启动监听
tmux send-keys -t "$SESSION_NAME:0.0" "echo ''" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "echo '⏳ 等待 Client 2 启动并开始监听广播...'" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "sleep 4" C-m

# 启动 Client 1 并自动执行 Get 和 Set 操作
tmux send-keys -t "$SESSION_NAME:0.0" "echo ''" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "echo '📱 启动 Client 1 (主操作客户端)'" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "echo '👉 演示流程：先 Get 所有参数，再 Set 所有参数'" C-m
tmux send-keys -t "$SESSION_NAME:0.0" "sleep 1" C-m

# 创建自动输入脚本（Get 6-10, Set 1-5）
tmux send-keys -t "$SESSION_NAME:0.0" "cat << 'EOF' | $CLIENT_BIN
6
7
8
9
10
1
1
2
42
3
3.14159
4
Hello FDBus
5
1
100
2.718
TestInfo from Client1
0
EOF" C-m

# ==================== Pane 1: Client 2（接收 Client 1 的广播）====================

tmux send-keys -t "$SESSION_NAME:0.1" "cd $PROJECT_ROOT" C-m
tmux send-keys -t "$SESSION_NAME:0.1" "clear" C-m
tmux send-keys -t "$SESSION_NAME:0.1" "echo '=== Pane 1: Client 2 (实时接收广播) ==='" C-m
tmux send-keys -t "$SESSION_NAME:0.1" "echo ''" C-m
tmux send-keys -t "$SESSION_NAME:0.1" "echo '⏳ 等待基础服务启动...'" C-m
tmux send-keys -t "$SESSION_NAME:0.1" "sleep 3" C-m
tmux send-keys -t "$SESSION_NAME:0.1" "echo '📱 启动 Client 2 (优先启动，开始监听)'" C-m
tmux send-keys -t "$SESSION_NAME:0.1" "echo '👂 准备实时接收 Client 1 的 Set 操作广播通知'" C-m
tmux send-keys -t "$SESSION_NAME:0.1" "echo ''" C-m
tmux send-keys -t "$SESSION_NAME:0.1" "sleep 1" C-m

# Client 2 立即启动并保持运行
tmux send-keys -t "$SESSION_NAME:0.1" "$CLIENT_BIN" C-m

# ==================== Pane 2: Client 3（延迟启动，演示广播缓存）====================

tmux send-keys -t "$SESSION_NAME:0.2" "cd $PROJECT_ROOT" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "clear" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "echo '=== Pane 2: Client 3 (广播缓存演示) ==='" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "echo ''" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "echo '⏳ 延迟 10 秒启动（等待 Client 1 完成所有 Set 操作）...'" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "echo ''" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "echo '💡 目的：验证 FDBus 广播缓存机制'" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "echo '   Client 3 启动后会立即收到所有历史广播（缓存）'" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "sleep 10" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "echo ''" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "echo '📱 启动 Client 3...（观察是否收到历史广播缓存）'" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "sleep 1" C-m
tmux send-keys -t "$SESSION_NAME:0.2" "$CLIENT_BIN" C-m

# ==================== Pane 3: 日志查看 ====================

tmux send-keys -t "$SESSION_NAME:0.3" "cd $PROJECT_ROOT" C-m
tmux send-keys -t "$SESSION_NAME:0.3" "clear" C-m
tmux send-keys -t "$SESSION_NAME:0.3" "echo '=== Pane 3: 日志监控 ==='" C-m
tmux send-keys -t "$SESSION_NAME:0.3" "echo ''" C-m
tmux send-keys -t "$SESSION_NAME:0.3" "sleep 2" C-m

# 实时查看 Server 日志
tmux send-keys -t "$SESSION_NAME:0.3" "echo '📋 实时查看 Server 日志：'" C-m
tmux send-keys -t "$SESSION_NAME:0.3" "tail -f $SERVER_LOG/*.INFO 2>/dev/null || echo '等待日志生成...'" C-m

# ==================== 设置 Pane 标题（使用状态行）====================

tmux select-pane -t "$SESSION_NAME:0.0" -T "Client 1 (操作)"
tmux select-pane -t "$SESSION_NAME:0.1" -T "Client 2 (广播)"
tmux select-pane -t "$SESSION_NAME:0.2" -T "Client 3 (缓存)"
tmux select-pane -t "$SESSION_NAME:0.3" -T "日志监控"

# ==================== 附加到会话 ====================

print_info "演示环境已准备完成！"
echo ""
print_info "=== 演示说明 ==="
echo "  • Pane 0 (左上): Client 1 - 执行 Get/Set 操作"
echo "  • Pane 1 (右上): Client 2 - 实时接收广播通知"
echo "  • Pane 2 (左下): Client 3 - 延迟启动，演示广播缓存"
echo "  • Pane 3 (右下): 实时查看 Server 日志"
echo ""
print_info "=== 操作提示 ==="
echo "  • 切换窗格: Ctrl+a + h/j/k/l (左/下/上/右)"
echo "  • 或使用:    Ctrl+a + 方向键"
echo "  • 或鼠标点击窗格直接切换"
echo "  • 退出会话: Ctrl+a + d (detach)"
echo "  • 关闭会话: 在每个 Client 输入 0 退出，然后执行 pkill name_server"
echo ""
print_info "正在附加到会话..."
sleep 2

# 选中 Pane 0（Client 1）作为初始焦点
tmux select-pane -t "$SESSION_NAME:0.0"

# 附加到会话
tmux attach-session -t "$SESSION_NAME"

# ==================== 清理（会话结束后执行）====================

print_info "演示结束，清理进程..."
pkill -f name_server 2>/dev/null
pkill -f "${SERVER_BIN}" 2>/dev/null
pkill -f "${CLIENT_BIN}" 2>/dev/null

print_info "演示脚本执行完毕"
