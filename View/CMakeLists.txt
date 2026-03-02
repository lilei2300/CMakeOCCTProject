# view/CMakeLists.txt

# ========================
# A. 定义静态库 ViewLib (原有内容)
# ========================
qt_add_library(ViewLib STATIC
    MainWindow.cpp
    OcctWindow.cpp
    View.cpp
    CommandRegistry.cpp
    CreateBoxCommand.cpp
    CommandSystem.cpp
    CommandInitializer.cpp
    SyncDocumentToAISCommand.cpp
    MyCADApplication.cpp
    SingleApplication.cpp
    LinearBoxTool.cpp
    OCCTSketchSolver.cpp
)

target_include_directories(ViewLib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(ViewLib PRIVATE 
    Qt6::Core 
    Qt6::Widgets
    Qt6::Gui 
    Qt6::Network
    ${OpenCASCADE_LIBRARIES} # 继承自根目录的全局变量
)

# ========================
# B. 定义可执行文件 (原根目录内容移至此)
# ========================
add_executable(CMakeOCCTProject 
    main.cpp        # 假设 main.cpp 在当前 view 目录下
    Resource.qrc    # 资源文件也在当前目录下
)

# 链接库：ViewLib + Qt + OCCT (+ VTK 如果需要的话)
target_link_libraries(CMakeOCCTProject PRIVATE
    ViewLib
    Qt6::Core 
    Qt6::Widgets
    Qt6::Gui 
    Qt6::Network
    ${OpenCASCADE_LIBRARIES}
    ${VTK_LIBRARIES} # 如果视图层用到了 VTK，建议加上
)

# ========================
# C. 设置应用程序属性
# ========================
set_target_properties(CMakeOCCTProject PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
    # 可选：设置输出目录，避免生成的 exe 散落在 build 目录深处
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# ========================
# D. 自动部署 Qt 依赖 (Windows)
# ========================
if(WIN32)
    # 重新查找 windeployqt，确保在子目录上下文中也能找到
    # 使用根目录定义的 QT_ROOT 或者重新查找
    find_program(QT_WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_ROOT}/bin")
    
    if(QT_WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET CMakeOCCTProject POST_BUILD
            COMMAND "${QT_WINDEPLOYQT_EXECUTABLE}"
                "$<TARGET_FILE:CMakeOCCTProject>"
                --no-compiler-runtime
                # --debug 
                # --release
            COMMENT "Deploying Qt dependencies for CMakeOCCTProject..."
        )
    else()
        message(WARNING "windeployqt not found in view directory context! Manual deployment required.")
    endif()
endif()