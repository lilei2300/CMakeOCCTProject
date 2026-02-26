#pragma once
#include "ISketchSolver.h"  // 包含你提供的抽象类头文件
#include <map>
#include <opencascade/handle.hxx>
#include <Geom2d/Geom2d_Point.hxx>
#include <Constraint/ConstraintSolver.hxx>
#include <Constraint/Constraint.hxx>

class OCCTSketchSolver : public ISketchSolver {
public:
    OCCTSketchSolver();
    ~OCCTSketchSolver() override;

    // 添加点实体 (初始猜测值)
    void AddPoint(EntityId id, double x, double y) override;

    // 添加约束
    void AddConstraint(const Constraint& c) override;

    // 执行求解
    bool Solve(std::vector<Point2D>& solvedPoints) override;

    // 清除所有数据
    void Clear() override;

private:
    // 将自定义约束类型转换为 OCCT 约束类型
    Standard_Integer ConvertToOCCTConstraintType(ConstraintType type);

    // 存储点 ID 到 OCCT 几何点的映射
    std::map<EntityId, Handle(Geom2d_Point)> m_pointMap;

    // OCCT 约束求解器核心
    Handle(ConstraintSolver) m_solver;

    // 存储添加的约束
    std::vector<Handle(Constraint)> m_constraints;
};