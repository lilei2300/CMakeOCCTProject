# Application/CMakeLists.txt


# B. 定义可执行文件 (原根目录内容移至此)
# ========================
add_executable(CADProject
    application.cpp        
    Resource.qrc    # 资源文件也在当前目录下
 )


# 链接库：ViewLib + Qt + OCCT (+ VTK 如果需要的话)
target_link_libraries(CADProject 
PRIVATE
   # 自研库 (链接最上层 Interaction 即可，其他会传递依赖)
        Interaction
        Tools
        Data
        Core
        Support
 # Qt 组件 (确保 Network 被链接，用于 SingleApplication)
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Network
        Qt6::OpenGL
        Qt6::OpenGLWidgets
        ${OpenCASCADE_LIBRARIES} 
)
 
# ========================
# C. 设置应用程序属性
# ========================
set_target_properties(CADProject PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
    # 可选：设置输出目录，避免生成的 exe 散落在 build 目录深处
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# ========================
# D. 自动部署 Qt 依赖 (Windows)
# ========================
if(WIN32)
    # 只有当目标在本目录创建时才添加 POST_BUILD 命令（避免 CMake 报错）
    if(TARGET CADProject)
        # 重新查找 windeployqt，确保在子目录上下文中也能找到
        # 使用根目录定义的 QT_ROOT 或者重新查找
        find_program(QT_WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_ROOT}/bin")
        
        if(QT_WINDEPLOYQT_EXECUTABLE)
            add_custom_command(TARGET CADProject POST_BUILD
                COMMAND "${QT_WINDEPLOYQT_EXECUTABLE}"
                    "$<TARGET_FILE:CADProject>"
                    --no-compiler-runtime
                    # --debug 
                    # --release
                COMMENT "Deploying Qt dependencies for CADProject..."
            )
        else()
            message(WARNING "windeployqt not found in view directory context! Manual deployment required.")
        endif()
    endif()
endif()