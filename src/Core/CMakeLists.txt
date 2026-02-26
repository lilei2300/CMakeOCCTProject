# src/Core/CMakeLists.txt

# 1. 收集所有源文件 (.cpp)
# 使用 GLOB 自动收集子文件夹下的所有 cpp 文件，避免每次新增文件都修改 CMake
file(GLOB_RECURSE CORE_SOURCES 
    "${CMAKE_CURRENT_SOURCE_DIR}/Geometry/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Constraints/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpatialIndex/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Mesh/*.cpp"
    # 如果有 Core 根目录下的 cpp 也可以加在这里
)

# 2. 收集所有头文件 (主要用于 IDE 显示，非必须但推荐)
file(GLOB_RECURSE CORE_HEADERS 
    "${CMAKE_CURRENT_SOURCE_DIR}/Geometry/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Constraints/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpatialIndex/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Mesh/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Include/*.hpp"
)

# 3. 创建库 (STATIC 或 SHARED)
# 这里将把所有子文件夹的代码编译成一个库：libCore.a (Linux/Mac) 或 Core.lib (Windows)
add_library(Core STATIC ${CORE_SOURCES} ${CORE_HEADERS})

# 4. 设置包含目录 (Include Directories)
# PUBLIC: 意味着使用 Core 库的人也能访问 Include/ 目录
# PRIVATE: 只有 Core 内部编译时能访问内部子文件夹
target_include_directories(Core 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Include> # 对外暴露的接口目录
        $<INSTALL_INTERFACE:include>                           # 安装后的目录
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Geometry
        ${CMAKE_CURRENT_SOURCE_DIR}/Constraints
        ${CMAKE_CURRENT_SOURCE_DIR}/SpatialIndex
        ${CMAKE_CURRENT_SOURCE_DIR}/Mesh
        # 引入 OCCT 和 Support 的头文件 (假设 Support 已定义全局变量或别名)
        ${OCCT_INCLUDE_DIRS} 
        ${CMAKE_SOURCE_DIR}/src/Support/Include
)

# 5. 链接依赖库
# Core 依赖 OCCT 和 Support 层
target_link_libraries(Core 
    PUBLIC 
        Support  # 依赖支撑层
    PRIVATE 
        Qt6::Core 
        Qt6::Widgets
        Qt6::Gui 
        Qt6::Network
        ${OpenCASCADE_LIBRARIES}
)
