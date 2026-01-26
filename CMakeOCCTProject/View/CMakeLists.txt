
qt_add_library(ViewLib STATIC
    MainWindow.cpp
    OcctWindow.cpp
    View.cpp
    CommandRegistry.cpp
    CreateBoxCommand.cpp
    CommandsRegistrar.cpp
)

target_include_directories(ViewLib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})



#  注意QT6的模块命名方式与QT5不同，必须使用Qt6::Widgets等形式
target_link_libraries(ViewLib PRIVATE 
        Qt6::Core 
        Qt6::Widgets
        Qt6::Gui )
        #链接OpenCASCADE库
target_link_libraries(ViewLib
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
