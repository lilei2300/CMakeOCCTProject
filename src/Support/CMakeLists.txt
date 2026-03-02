# src/Support/CMakeLists.txt

# 1. 收集源文件
file(GLOB_RECURSE SUPPORT_SOURCES
    "EventBus/*.cpp"
    "UndoRedo/*.cpp"
    "Logging/*.cpp"
    "Config/*.cpp"
    "SingleInstance/*.cpp"   
)

# 2. 收集头文件 (用于 IDE 显示)
file(GLOB_RECURSE SUPPORT_HEADERS
    "*.hpp"
    "*.h"
)

# 3. 创建静态库
add_library(Support STATIC ${SUPPORT_SOURCES} ${SUPPORT_HEADERS})

# 4. 设置包含目录 (关键修改在这里)
target_include_directories(Support
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Include>
        $<INSTALL_INTERFACE:include>
        ${CMAKE_CURRENT_SOURCE_DIR}/SingleInstance   # <-- 改为 PUBLIC，供依赖目标使用
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# 5. 链接依赖
target_link_libraries(Support
    PUBLIC
        Qt6::Core           # 基础类型
        Qt6::Widgets
        Qt6::Gui 
        Qt6::Network
    PRIVATE
                # 单例必须依赖 Network (QLocalServer)
)