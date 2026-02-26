// CommandSystem.hpp
#pragma once

#include <memory>
#include <TDocStd_Document.hxx>
#include "ICommand.hpp"
#include "MyCADApplication.hpp"

class Params;


class CommandSystem {
public:

    //// 实例方法：管理文档和执行
    //void setActiveDocument(const Handle(TDocStd_Document)& doc);
    bool executeCommand(const std::string& commandName, const Params& params);
    void undo();
    void redo();

private:


   /* Handle(TDocStd_Document) myActiveDoc;*/
};