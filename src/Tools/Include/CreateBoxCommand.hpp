// CreateBoxCommand.hpp
#pragma once
#include "ICommand.hpp"
#include "Params.hpp"
#include <TDocStd_Document.hxx>
#include <TopoDS_Shape.hxx>

class CreateBoxCommand : public ICommand {
public:
    CreateBoxCommand(); // 默认构造

    void bindDocument(const Handle(TDocStd_Document)& doc) override;
    void setParams(const Params& p) override;

    bool execute() override;
    bool isUndoable() const override;
    std::string name() const override;
    TopoDS_Shape resultShape() const override;

private:
    double myDx = 0.0, myDy = 0.0, myDz = 0.0;
    double myOx = 0.0, myOy = 0.0, myOz = 0.0; // 新增：盒子原点（起点）
    Handle(TDocStd_Document) myDoc;   // 文档上下文
    TopoDS_Shape myResult;            // 可选：缓存结果用于显示
};