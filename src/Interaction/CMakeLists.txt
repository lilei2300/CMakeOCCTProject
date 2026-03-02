# src/Interaction/CMakeLists.txt

# 1. 收集源文件 (🔥 修正：匹配真实的文件夹结构)
file(GLOB_RECURSE Interaction_SOURCES
    "Controllers/*.cpp"
    "Widgets/*.cpp"          # 👈 请确认你的文件夹名是 Widgets 还是 ViewportWidgets
    "Builders/*.cpp"         # 👈 如果有 CommandActionBuilder.cpp，确保这里有
    "Actions/*.cpp"        # 👈 如果没有 Actions 文件夹，请注释掉
    "Renderers/*.cpp"
)

# Explicitly include SnapTool.cpp to ensure CMake picks it up after edits
list(APPEND Interaction_SOURCES "Controllers/SnapTool.cpp")
list(APPEND Interaction_SOURCES "Controllers/SelectionFilter.cpp")

# 2. 收集头文件 (用于 IDE 显示)
file(GLOB_RECURSE Interaction_HEADERS
    "*.hpp"
    "*.h"
)

# 3. 创建静态库
add_library(Interaction STATIC ${Interaction_SOURCES} ${Interaction_HEADERS})

# 4. 设置包含目录
target_include_directories(Interaction
    PUBLIC
        # 暴露本层的公共接口
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Include>
        $<INSTALL_INTERFACE:include>
        
        # 🔥 修正：不要硬编码 SingleInstance 路径，而是通过链接库传递
        # 如果 Interaction 内部需要用 SingleApplication.h，放在 PRIVATE 里即可
        
    PRIVATE
        # 本层内部目录
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/Controllers
        ${CMAKE_CURRENT_SOURCE_DIR}/Widgets
        ${CMAKE_CURRENT_SOURCE_DIR}/Builders
        ${CMAKE_CURRENT_SOURCE_DIR}/Renderers
        
        # 🔥 关键：显式添加依赖层的 Include 目录 (防止找不到 CommandSystem.hpp 等)
        ${CMAKE_SOURCE_DIR}/src/Tools/Include
        ${CMAKE_SOURCE_DIR}/src/Data/Include
        ${CMAKE_SOURCE_DIR}/src/Core/Include
        ${CMAKE_SOURCE_DIR}/src/Support/Include
        

)

# 5. 链接依赖 (🔥 修正：补全缺失的 Qt 模块和业务库)
target_link_libraries(Interaction
    PUBLIC
        # Qt 基础 (Core, Gui, Widgets 是铁三角，缺一不可)
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        
        # 业务逻辑库 (必须链接，否则报 LNK2019 错误)
        Tools
        Data
        Core
        Support
        
    PRIVATE
        # 网络 (SingleApplication 依赖)
        Qt6::Network
        
        # OpenGL (CadViewWidget 依赖)
        Qt6::OpenGL
        Qt6::OpenGLWidgets
        
        # OCCT & VTK
        ${OpenCASCADE_LIBRARIES} 
        ${VTK_LIBRARIES}
        
)

# 6. MSVC 特殊设置 (防止中文乱码)
if(MSVC)
    target_compile_options(Interaction PRIVATE /utf-8)
endif()

if(SELECTMGR_ENTITYOWNER_FOUND)
    target_compile_definitions(Interaction PRIVATE SELECTMGR_ENTITYOWNER_FOUND=1)
endif()
if(STDSELECT_BREPOWNER_FOUND)
    target_compile_definitions(Interaction PRIVATE STDSELECT_BREPOWNER_FOUND=1)
endif()