#pragma once
#include <vector>
#include <memory>

// 定义通用的几何实体 ID
using EntityId = int;

// 约束类型枚举
enum class ConstraintType {
    POINT_DISTANCE,   // 两点距离
    HORIZONTAL,       // 水平
    VERTICAL,         // 垂直
    PARALLEL,         // 平行
    PERPENDICULAR,    // 垂直
    TANGENT,          // 相切
    COINCIDENT,       // 重合
    // ... 其他类型
};

// 将项目层的约束结构体重命名为 SketchConstraint，避免与 OCCT 的 Constraint 冲突
struct SketchConstraint {
    ConstraintType type;
    EntityId id1;
    EntityId id2;
    double value; // 距离值或角度值，无量纲约束为 0
};

struct Point2D {
    double x, y;
};

// 求解器接口
class ISketchSolver {
public:
    virtual ~ISketchSolver() = default;

    // 添加点实体 (初始猜测值)
    virtual void AddPoint(EntityId id, double x, double y) = 0;

    // 添加约束 (使用 SketchConstraint)
    virtual void AddConstraint(const SketchConstraint& c) = 0;

    // 执行求解
    // 返回 true 表示收敛，false 表示无解或超时
    // solvedPoints 输出解算后的坐标
    virtual bool Solve(std::vector<Point2D>& solvedPoints) = 0;

    // 清除所有数据
    virtual void Clear() = 0;
};