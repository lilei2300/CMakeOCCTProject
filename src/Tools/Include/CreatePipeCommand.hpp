#pragma once
#include "ICommand.hpp"
#include "Params.hpp"
#include <TDocStd_Document.hxx>
#include <TopoDS_Shape.hxx>

class CreatePipeCommand : public ICommand {
public:
    CreatePipeCommand(); // 默认构造

    // 继承自 ICommand 的接口
    void bindDocument(const Handle(TDocStd_Document)& doc) override;
    void setParams(const Params& p) override;
    bool execute() override;
    bool isUndoable() const override;
    std::string name() const override;
    TopoDS_Shape resultShape() const override;

private:
    // 几何参数
    double myCenterX = 0.0;
    double myCenterY = 0.0;
    double myCenterZ = 0.0;

    // 可选终点（若提供则按 start->end 方向构造 pipe）
    double myEndX = 0.0;
    double myEndY = 0.0;
    double myEndZ = 0.0;
    bool   myHasEnd = false;

    double myRadius = 10.0;   // 圆管半径 (截面大小)
    double myHeight = 100.0;  // 圆管高度 (当未提供终点时作为长度)

    // 上下文与结果
    Handle(TDocStd_Document) myDoc;
    TopoDS_Shape myResult;
};