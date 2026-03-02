#include "OndselSolverWrapper.hpp" // 你自己的头文件

// 直接包含 OndselSolver 的头文件，不需要写长长的相对路径
#include "ASMTAssembly.h" 
#include "CADSystem.h"
#include "System.h"

namespace MyProject {

    bool OndselSolverWrapper::solveAssembly(const std::string& filePath) {
        try {
            // 使用 MbD 命名空间 (根据 OndselSolver 的实际 namespace)
            auto assembly = MbD::ASMTAssembly::assemblyFromFile(filePath);

            if (!assembly) {
                return false;
            }

            // 运行求解
            // 注意：具体 API 调用需参考 OndselSolver 文档或 OndselSolverMain.cpp
            assembly->runDraggingLog("debug_log.txt");

            return true;
        }
        catch (const std::exception& e) {
            // 记录错误
            return false;
        }
    }

}