// CreateBoxCommand.hpp
#pragma once
#include "ICommand.hpp"
#include <TopoDS_Shape.hxx>

class CreateBoxCommand : public ICommand {
    double dx_, dy_, dz_;
    TopoDS_Shape result_;  // 值语义，更安全
public:
    CreateBoxCommand(double dx, double dy, double dz);
    void execute() override;
    std::string name() const override;
    bool isUndoable() const override { return true; }

    // 重写基类接口，返回命令产生的形状（按值，与 ICommand::resultShape 签名一致）
    TopoDS_Shape resultShape() const override { return result_; }


};