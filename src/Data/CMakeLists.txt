# src/Data/CMakeLists.txt

file(GLOB_RECURSE DATA_SOURCES
    "Document/*.cpp"
    "Features/*.cpp"
    "Parameters/*.cpp"
    "Families/*.cpp"
)

file(GLOB_RECURSE DATA_HEADERS
    "*.hpp"
    "*.h"
)

add_library(Data STATIC ${DATA_SOURCES} ${DATA_HEADERS})

target_include_directories(Data
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/Document
        ${CMAKE_CURRENT_SOURCE_DIR}/Features
        ${CMAKE_CURRENT_SOURCE_DIR}/Parameters
        ${CMAKE_CURRENT_SOURCE_DIR}/Families
)

target_link_libraries(Data
    PUBLIC
        Core        # 数据层依赖内核层 (几何对象)
        Support     # 依赖事件/日志
    PRIVATE
         ${OpenCASCADE_LIBRARIES} 
)