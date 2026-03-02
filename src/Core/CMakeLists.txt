# src/Core/CMakeLists.txt

# ========================
# 1. 收集所有源文件 (.cpp)
# ========================
file(GLOB_RECURSE CORE_SOURCES 
    "${CMAKE_CURRENT_SOURCE_DIR}/Geometry/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Constraints/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpatialIndex/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Mesh/*.cpp"
)


# ========================
# 2. 收集所有头文件 (用于 IDE 显示)
# ========================
file(GLOB_RECURSE CORE_HEADERS 
    "${CMAKE_CURRENT_SOURCE_DIR}/Geometry/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Constraints/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SpatialIndex/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Mesh/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Include/*.hpp"
)

# ========================
# 3. 创建静态库
# ========================
add_library(Core STATIC ${CORE_SOURCES} ${CORE_HEADERS})

# ========================
# 4. 设置包含目录
# ========================
target_include_directories(Core 
    PUBLIC 
        # 对外只暴露 Include/ 目录
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        # 内部实现目录
        ${CMAKE_CURRENT_SOURCE_DIR}/Geometry
        ${CMAKE_CURRENT_SOURCE_DIR}/SpatialIndex
        ${CMAKE_CURRENT_SOURCE_DIR}/Mesh
        ${CMAKE_CURRENT_SOURCE_DIR}/Constraints
        ${CMAKE_SOURCE_DIR}/third_party/OndselSolver/OndselSolver
)

# ========================
# 5. 链接依赖库
# ========================
target_link_libraries(Core 
    PUBLIC 
        Support  # 依赖支撑层
    PRIVATE 
        ${OpenCASCADE_LIBRARIES} 
        ${VTK_LIBRARIES}
        OndselSolver
)
