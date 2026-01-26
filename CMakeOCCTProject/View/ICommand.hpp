// ICommand.hpp
#pragma once
#include <string>
#include <memory>
#include <TopoDS_Shape.hxx>

class Params; // 前向声明，避免包含开销

class ICommand {
public:
    virtual ~ICommand() = default;
    virtual void execute() = 0;
    virtual void undo() {}
    virtual std::string name() const = 0;
    virtual bool isUndoable() const { return false; }
    // 新增：返回命令产生的 OCCT 形状（可选）
    virtual TopoDS_Shape resultShape() const { return TopoDS_Shape(); }
};