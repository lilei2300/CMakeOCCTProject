#include "CreatePipeCommand.hpp"
#include "Params.hpp"
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepOffsetAPI_MakePipe.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx> // 备用方案
#include <Geom_Circle.hxx>
#include <Geom_Line.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <gp_Vec.hxx>
#include <gp_Ax2.hxx>
#include <TNaming_Builder.hxx>
#include <TDataStd_Name.hxx>
#include <iostream>

CreatePipeCommand::CreatePipeCommand() = default;

void CreatePipeCommand::bindDocument(const Handle(TDocStd_Document)& doc) {
    myDoc = doc;
}

void CreatePipeCommand::setParams(const Params& p) {
    // 读取圆心
    if (p.has("cx")) myCenterX = p.get<double>("cx");
    if (p.has("cy")) myCenterY = p.get<double>("cy");
    if (p.has("cz")) myCenterZ = p.get<double>("cz");

    // 读取可选终点
    if (p.has("ex") && p.has("ey") && p.has("ez")) {
        myEndX = p.get<double>("ex");
        myEndY = p.get<double>("ey");
        myEndZ = p.get<double>("ez");
        myHasEnd = true;
    } else {
        myHasEnd = false;
    }

    // 读取半径和高度（height 仅在未提供终点时使用）
    if (p.has("radius")) myRadius = p.get<double>("radius");
    if (p.has("height")) myHeight = p.get<double>("height");

    // 简单的参数校验
    if (myRadius <= 0.0) myRadius = 10.0;
    if (myHeight <= 0.0) myHeight = 100.0;
}

bool CreatePipeCommand::execute() {
    if (myDoc.IsNull()) {
        std::cerr << "Error: No active document in CreatePipeCommand!" << std::endl;
        return false;
    }

    myDoc->NewCommand();
    TDF_Label label = myDoc->Main().NewChild();

    try {
        // === 步骤 1: 定义路径 (Spine) ===
        gp_Pnt startPt(myCenterX, myCenterY, myCenterZ);
        gp_Pnt endPt;

        if (myHasEnd) {
            endPt = gp_Pnt(myEndX, myEndY, myEndZ);
        } else {
            endPt = gp_Pnt(myCenterX, myCenterY, myCenterZ + myHeight);
        }

        gp_Vec spineVec(startPt, endPt);
        double spineLen = spineVec.Magnitude();
        if (spineLen <= Precision::Confusion()) {
            std::cerr << "Error: Spine length too small." << std::endl;
            myDoc->AbortCommand();
            return false;
        }

        gp_Dir dir(spineVec);
        Handle(Geom_Line) line = new Geom_Line(startPt, dir);
        Handle(Geom_TrimmedCurve) spineCurve = new Geom_TrimmedCurve(line, 0.0, spineLen);

        TopoDS_Edge spineEdge = BRepBuilderAPI_MakeEdge(spineCurve).Edge();
        TopoDS_Wire spineWire = BRepBuilderAPI_MakeWire(spineEdge).Wire();

        if (spineWire.IsNull()) {
            std::cerr << "Error: Failed to create spine wire." << std::endl;
            myDoc->AbortCommand();
            return false;
        }

        // === 步骤 2: 定义截面 (Profile) ===
        gp_Ax2 axis(startPt, dir);
        Handle(Geom_Circle) circle = new Geom_Circle(axis, myRadius);

        TopoDS_Edge profileEdge = BRepBuilderAPI_MakeEdge(circle).Edge();
        TopoDS_Wire profileWire = BRepBuilderAPI_MakeWire(profileEdge).Wire();

        if (profileWire.IsNull()) {
            std::cerr << "Error: Failed to create profile wire." << std::endl;
            myDoc->AbortCommand();
            return false;
        }

        // === 步骤 3: 扫掠 (Pipe) ===
        BRepOffsetAPI_MakePipe pipeMaker(spineWire, profileWire);
        pipeMaker.Build();

        if (!pipeMaker.IsDone()) {
            std::cerr << "Error: Pipe construction failed." << std::endl;
            myDoc->AbortCommand();
            return false;
        }

        myResult = pipeMaker.Shape();

        // === 步骤 4: 存入 OCAF ===
        TNaming_Builder builder(label);
        builder.Generated(myResult); // 使用 Generated

        // 生成一个友好的名字
        std::string nameStr = "Pipe_R" + std::to_string(myRadius) + "_L" + std::to_string(spineLen);
        TDataStd_Name::Set(label, nameStr.c_str());

        myDoc->CommitCommand();
        std::cout << "Pipe created successfully." << std::endl;
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "Exception in CreatePipeCommand: " << e.what() << std::endl;
        myDoc->AbortCommand();
        return false;
    }
}

std::string CreatePipeCommand::name() const {
    return "CreatePipeCommand";
}

bool CreatePipeCommand::isUndoable() const {
    return true;
}

TopoDS_Shape CreatePipeCommand::resultShape() const {
    return myResult;
}