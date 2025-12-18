#!/bin/bash
# ============================================
# 清理构建脚本
# 清理所有 Debug/Release 构建目录
# ============================================

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# 项目根目录
PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SERVICE_DIR="${PROJECT_ROOT}/ServiceProject"
CLIENT_DIR="${PROJECT_ROOT}/ClientProject"

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}   Cleaning Build Directories${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""

# 清理函数
clean_directory() {
    local dir=$1
    if [[ -d "$dir" ]]; then
        echo -e "${YELLOW}Removing: ${dir}${NC}"
        rm -rf "$dir"
        echo -e "${GREEN}✅ Cleaned${NC}"
    else
        echo -e "${YELLOW}Directory not found: ${dir}${NC}"
    fi
}

# 清理 ServiceProject
echo -e "${YELLOW}Cleaning ServiceProject...${NC}"
clean_directory "${SERVICE_DIR}/build"
clean_directory "${SERVICE_DIR}/build-debug"
clean_directory "${SERVICE_DIR}/build-release"
echo ""

# 清理 ClientProject
echo -e "${YELLOW}Cleaning ClientProject...${NC}"
clean_directory "${CLIENT_DIR}/build"
clean_directory "${CLIENT_DIR}/build-debug"
clean_directory "${CLIENT_DIR}/build-release"
echo ""

# 清理其他临时文件
echo -e "${YELLOW}Cleaning temporary files...${NC}"
find "${PROJECT_ROOT}" -name "*.o" -delete 2>/dev/null || true
find "${PROJECT_ROOT}" -name "*.so" -delete 2>/dev/null || true
find "${PROJECT_ROOT}" -name "CMakeCache.txt" -delete 2>/dev/null || true
find "${PROJECT_ROOT}" -name "cmake_install.cmake" -delete 2>/dev/null || true

echo -e "${GREEN}✅ All build directories cleaned${NC}"
echo -e "${BLUE}========================================${NC}"
