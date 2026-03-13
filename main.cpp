#include <QApplication>
#include <QIcon>
#include <QDebug>
#include <vtkAutoInit.h>
#include "mainwindow.h"

//窗口无法传入文件？————把所有关键步骤（文件路径、DCMTK 返回码、Qt 警告、异常信息）都写到一个日志文件，方便离线分析。
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QMutex>
#include <QtGlobal>
//
//// 全局日志函数
//void myMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg) {
//    static QMutex mutex;
//    QMutexLocker lock(&mutex);
//    QFile outFile("prostatevision_runtime.log");
//    outFile.open(QIODevice::Append | QIODevice::Text);
//    QTextStream ts(&outFile);
//    QString now = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
//    QString level;
//    switch (type) {
//    case QtDebugMsg: level = "DEBUG"; break;
//    case QtInfoMsg: level = "INFO"; break;
//    case QtWarningMsg: level = "WARN"; break;
//    case QtCriticalMsg: level = "CRIT"; break;
//    case QtFatalMsg: level = "FATAL"; break;
//    }
//    ts << now << " [" << level << "] " << msg << " (" << context.file << ":" << context.line << " " << context.function << ")\n";
//    outFile.close();
//    if (type == QtFatalMsg) abort();
//}
//
//// 在 main() 最开始处调用：
//qInstallMessageHandler(myMessageHandler);
////窗口无法传入文件？——————检查文件路径和访问权限

// --- paste this at the very top of main(), BEFORE creating QApplication ---
#include <fstream>
#include <iostream>



// 初始化 VTK 模块（保留你的原有模块初始化）
VTK_MODULE_INIT(vtkRenderingOpenGL2);
VTK_MODULE_INIT(vtkInteractionStyle);
VTK_MODULE_INIT(vtkRenderingFreeType);
VTK_MODULE_INIT(vtkRenderingVolumeOpenGL2);


int main(int argc, char* argv[])
{
    // 尝试写入日志，解决dicom无法输入的问题——地址为 D:\桌面\ProstateAI\logs
    const char* testDir1 = "D:/桌面/ProstateAI/logs";
    const char* testFile1 = "D:/桌面/ProstateAI/logs/test_write_basic.txt";

    // Try to create directory via system call (Windows)
    system("cmd /C mkdir \"D:\\桌面\ProstateAI\logs\" >nul 2>&1");

    std::ofstream of1(testFile1, std::ios::out | std::ios::trunc);
    if (of1.is_open()) {
        of1 << "basic test write: success\n";
        of1.close();
        std::cout << "WROTE: " << testFile1 << std::endl;
    }
    else {
        std::cout << "FAILED TO WRITE: " << testFile1 << std::endl;
    }

    // As fallback try TEMP folder
    const char* tmp = getenv("TEMP");
    if (tmp) {
        std::string tf = std::string(tmp) + "\\prostate_test_write.txt";
        std::ofstream oft(tf.c_str(), std::ios::out | std::ios::trunc);
        if (oft.is_open()) {
            oft << "temp write ok\n";
            oft.close();
            std::cout << "WROTE TEMP: " << tf << std::endl;
        }
        else {
            std::cout << "FAILED TEMP WRITE: " << tf << std::endl;
        }
    }
    else {
        std::cout << "TEMP env not set" << std::endl;
    }


    // 先创建 QApplication，确保在任何 GUI 对象之前初始化3
    QApplication a(argc, argv);

    // 可选：设置应用图标（与之前行为一致）
    a.setWindowIcon(QIcon("logo.ico"));

    // 创建主窗口（此时 QApplication 已存在）
    ProstateVision::gui::MainWindow w;
    w.setWindowTitle("穿针引腺");

    // *** 关键：QApplication 构造后、show() 之前做 VTK widget 的延迟初始化 ***
    // 该方法需要在 MainWindow 中实现（见下方 mainwindow.h / mainwindow.cpp 修改）
    w.initVTKWidgetsAfterQApp();

    // 显示主窗口并进入事件循环
    w.showMaximized();
    return a.exec();
}
