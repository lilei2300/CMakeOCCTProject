#pragma once
#include <string>

namespace MyProject {
    class OndselSolverWrapper {
    public:
        static bool solveAssembly(const std::string& filePath);
    };
}