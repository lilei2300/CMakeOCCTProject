# 设置路径
set(SPDLOG_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/third_party/spdlog)
set(SPDLOG_LIBRARY ${SPDLOG_ROOT}/build/libspdlog.a)
set(SPDLOG_INCLUDE_DIR ${SPDLOG_ROOT}/include)

# 创建导入目标
add_library(spdlog::spdlog STATIC IMPORTED)

set_target_properties(spdlog::spdlog PROPERTIES
    IMPORTED_LOCATION ${SPDLOG_LIBRARY}
    INTERFACE_INCLUDE_DIRECTORIES ${SPDLOG_INCLUDE_DIR}
    # 关键定义
    INTERFACE_COMPILE_DEFINITIONS 
        "SPDLOG_COMPILED_LIB"
        "SPDLOG_NO_EXCEPTIONS"        # 可选优化
        "SPDLOG_NO_THREAD_ID"         # 可选优化
        "SPDLOG_FMT_EXTERNAL"         # 使用外部fmt库
)

# 链接fmt库（如果需要）
find_package(fmt REQUIRED)
target_link_libraries(spdlog::spdlog INTERFACE fmt::fmt)

# 链接到主目标
target_link_libraries(MachineDog PRIVATE spdlog::spdlog)
