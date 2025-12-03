cmake_minimum_required(VERSION 3.10)

# 项目名称和版本
project(TagSentry VERSION 1.0)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 添加可执行文件
add_executable(tag_sentry main.cpp tag_sentry.cpp)

# 包含头文件目录
target_include_directories(tag_sentry PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# 安装目标
install(TARGETS tag_sentry DESTINATION bin)
install(FILES tag_sentry.h DESTINATION include)