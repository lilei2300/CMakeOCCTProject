cmake_minimum_required(VERSION 3.16) # Qt 6 需要至少 CMake 3.16

project(CMakeOCCTProject VERSION 1.0.0 LANGUAGES CXX) # 指定使用 C++ 语言

set(CMAKE_CXX_STANDARD 17)# 使用 C++17 标准
set(CMAKE_CXX_STANDARD_REQUIRED ON)# 强制使用所指定的 C++ 标准

# 指定 Qt6 的安装路径
set(OpenCASCADE_DIR D:/OCC/OCCT-7_9_3/OCCT-7_9_3/INSTALL/cmake)  # 指向包含 OpenCASCADEConfig.cmake 的目录

find_package(OpenCASCADE REQUIRED)

# 查找 Qt6 库  
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
# 包含 Qt6 的 CMake 模块
qt_standard_project_setup()

# 启用自动处理功能
set(CMAKE_AUTOMOC ON)   # 自动处理 Q_OBJECT
set(CMAKE_AUTORCC ON)   # 自动处理 .qrc
set(CMAKE_AUTOUIC ON)   # 👈 关键！自动处理 .ui 文件


# 👇 关键：包含子目录，让 view/CMakeLists.txt 生效
add_subdirectory(view)

#添加可执行文件
add_executable(CMakeOCCTProject
    Resource.qrc
    main.cpp
  )


target_link_libraries(CMakeOCCTProject PRIVATE ViewLib)


  #注意QT6的模块命名方式与QT5不同，必须使用Qt6::Widgets等形式
target_link_libraries(CMakeOCCTProject PRIVATE Qt6::Widgets)


target_link_libraries(CMakeOCCTProject 
    PRIVATE
    TKernel
    TKFeat  #注意7.9.3版本的库名称是TKFeat
    TKMath
    TKDEOBJ
    TKDEIGES  #注意7.9.3版本的库名称是TKDEIGES不是TKIGES
    TKService
    TKV3d
    TKOpenGl
    TKBRep
    TKSTL
    TKVRML
    TKDESTEP    #注意7.9.3版本的库名称是TKDESTEP不是TKSTEP
    TKSTEPAttr
    TKSTEP209
    TKSTEPBase
    TKGeomBase
    TKGeomAlgo
    TKG3d
    TKG2d
    TKXSBase
    TKShHealing
    TKHLR
    TKTopAlgo
    TKMesh
    TKPrim
    TKCDF
    TKBool
    TKBO
    TKFillet
    TKOffset
    shell32

)
# 设置应用程序属性
set_target_properties(CMakeOCCTProject PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)