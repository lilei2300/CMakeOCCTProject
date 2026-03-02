# src/Tools/CMakeLists.txt

# ==================== 🔥 新增部分开始 ====================
# 1. 显式列出所有包含“自动注册逻辑”的源文件
# 编译器优化可能会丢弃未被显式引用的文件，这一步强制保留它们
set(COMMAND_REGISTRATION_SOURCES
    Commands/CreateBoxCommand.cpp
    # Commands/CreateCircleCommand.cpp  <-- 如果有更多命令，继续在这里添加
    # Commands/CreateLineCommand.cpp
)

# 2. 创建一个 OBJECT 库专门存放这些注册文件
if(NOT ${COMMAND_REGISTRATION_SOURCES} STREQUAL "")
    add_library(ToolsRegistrationObjects OBJECT ${COMMAND_REGISTRATION_SOURCES})

    # 3. 确保 OBJECT 库拥有和主库一样的编译环境 (Include 路径、依赖等)
    # 否则这些文件可能无法编译
    target_include_directories(ToolsRegistrationObjects PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/Include
        ${CMAKE_CURRENT_SOURCE_DIR}/Commands
        ${CMAKE_CURRENT_SOURCE_DIR}/Managers
        ${CMAKE_CURRENT_SOURCE_DIR}/Exchange
        ${CMAKE_CURRENT_SOURCE_DIR}/Analysis
    )

    target_link_libraries(ToolsRegistrationObjects PRIVATE
        Data
        Core
        Support
        Qt6::Core 
        Qt6::Xml
        ${OpenCASCADE_LIBRARIES} 
        ${VTK_LIBRARIES}
    )
endif()
# ==================== 🔥 新增部分结束 ====================


# 4. 收集所有源文件 (包括上面的注册文件，GLOB 会再次包含它们，这没关系)
file(GLOB_RECURSE TOOLS_SOURCES
    "Commands/*.cpp"
    "Managers/*.cpp"
    "Exchange/*.cpp"
    "Analysis/*.cpp"
)

file(GLOB_RECURSE TOOLS_HEADERS
    "*.hpp"
    "*.h"
)

# 5. 创建主静态库
add_library(Tools STATIC ${TOOLS_SOURCES} ${TOOLS_HEADERS})

target_include_directories(Tools
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/Commands
        ${CMAKE_CURRENT_SOURCE_DIR}/Managers
        ${CMAKE_CURRENT_SOURCE_DIR}/Exchange
        ${CMAKE_CURRENT_SOURCE_DIR}/Analysis
)

target_link_libraries(Tools
    PUBLIC
        Data        # 工具操作数据
        Core        # 工具可能直接调用几何算法
        Support     # 记录命令到撤销栈
        
        # 🔥 关键步骤：将 OBJECT 库链接到主库中
        # 这会强制链接器将 ToolsRegistrationObjects 中的所有 .obj 文件打包进 Tools.lib
        # 即使编译器认为它们“未被使用”，也会因为被显式链接而保留
        $<IF:$<TARGET_EXISTS:ToolsRegistrationObjects>,ToolsRegistrationObjects,>
        
    PRIVATE
        Qt6::Core 
        Qt6::Xml
        ${OpenCASCADE_LIBRARIES} 
        ${VTK_LIBRARIES}
)