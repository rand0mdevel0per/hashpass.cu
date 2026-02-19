cmake_minimum_required(VERSION 3.18)
project(argon2_pow_miner VERSION 1.0.0 LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置 CUDA 标准
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_ARCHITECTURES 89)

# vcpkg toolchain
if(DEFINED ENV{VCPKG_ROOT})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

# 查找依赖
find_package(CURL REQUIRED)
find_package(jsoncpp CONFIG REQUIRED)
find_package(Threads REQUIRED)

# 查找 CUDA
find_package(CUDA REQUIRED)

# argon2-gpu 库路径
set(ARGON2_GPU_ROOT ${CMAKE_SOURCE_DIR}/argon2-gpu-lib)

# 包含目录
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${ARGON2_GPU_ROOT}/include
    ${ARGON2_GPU_ROOT}/ext/argon2/include
    ${CUDA_INCLUDE_DIRS}
)

# 链接目录
link_directories(
    ${ARGON2_GPU_ROOT}/build/Release
    ${ARGON2_GPU_ROOT}/build/ext/argon2/Release
)

# 源文件
set(SOURCES
    src/main.cpp
    src/miner.cpp
)

# 创建可执行文件
add_executable(argon2_pow_miner ${SOURCES})

# 链接库
target_link_libraries(argon2_pow_miner
    argon2-cuda
    argon2-gpu-common
    argon2
    CURL::libcurl
    JsonCpp::JsonCpp
    ${CMAKE_THREAD_LIBS_INIT}
    ${CUDA_LIBRARIES}
    cuda
)

# 如果是 Windows，添加 ws2_32
if(WIN32)
    target_link_libraries(argon2_pow_miner ws2_32)
endif()

# 编译选项
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_options(argon2_pow_miner PRIVATE -O3)
endif()

# 安装
install(TARGETS argon2_pow_miner DESTINATION bin)
