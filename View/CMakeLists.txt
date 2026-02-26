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


#  注意QT6的模块命名方式与QT5不同，必须使用Qt6::Widgets等形式
target_link_libraries(ViewLib PRIVATE 
        Qt6::Core 
        Qt6::Widgets
        Qt6::Gui 
        Qt6::Network
)
# 注意：OpenCASCADE_LIBRARIES 在根目录已定义，子目录可直接使用
target_link_libraries(ViewLib PRIVATE
    ${OpenCASCADE_LIBRARIES}
)