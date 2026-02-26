cmake_minimum_required(VERSION 3.16)
project(CMakeOCCTProject VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ========================
# 1. 正确设置 Qt6 路径
# ========================
set(QT_ROOT "D:/QT6/6.10.1/msvc2022_64")  # ← Qt 安装根目录
list(APPEND CMAKE_PREFIX_PATH "${QT_ROOT}")

# ========================
# 2. 设置 OCCT 路径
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

# ========================
# 3. 查找 Qt6
# ========================
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)

qt_standard_project_setup()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)



# ========================
# 4. 添加子目录和可执行文件
# ========================
add_subdirectory(view)
add_subdirectory(src/Support)
add_subdirectory(src/Core)
add_subdirectory(src/Data)
add_subdirectory(src/Tools)
add_subdirectory(src/Interaction)


# 使用 View/main.cpp 作为唯一入口文件，避免多重定义
add_executable(CMakeOCCTProject 
View/main.cpp
Resource.qrc
)

# ========================
# 5. 链接库
# ========================

# 链接：子模块库 + Qt + OCCT
target_link_libraries(CMakeOCCTProject PRIVATE
    ViewLib                    # ← 来自 view/ 子目录
        Qt6::Core 
        Qt6::Widgets
        Qt6::Gui 
        Qt6::Network
    ${OpenCASCADE_LIBRARIES}   # ← 自动包含所有 TKxxx 库
)


# ========================
# 6. 设置应用程序属性
# ========================
set_target_properties(CMakeOCCTProject PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)

# ========================
# 7. 【关键】自动部署 Qt 依赖（Windows）
# ========================
if(WIN32)
    # 确保 windeployqt 可用
    find_program(QT_WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_ROOT}/bin")
    if(QT_WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET CMakeOCCTProject POST_BUILD
            COMMAND "${QT_WINDEPLOYQT_EXECUTABLE}"
                "$<TARGET_FILE:CMakeOCCTProject>"
                --no-compiler-runtime  # 不复制 VC++ 运行库（由系统提供）
                # --debug               # 如果只部署 Debug 版本，可取消注释
                # --release             # 如果只部署 Release 版本，可取消注释
            COMMENT "Deploying Qt dependencies with windeployqt..."
        )
    else()
        message(WARNING "windeployqt not found! You may need to deploy Qt plugins manually.")
    endif()
endif()