#!/bin/bash
# ============================================
# 一键构建脚本 - Service & Client
# 支持 Debug/Release 模式
# ============================================

set -e  # 遇到错误立即退出

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 项目根目录
PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SERVICE_DIR="${PROJECT_ROOT}/ServiceProject"
CLIENT_DIR="${PROJECT_ROOT}/ClientProject"

# 默认构建类型
BUILD_TYPE="${1:-Debug}"

# 验证构建类型
if [[ "$BUILD_TYPE" != "Debug" && "$BUILD_TYPE" != "Release" ]]; then
    echo -e "${RED}❌ Error: Invalid build type '$BUILD_TYPE'${NC}"
    echo -e "${YELLOW}Usage: $0 [Debug|Release]${NC}"
    echo -e "${YELLOW}Example:${NC}"
    echo -e "  $0           # Build in Debug mode (default)"
    echo -e "  $0 Debug     # Build in Debug mode"
    echo -e "  $0 Release   # Build in Release mode"
    exit 1
fi

# 构建目录
BUILD_DIR_SUFFIX=$(echo "$BUILD_TYPE" | tr '[:upper:]' '[:lower:]')
SERVICE_BUILD_DIR="${SERVICE_DIR}/build-${BUILD_DIR_SUFFIX}"
CLIENT_BUILD_DIR="${CLIENT_DIR}/build-${BUILD_DIR_SUFFIX}"

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}   FDBus IPC Project Build Script${NC}"
echo -e "${BLUE}========================================${NC}"
echo -e "${GREEN}Build Type:${NC} ${BUILD_TYPE}"
echo -e "${GREEN}Project Root:${NC} ${PROJECT_ROOT}"
echo ""

# ============================================
# 函数：构建项目
# 参数: $1=项目名称, $2=项目目录, $3=构建目录
# ============================================
build_project() {
    local project_name=$1
    local project_dir=$2
    local build_dir=$3
    
    echo -e "${YELLOW}----------------------------------------${NC}"
    echo -e "${YELLOW}Building ${project_name}...${NC}"
    echo -e "${YELLOW}----------------------------------------${NC}"
    
    # 创建构建目录
    mkdir -p "${build_dir}"
    cd "${build_dir}"
    
    # CMake 配置
    echo -e "${GREEN}[1/3] Running CMake...${NC}"
    cmake -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" .. || {
        echo -e "${RED}❌ CMake configuration failed for ${project_name}${NC}"
        exit 1
    }
    
    # 编译
    echo -e "${GREEN}[2/3] Compiling...${NC}"
    make -j$(nproc) || {
        echo -e "${RED}❌ Compilation failed for ${project_name}${NC}"
        exit 1
    }
    
    # Release模式：strip符号
    if [[ "$BUILD_TYPE" == "Release" ]]; then
        echo -e "${GREEN}[3/3] Stripping symbols...${NC}"
        if [[ "$project_name" == "ServiceProject" ]]; then
            strip server 2>/dev/null || true
            strip libtraining.so 2>/dev/null || true
        else
            strip client 2>/dev/null || true
        fi
    else
        echo -e "${GREEN}[3/3] Debug symbols preserved${NC}"
    fi
    
    echo -e "${GREEN}✅ ${project_name} build completed${NC}"
    echo ""
}

# ============================================
# 构建 ServiceProject
# ============================================
build_project "ServiceProject" "${SERVICE_DIR}" "${SERVICE_BUILD_DIR}"

# ============================================
# 构建 ClientProject
# ============================================
build_project "ClientProject" "${CLIENT_DIR}" "${CLIENT_BUILD_DIR}"

# ============================================
# 构建总结
# ============================================
echo -e "${BLUE}========================================${NC}"
echo -e "${GREEN}✅ All builds completed successfully!${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""
echo -e "${YELLOW}📦 Build Artifacts:${NC}"
echo -e "  Service:"
echo -e "    - Executable: ${SERVICE_BUILD_DIR}/server"
echo -e "    - Library:    ${SERVICE_BUILD_DIR}/libtraining.so"
echo -e "    - Tests:      ${SERVICE_BUILD_DIR}/test_*"
echo -e "  Client:"
echo -e "    - Executable: ${CLIENT_BUILD_DIR}/client"
echo ""

if [[ "$BUILD_TYPE" == "Debug" ]]; then
    echo -e "${YELLOW}🐛 Debug Mode:${NC}"
    echo -e "  - Debugging enabled (use gdb)"
    echo -e "  - Example: gdb ${SERVICE_BUILD_DIR}/server"
    echo -e "  - Example: gdb ${CLIENT_BUILD_DIR}/client"
elif [[ "$BUILD_TYPE" == "Release" ]]; then
    echo -e "${YELLOW}🚀 Release Mode:${NC}"
    echo -e "  - Optimized for performance"
    echo -e "  - Symbols stripped"
    
    # 显示文件大小
    if command -v du &> /dev/null; then
        echo ""
        echo -e "${YELLOW}📊 Binary Sizes:${NC}"
        du -h "${SERVICE_BUILD_DIR}/server" 2>/dev/null | awk '{print "  Server: " $1}'
        du -h "${SERVICE_BUILD_DIR}/libtraining.so" 2>/dev/null | awk '{print "  Library: " $1}'
        du -h "${CLIENT_BUILD_DIR}/client" 2>/dev/null | awk '{print "  Client: " $1}'
    fi
fi

echo ""
echo -e "${YELLOW}🎯 Quick Start:${NC}"
echo -e "  1. Start server: ${SERVICE_BUILD_DIR}/server"
echo -e "  2. Start client: ${CLIENT_BUILD_DIR}/client"
echo ""
echo -e "${BLUE}========================================${NC}"
