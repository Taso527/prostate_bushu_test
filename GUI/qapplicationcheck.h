#ifndef QAPPLICATIONCHECK_H
#define QAPPLICATIONCHECK_H

#include <QCoreApplication>
#include <QDebug>
#include <QDateTime>
#include <QFile>
#include <QTextStream>

namespace ProstateVision::util
{
    /**
     * @brief 检测QApplication是否已初始化的工具类
     */
    class QApplicationChecker
    {
    public:
        /**
         * @brief 检查QApplication是否已初始化
         * @param callerInfo 调用者信息，用于记录日志
         * @return true如果QApplication已初始化，否则false
         */
        static bool checkQApplicationInitialized(const char* callerInfo)
        {
            bool isInitialized = QCoreApplication::instance() != nullptr;
            
            // 记录状态到文件
            logStatus(isInitialized, callerInfo);
            
            // 如果QApplication未初始化，输出警告
            if (!isInitialized) {
                qWarning() << "警告:" << callerInfo << "在QApplication创建之前被调用";
            }
            
            return isInitialized;
        }
    
    private:
        /**
         * @brief 记录检查状态到文件
         */
        static void logStatus(bool isInitialized, const char* callerInfo)
        {
            static bool logFileInitialized = false;
            static QString logFileName;
            
            // 初始化日志文件名
            if (!logFileInitialized) {
                QDateTime now = QDateTime::currentDateTime();
                logFileName = QString("status_%1.txt")
                    .arg(now.toString("yyyyMMdd_HHmmss"));
                logFileInitialized = true;
            }
            
            // 写入日志
            QFile file(logFileName);
            if (file.open(QIODevice::Append | QIODevice::Text)) {
                QTextStream out(&file);
                out << QDateTime::currentDateTime().toString("HH:mm:ss.zzz") 
                    << " | " << (isInitialized ? "QApplication已初始化" : "QApplication未初始化") 
                    << " | 调用者: " << callerInfo << "\n";
                file.close();
            }
        }
    };
}

#endif // QAPPLICATIONCHECK_H