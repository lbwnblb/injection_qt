cmake_minimum_required(VERSION 3.16)

project(injection_qt VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt 自动处理
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 查找 Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets)

# 可执行文件（直接引用子目录中的源码）
add_executable(injection_app
    injection_qt/injection_qt.cpp
    injection_qt/injection_qt.h
)

# 链接 Qt
target_link_libraries(injection_app PRIVATE Qt6::Widgets)

# Windows 下隐藏控制台窗口
if(WIN32)
    set_target_properties(injection_app PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()