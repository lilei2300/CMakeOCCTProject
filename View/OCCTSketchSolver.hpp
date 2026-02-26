#pragma once

// --- 基础标准库 ---
#include <map>
#include <vector>
#include <string>
#include <iostream> // 用于 std::cerr

// --- OCCT 核心头文件 ---
#include <Standard.hxx>
#include <Standard_Type.hxx>
#include <Standard_Failure.hxx>
#include <Standard_Integer.hxx>
#include <Standard_Real.hxx>
#include <Standard_Boolean.hxx>

// --- OCCT 几何头文件 ---
#include <Geom2d_Point.hxx>
#include <Geom2d_CartesianPoint.hxx>
#include <Geom2d_Point.hxx>

// --- 用户自定义接口和类型 (假设这些在你项目的 Core/Include 中) ---
// 在实际项目中，请取消注释并包含正确的路径
// #include "ISketchSolver.hpp" 
// #include "SketchTypes.hpp" 

// ============================================================================
// 【临时定义】实际项目中请移除这部分，使用你现有的定义
// ============================================================================
using EntityId = int; // 或者 std::string

struct Point2D {
    double x;
    double y;
};

enum class ConstraintType {
    POINT_DISTANCE,
    HORIZONTAL,
    VERTICAL,
    PARALLEL,
    PERPENDICULAR,
    TANGENT,
    COINCIDENT
};

struct SketchConstraint {
    EntityId id1;
    EntityId id2; // 如果是单点约束（如固定点），id2 可以是 -1
    ConstraintType type;
    double value; // 距离值或角度值
};

class ISketchSolver {
public:
    virtual ~ISketchSolver() = default;
    virtual void AddPoint(EntityId id, double x, double y) = 0;
    virtual void AddConstraint(const SketchConstraint& c) = 0;
    virtual bool Solve(std::vector<Point2D>& solvedPoints) = 0;
    virtual void Clear() = 0;
};
// ============================================================================

// OCCT 前向声明 (避免包含过多头文件)
class ConstraintSolver; // 注意：OCCT 标准库中其实没有这个通用类，这里作为占位或自定义类
typedef Handle(ConstraintSolver) Handle_ConstraintSolver;

class OCCTSketchSolver : public ISketchSolver {
public:
    OCCTSketchSolver();
    ~OCCTSketchSolver() override;

    void AddPoint(EntityId id, double x, double y) override;
    void AddConstraint(const SketchConstraint& c) override;
    bool Solve(std::vector<Point2D>& solvedPoints) override;
    void Clear() override;

private:
    // 辅助函数：执行具体的求解逻辑 (需自行实现或调用第三方库)
    bool PerformNumericalSolve(std::vector<Point2D>& solvedPoints);

    // 存储点 ID 到 OCCT 几何点的映射
    std::map<EntityId, Handle(Geom2d_Point)> m_pointMap;

    // 存储约束数据 (因为 OCCT 没有统一的 Constraint 类，我们存数据结构)
    struct InternalConstraint {
        EntityId id1;
        EntityId id2;
        ConstraintType type;
        double value;
    };
    std::vector<InternalConstraint> m_constraints;

    // 标记是否已初始化
    bool m_isInitialized;
};