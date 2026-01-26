// CreateBoxCommand.cpp
#include "CreateBoxCommand.hpp"
#include "Params.hpp"
#include <BRepPrimAPI_MakeBox.hxx>

CreateBoxCommand::CreateBoxCommand(double dx, double dy, double dz)
    : dx_(dx), dy_(dy), dz_(dz) {
}

void CreateBoxCommand::execute() {
    result_ = BRepPrimAPI_MakeBox(dx_, dy_, dz_).Shape();
}

std::string CreateBoxCommand::name() const {
    return "CreateBox";
}
