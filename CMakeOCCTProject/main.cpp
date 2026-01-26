#include "MainWindow.h"
#include <QApplication>

#include <memory>
#include "CommandRegistry.hpp"  // 获取注册表
#include "Params.hpp"           // 用于传参
#include <TopoDS_Shape.hxx>     // OCCT 类型（如果你用值语义，就不需要指针）



int main(int argc, char* argv[])
{
	QApplication a(argc,argv);
	MainWindow w;
	w.showMaximized();
	return a.exec();
}