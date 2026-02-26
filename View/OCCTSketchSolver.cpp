#include "OCCTSketchSolver.h"
#include <opencascade/Standard_NullObject.hxx>
#include <opencascade/Standard_Failure.hxx>
#include <Geom2d/Geom2d_CartesianPoint.hxx>
#include <Constraint/Constraint_PointDistance.hxx>
#include <Constraint/Constraint_Horizontal.hxx>
#include <Constraint/Constraint_Vertical.hxx>
#include <Constraint/Constraint_Parallel.hxx>
#include <Constraint/Constraint_Perpendicular.hxx>
#include <Constraint/Constraint_Tangent.hxx>
#include <Constraint/Constraint_Coincident.hxx>

OCCTSketchSolver::OCCTSketchSolver() {
    // 初始化 OCCT 约束求解器
    m_solver = new ConstraintSolver();
}

OCCTSketchSolver::~OCCTSketchSolver() {
    Clear();
}

void OCCTSketchSolver::AddPoint(EntityId id, double x, double y) {
    // 创建 OCCT 2D 点对象
    Handle(Geom2d_CartesianPoint) occtPoint = new Geom2d_CartesianPoint(x, y);

    // 存储点映射关系
    m_pointMap[id] = occtPoint;

    // 将点添加到求解器中
    m_solver->AddGeometry(occtPoint);
}

Standard_Integer OCCTSketchSolver::ConvertToOCCTConstraintType(ConstraintType type) {
    // 映射自定义约束类型到 OCCT 约束类型常量
    switch (type) {
    case ConstraintType::POINT_DISTANCE:    return Constraint_PointDistance::Type();
    case ConstraintType::HORIZONTAL:        return Constraint_Horizontal::Type();
    case ConstraintType::VERTICAL:          return Constraint_Vertical::Type();
    case ConstraintType::PARALLEL:          return Constraint_Parallel::Type();
    case ConstraintType::PERPENDICULAR:     return Constraint_Perpendicular::Type();
    case ConstraintType::TANGENT:           return Constraint_Tangent::Type();
    case ConstraintType::COINCIDENT:        return Constraint_Coincident::Type();
    default: throw Standard_Failure("Unsupported constraint type");
    }
}

void OCCTSketchSolver::AddConstraint(const Constraint& c) {
    // 检查实体 ID 是否存在
    if (m_pointMap.find(c.id1) == m_pointMap.end() ||
        m_pointMap.find(c.id2) == m_pointMap.end()) {
        throw Standard_NullObject("Entity ID not found in point map");
    }

    // 获取对应的 OCCT 几何对象
    Handle(Geom2d_Point) geom1 = m_pointMap[c.id1];
    Handle(Geom2d_Point) geom2 = m_pointMap[c.id2];

    // 创建 OCCT 约束对象
    Handle(Constraint) constraint = new Constraint(
        ConvertToOCCTConstraintType(c.type),
        geom1,
        geom2,
        c.value  // 约束值（距离/角度等）
    );

    // 添加约束到求解器
    m_solver->AddConstraint(constraint);
    m_constraints.push_back(constraint);
}

bool OCCTSketchSolver::Solve(std::vector<Point2D>& solvedPoints) {
    try {
        // 清空输出结果
        solvedPoints.clear();

        // 设置求解参数（迭代次数、收敛精度等）
        m_solver->SetMaxIterations(1000);
        m_solver->SetTolerance(1e-6);

        // 执行求解
        Standard_Boolean isConverged = m_solver->Solve();

        if (isConverged) {
            // 将求解结果转换为自定义 Point2D 格式
            for (const auto& pair : m_pointMap) {
                Handle(Geom2d_Point) point = pair.second;
                Point2D p;
                p.x = point->X();
                p.y = point->Y();
                solvedPoints.push_back(p);
            }
            return true;
        }
        else {
            return false;
        }
    }
    catch (const Standard_Failure& e) {
        // 捕获 OCCT 异常并返回求解失败
        std::cerr << "Solve failed: " << e.GetMessageString() << std::endl;
        return false;
    }
}

void OCCTSketchSolver::Clear() {
    // 清空求解器
    m_solver->Clear();

    // 清空点映射
    m_pointMap.clear();

    // 清空约束列表
    m_constraints.clear();
}