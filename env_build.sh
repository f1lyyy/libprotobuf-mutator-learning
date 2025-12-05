#!/bin/bash
set -e  # 遇到错误立即退出

# ==========================================
# 1. 安装基础依赖 (只需执行一次)
# ==========================================
echo "[+] Installing dependencies..."
sudo apt-get update || true
sudo apt-get install -y build-essential python3-dev automake cmake git flex bison libglib2.0-dev libpixman-1-dev python3-setuptools cargo libgtk-3-dev ninja-build clang-14

# ==========================================
# 2. 下载并编译 AFL++ (只需执行一次)
# ==========================================
if [ ! -d "./learning/AFLplusplus" ]; then
    echo "[+] Cloning AFL++..."
    git clone https://github.com/AFLplusplus/AFLplusplus.git ./learning/AFLplusplus
    echo "[+] Building AFL++..."
    cd ./learning/AFLplusplus
    make source-only
    cd ../..
else
    echo "[*] AFL++ already exists, skipping..."
fi

# ==========================================
# 3. 下载 libprotobuf-mutator (如果不存在)
# ==========================================
if [ ! -d "libprotobuf-mutator" ]; then
    echo "[+] Cloning libprotobuf-mutator..."
    git clone https://github.com/google/libprotobuf-mutator.git
else
    echo "[*] libprotobuf-mutator already exists."
fi

# ==========================================
# 4. 选择构建模式
# ==========================================
echo ""
echo "Select build mode for libprotobuf-mutator:"
echo "1) Static Mode (for learning 1, 2, 3) - No -fPIC"
echo "2) Shared Mode (for learning 4, 5) - With -fPIC and Shared Libs"
read -p "Enter choice [1 or 2]: " mode

cd libprotobuf-mutator
rm -rf build
mkdir -p build
cd build

if [ "$mode" == "1" ]; then
    echo "[+] Building in Static Mode (No -fPIC)..."
    cmake .. -GNinja \
        -DCMAKE_C_COMPILER=clang-14 \
        -DCMAKE_CXX_COMPILER=clang++-14 \
        -DCMAKE_BUILD_TYPE=Debug \
        -DLIB_PROTO_MUTATOR_DOWNLOAD_PROTOBUF=ON
elif [ "$mode" == "2" ]; then
    echo "[+] Building in Shared Mode (With -fPIC)..."
    cmake .. -GNinja \
        -DCMAKE_C_COMPILER=clang-14 \
        -DCMAKE_CXX_COMPILER=clang++-14 \
        -DCMAKE_BUILD_TYPE=Debug \
        -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
        -DBUILD_SHARED_LIBS=ON \
        -DLIB_PROTO_MUTATOR_DOWNLOAD_PROTOBUF=ON
else
    echo "Invalid choice. Exiting."
    exit 1
fi

ninja
echo "[+] Build complete!"