///////////////////////////////////////////////////////////////////////////////
// ProstateAI - 前列腺图像分析系统
// FilesImporter类实现文件
// 负责并发导入DICOM文件，解析文件夹结构，管理导入过程
///////////////////////////////////////////////////////////////////////////////

#include <QApplication>          // Qt应用程序支持
#include <QtConcurrent/QtConcurrent> // Qt并发执行框架
#include "filesimporter.h"       // 对应头文件

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 启动导入器
// 功能：将工作状态设置为true，并启动工作线程
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::core::FilesImporter::startImporter()
{
    m_isWorking = true;  // 设置工作状态标志
    start();             // 启动线程执行
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 停止导入器
// 功能：等待并发操作完成，停止工作线程，清理资源
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::core::FilesImporter::stopImporter()
{
    // 等待文件夹解析任务完成
    m_futureFolders.waitForFinished();
    
    // 设置工作状态为false，结束run()循环
    m_isWorking = false;
    
    // 退出并等待线程结束
    quit();
    wait();
    
    // 清空文件路径和文件夹路径列表
    m_filesPaths.clear();
    m_foldersPaths.clear();
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 添加要导入的文件夹
// 参数：t_paths - 文件夹路径列表
// 功能：将文件夹路径添加到队列中，并启动并发解析任务
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::core::FilesImporter::addFolders(const QStringList& t_paths)
{
    // 设置等待光标，提示用户正在处理
    QApplication::setOverrideCursor(Qt::WaitCursor);
    
    // 线程安全地添加文件夹路径
    m_foldersMutex.lock();
    m_foldersPaths.append(t_paths);
    m_foldersMutex.unlock();
    
    // 等待之前的文件夹解析任务完成
    m_futureFolders.waitForFinished();
    
    // 启动新的并发任务解析文件夹
    m_futureFolders = QtConcurrent::run(parseFolders, this);
    
    // 连接任务完成信号到处理函数
    Q_UNUSED(connect(&m_futureWatcherFolders,
                     &QFutureWatcher<void>::finished, this,
                     &FilesImporter::parseFoldersFinished));
    
    // 设置Future到Watcher以监控任务进度
    m_futureWatcherFolders.setFuture(m_futureFolders);
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 线程运行函数
// 功能：在线程运行期间持续调用importFiles()方法处理文件
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::core::FilesImporter::run()
{
    // 线程主循环，只要处于工作状态就持续运行
    while (m_isWorking)
    {
        // 调用importFiles()方法处理文件导入
        importFiles();
        
    }
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 导入文件
// 功能：从队列中取出文件路径并导入，同时发出相应信号更新UI
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::core::FilesImporter::importFiles()
{
    // 当文件路径队列不为空且工作标志为true时，持续导入文件
    while (!m_filesPaths.empty() && m_isWorking)
    {
        m_filesMutex.lock(); // 加锁以保证线程安全
        
        // 使用核心控制器读取DICOM数据
        m_coreController->readData(m_filesPaths.front().toStdString());
        
        // 检查是否有新系列被添加
        if (newSeries())
        {
            // 发送信号添加新缩略图
            emit addNewThumbnail(m_coreController->getLastPatient(),
                                 m_coreController->getLastStudy(),
                                 m_coreController->getLastSeries(),
                                 m_coreController->getLastImage());
            
            // 发送信号填充显示部件
            emit populateWidget(m_coreController->getLastSeries(),
                                m_coreController->getLastImage());
            
            // 发送信号显示缩略图部件
            emit showThumbnailsWidget(true);
        }
        
        // 获取最后导入的图像
        auto* const lastImage = m_coreController->getLastImage();
        
        // 如果图像不是多帧图像，刷新滚动值
        if(lastImage && !lastImage->getIsMultiFrame())
        {
            emit refreshScrollValues(m_coreController->getLastSeries(),
                                     m_coreController->getLastImage());
        }
        
        // 从队列中移除已处理的文件路径
        m_filesPaths.pop_front();
        m_filesMutex.unlock(); // 解锁
    }
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 解析文件夹
// 参数：t_self - FilesImporter对象指针
// 功能：递归遍历文件夹中的所有文件，并将文件路径添加到处理队列
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::core::FilesImporter::parseFolders(FilesImporter* t_self)
{
    // 当文件夹路径队列不为空时，持续处理
    while (!t_self->m_foldersPaths.isEmpty())
    {
        // 获取一个文件夹路径
        t_self->m_foldersMutex.lock();
        QString folderPath = t_self->m_foldersPaths.front();
        
        // 创建目录迭代器，递归遍历所有文件
        QDirIterator it(folderPath, QDir::Files,
                        QDirIterator::Subdirectories);
        t_self->m_foldersMutex.unlock();
        
        // 遍历文件夹中的所有文件
        while (it.hasNext())
        {
            it.next(); // 获取下一个文件
            
            // 线程安全地将文件路径添加到处理队列
            t_self->m_filesMutex.lock();
            t_self->m_filesPaths.push_back(it.filePath());
            t_self->m_filesMutex.unlock();
        }
        
        // 从队列中移除已处理的文件夹路径
        t_self->m_foldersMutex.lock();
        t_self->m_foldersPaths.pop_front();
        t_self->m_foldersMutex.unlock();
    }
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 文件夹解析完成回调函数
// 功能：断开信号连接并恢复光标
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::core::FilesImporter::parseFoldersFinished() const
{
    // 断开信号连接，避免重复触发
    disconnect(&m_futureWatcherFolders,
               &QFutureWatcher<void>::finished, this,
               &FilesImporter::parseFoldersFinished);
    
    // 恢复正常光标，提示用户处理完成
    QApplication::restoreOverrideCursor();
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 检查是否有新系列添加
// 返回值：如果有新系列添加或有新的多帧图像添加，返回true
// 功能：判断是否需要更新UI显示
///////////////////////////////////////////////////////////////////////////////
bool ProstateVision::core::FilesImporter::newSeries() const
{
    // 条件1：有新系列添加
    // 条件2：有新图像添加且是多帧图像
    return m_coreController->newSeriesAdded() ||
           (m_coreController->newImageAdded() &&
           m_coreController->getLastImage()->getIsMultiFrame());
}
