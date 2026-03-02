cmake_minimum_required(VERSION 3.16)
project(CMakeOCCTProject VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ========================
# [新增] 0. 配置 OndselSolver 选项
# ========================
# 在添加子目录之前，强制关闭 OndselSolver 的独立 exe 和测试，
# 避免编译不必要的程序或依赖 Google Test。
set(ONDSELSOLVER_BUILD_EXE OFF CACHE BOOL "Build standalone exe" FORCE)
set(ONDSELSOLVER_BUILD_TESTS OFF CACHE BOOL "Build tests" FORCE)
# 根据你的需求选择共享库还是静态库 (Windows下默认OFF即静态，Unix默认ON即共享)
# set(ONDSELSOLVER_BUILD_SHARED OFF CACHE BOOL "Build shared library" FORCE) 

# ========================
# 1. 正确设置 Qt6 路径
# ========================
set(QT_ROOT "D:/QT6/6.10.1/msvc2022_64")
list(APPEND CMAKE_PREFIX_PATH "${QT_ROOT}")

# ========================
# 2. 设置 OCCT 和 VTK 路径
# ========================
set(VTK_DIR "E:/XIA/BUILD/lib/cmake/vtk-9.5")
find_package(VTK REQUIRED COMPONENTS
    CommonCore
    IOImage
    RenderingCore
    RenderingOpenGL2
)

set(OpenCASCADE_DIR "D:/OCC/OCCT-7_9_3/OCCT-7_9_3/INSTALL/cmake")
find_package(OpenCASCADE REQUIRED)

# ... (中间的 SelectMgr 检测代码保持不变) ...
find_path(SELECTMGR_ENTITYOWNER_HEADER
    NAMES SelectMgr_EntityOwner.hxx
    HINTS ${OpenCASCADE_INCLUDE_DIR} ${OpenCASCADE_DIR}
)
if(SELECTMGR_ENTITYOWNER_HEADER)
    message(STATUS "SelectMgr EntityOwner header found: ${SELECTMGR_ENTITYOWNER_HEADER}")
    set(SELECTMGR_ENTITYOWNER_FOUND TRUE CACHE BOOL "SelectMgr EntityOwner available")
else()
    message(STATUS "SelectMgr EntityOwner header NOT found; falling back to detected objects traversal.")
    set(SELECTMGR_ENTITYOWNER_FOUND FALSE CACHE BOOL "SelectMgr EntityOwner available")
endif()

find_path(STDSELECT_BREPOWNER_HEADER
    NAMES StdSelect_BRepOwner.hxx
    HINTS ${OpenCASCADE_INCLUDE_DIR} ${OpenCASCADE_DIR}
)
if(STDSELECT_BREPOWNER_HEADER)
    message(STATUS "StdSelect_BRepOwner header found: ${STDSELECT_BREPOWNER_HEADER}")
    set(STDSELECT_BREPOWNER_FOUND TRUE CACHE BOOL "StdSelect_BRepOwner available")
else()
    message(STATUS "StdSelect_BRepOwner header NOT found; will try selectable->AIS downcast fallback.")
    set(STDSELECT_BREPOWNER_FOUND FALSE CACHE BOOL "StdSelect_BRepOwner available")
endif()

# ========================
# 3. 查找 Qt6
# ========================
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Xml OpenGL OpenGLWidgets)

qt_standard_project_setup()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ========================
# 4. 添加子目录 (关键修改在这里)
# ========================

# [新增] 首先添加 OndselSolver
# 假设你把 OndselSolver 源码放在了项目根目录下的 third_party/OndselSolver 文件夹
# 如果直接放在根目录，则改为 add_subdirectory(OndselSolver)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/OndselSolver/CMakeLists.txt")
    message(STATUS "Adding OndselSolver from third_party...")
    add_subdirectory(third_party/OndselSolver)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/OndselSolver/CMakeLists.txt")
    message(STATUS "Adding OndselSolver from root...")
    add_subdirectory(OndselSolver)
else()
    message(FATAL_ERROR "OndselSolver source not found! Please clone it into 'third_party/OndselSolver' or root directory.")
endif()

# 只有在目标已存在时才进行链接，避免变量为空或目标未创建导致错误
if(DEFINED TARGET_PROJECT AND TARGET_PROJECT)
    if(TARGET ${TARGET_PROJECT})
        # 使用现代语义：PUBLIC / PRIVATE / INTERFACE 根据需要选择
        target_link_libraries(${TARGET_PROJECT} PUBLIC ${TARGET_LOGGER})
        # 在 add_executable/add_library(${TARGET_PROJECT} ...) 之后调用
        target_link_libraries(${TARGET_PROJECT} PUBLIC spdlog_header_only ${TARGET_LOGGER})
    else()
        message(WARNING "Target '${TARGET_PROJECT}' not found yet. Skipping target_link_libraries for ${TARGET_LOGGER}.")
    endif()
else()
    message(WARNING "CMake variable TARGET_PROJECT is not defined or empty. Skipping logger linking.")
endif()

# Debug 输出
message(STATUS "DEBUG: TARGET_PROJECT='${TARGET_PROJECT}', TARGET_LOGGER='${TARGET_LOGGER}'")

# 原有的子目录顺序保持不变
# 注意：如果你的 src/Core 或其他模块需要使用 OndselSolver，它们现在可以自动找到它了
add_subdirectory(src/Support)
add_subdirectory(src/Core)
add_subdirectory(src/Data)
add_subdirectory(src/Tools)
add_subdirectory(src/Interaction)
add_subdirectory(src/Application)
add_subdirectory(
    third_party/spdlog
  )
# View 目录现在将负责定义可执行文件
add_subdirectory(view)