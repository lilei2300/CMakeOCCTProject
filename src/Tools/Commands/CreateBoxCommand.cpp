#include "CreateBoxCommand.hpp"
#include "Params.hpp"
#include <BRepPrimAPI_MakeBox.hxx>
#include <TNaming_Builder.hxx>
#include <TNaming_NamedShape.hxx>
#include <TDataStd_Name.hxx>
#include <TCollection_ExtendedString.hxx>
#include <iostream>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <GeomAPI_PointsToBSpline.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepOffsetAPI_MakePipe.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <Geom_Line.hxx>
#include <BRepOffsetAPI_MakePipeShell.hxx>
#include <Geom_Circle.hxx>         // 定义 Geom_Circle
#include <Geom_TrimmedCurve.hxx>   // 定义 Geom_TrimmedCurve

CreateBoxCommand::CreateBoxCommand() = default;

void CreateBoxCommand::bindDocument(const Handle(TDocStd_Document)& doc) {
    myDoc = doc;
}

void CreateBoxCommand::setParams(const Params& p) {
    if (p.has("dx")) myDx = p.get<double>("dx");
    if (p.has("dy")) myDy = p.get<double>("dy");
    if (p.has("dz")) myDz = p.get<double>("dz");
    // 读取可选原点参数（默认 0）
    if (p.has("ox")) myOx = p.get<double>("ox");
    if (p.has("oy")) myOy = p.get<double>("oy");
    if (p.has("oz")) myOz = p.get<double>("oz");
}

bool CreateBoxCommand::execute() {
    if (myDoc.IsNull()) {
        std::cerr << "Error: No active document in CreateBoxCommand!" << std::endl;
        return false; // 失败
    }

    // 开始命令/事务（项目中使用 NewCommand/CommitCommand 的模式）
    myDoc->NewCommand();
    //后续要考虑怎么储存参数，怎么层级划分；

    TDF_Label label = myDoc->Main().NewChild();
    

    // 使用给定原点与尺寸创建盒子
    myResult = BRepPrimAPI_MakeBox(gp_Pnt(myOx, myOy, myOz), myDx, myDy, myDz).Shape();

    TNaming_Builder builder(label);
    builder.Generated(myResult);
    TDataStd_Name::Set(label, "Box");
    // 提交事务
    myDoc->CommitCommand();
    std::cout << "Box created in OCAF document." << std::endl;
    return true; // 成功
}

std::string CreateBoxCommand::name() const {
    return "CreateBoxCommand";
}

bool CreateBoxCommand::isUndoable() const {
    return true;
}

TopoDS_Shape CreateBoxCommand::resultShape() const {
    return myResult;
}