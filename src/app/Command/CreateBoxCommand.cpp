#include "CreateBoxCommand.hpp"
#include "Params.hpp"
#include <BRepPrimAPI_MakeBox.hxx>
#include <TNaming_Builder.hxx>
#include <TDataStd_Name.hxx>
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
}

bool CreateBoxCommand::execute() {
    if (myDoc.IsNull()) {
        std::cerr << "Error: No active document in CreateBoxCommand!" << std::endl;
        return false; // 失败
    }

    myDoc->NewCommand();
    TDF_Label label = myDoc->Main().NewChild();

    myResult = BRepPrimAPI_MakeBox(myDx, myDy, myDz).Shape();

//// Step 1: 创建线段路径（沿 X 轴）
//    gp_Pnt startPoint(0, 0, 0);
//    gp_Pnt endPoint(40, 0, 0);
//    TopoDS_Edge spineEdge = BRepBuilderAPI_MakeEdge(startPoint, endPoint);
//    TopoDS_Wire spineWire = BRepBuilderAPI_MakeWire(spineEdge);
//
//    // Step 2: 创建矩形截面 —— 在 YZ 平面（X=0），垂直于 X 轴路径
//    // 矩形尺寸：宽 4（Y: -2 ~ +2），高 2（Z: -1 ~ +1）
//    gp_Pnt p1(0, -2, -1);  // 注意：X=0！
//    gp_Pnt p2(0, 2, -1);
//    gp_Pnt p3(0, 2, 1);
//    gp_Pnt p4(0, -2, 1);
//
//    TopoDS_Edge e1 = BRepBuilderAPI_MakeEdge(p1, p2);
//    TopoDS_Edge e2 = BRepBuilderAPI_MakeEdge(p2, p3);
//    TopoDS_Edge e3 = BRepBuilderAPI_MakeEdge(p3, p4);
//    TopoDS_Edge e4 = BRepBuilderAPI_MakeEdge(p4, p1);
//
//    TopoDS_Wire profileWire = BRepBuilderAPI_MakeWire(e1, e2, e3, e4);
//    TopoDS_Face profileFace = BRepBuilderAPI_MakeFace(profileWire, true);
//
//    // Step 3: 扫掠（现在截面垂直于路径，结果正确）
//    BRepOffsetAPI_MakePipe pipeMaker(spineWire, profileFace);
//
//    if (!pipeMaker.IsDone()) {
//        throw std::runtime_error("Sweep failed!");
//    }
//
//myResult = pipeMaker.Shape(); 

    TNaming_Builder builder(label);
    builder.Generated(myResult);
    TDataStd_Name::Set(label, "Box");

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