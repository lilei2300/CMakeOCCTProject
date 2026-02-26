// ICommand.hpp
#pragma once
#include <string>
#include <memory>
#include <TopoDS_Shape.hxx>

class Params; // 前向声明，避免包含开销
class TDocStd_Document; // 前向声明，避免包含开销

class ICommand {
public:
    virtual ~ICommand() = default;
    // 绑定文档（可覆盖）
    virtual void bindDocument(const Handle(TDocStd_Document)&) {} // 默认空实现
    // 由 UI 注入参数（可覆盖）
    virtual void setParams(const Params& /*p*/) {}
    virtual bool execute() = 0;
    virtual void undo() {} ;
    virtual std::string name() const = 0;
    virtual bool isUndoable() const { return false; }
    // 新增：返回命令产生的 OCCT 形状（可选）
    virtual TopoDS_Shape resultShape() const { return TopoDS_Shape(); }
};