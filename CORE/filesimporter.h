#ifndef FILESIMPORTER_H
#define FILESIMPORTER_H

#include <deque>  // 双端队列
#include <qfuture.h>  // Qt库中用于处理异步操作的头文件
#include <qfuturewatcher.h>  // Qt库中用于监视异步操作的头文件
#include <qmutex.h>  // Qt库中用于多线程同步的互斥量头文件
#include <QThread>  // Qt库中的线程类
#include "corecontroller.h"

namespace ProstateVision::core
{
    /**
     * @brief 文件导入器类
     * 
     * 负责异步加载和处理DICOM文件，管理文件路径队列，并在后台线程中执行文件处理操作
     */
    class FilesImporter final : public QThread
    {
        Q_OBJECT

    public:
        /**
         * @brief 构造函数
         * @param parent 父对象指针
         */
        explicit FilesImporter(QObject* parent) : QThread(Q_NULLPTR),
            m_coreController(std::make_unique<CoreController>()) {}
            
        /**
         * @brief 析构函数
         */
        ~FilesImporter() = default;

        /**
         * @brief 启动导入器线程
         */
        void startImporter();
        
        /**
         * @brief 停止导入器线程
         */
        void stopImporter();
        
        /**
         * @brief 添加要导入的文件夹路径
         * @param t_paths 文件夹路径列表
         */
        void addFolders(const QStringList& t_paths);
        
        /**
         * @brief 获取核心控制器指针
         * @return CoreController指针
         */
        CoreController* getCoreController() const { return m_coreController.get(); }

    signals:
        /**
         * @brief 添加新缩略图信号
         * @param t_patient 患者对象指针
         * @param t_study 研究对象指针
         * @param t_series 序列对象指针
         * @param t_image 图像对象指针
         */
        void addNewThumbnail(Patient* t_patient, Study* t_study,
                             Series* t_series, Image* t_image);
                             
        /**
         * @brief 填充窗口信号
         * @param t_series 序列对象指针
         * @param t_image 图像对象指针
         */
        void populateWidget(Series* t_series, Image* t_image);
        
        /**
         * @brief 刷新滚动值信号
         * @param t_series 序列对象指针
         * @param t_image 图像对象指针
         */
        void refreshScrollValues(Series* t_series, Image* t_image);
        
        /**
         * @brief 显示缩略图窗口信号
         * @param t_flag 是否显示
         */
        void showThumbnailsWidget(const bool& t_flag);

    protected:
        /**
         * @brief 线程执行入口点
         * 重写QThread的run方法，在线程中处理文件导入操作
         */
        void run() override;

    private slots:
        /**
         * @brief 文件夹解析完成槽函数
         * 当异步文件夹解析任务完成时被调用
         */
        void parseFoldersFinished() const;

    private:
        // 线程同步组件
        QMutex m_filesMutex;  ///< 互斥量，用于同步对文件路径的访问
        QMutex m_foldersMutex;  ///< 互斥量，用于同步对文件夹路径的访问
        
        // 异步任务组件
        QFuture<void> m_futureFolders;  ///< 异步文件夹解析任务
        QFutureWatcher<void> m_futureWatcherFolders;  ///< 监视异步文件夹解析任务
        
        // 核心组件
        std::unique_ptr<CoreController> m_coreController = {};  ///< 核心控制器，管理数据模型
        
        // 数据存储
        std::deque<QString> m_filesPaths;  ///< 待处理的文件路径队列
        QStringList m_foldersPaths;  ///< 待处理的文件夹路径列表
        
        // 状态标志
        bool m_isWorking = false;  ///< 导入器当前工作状态标志

        /**
         * @brief 执行文件导入操作
         * 处理队列中的文件路径，执行实际的导入逻辑
         */
        void importFiles();
        
        /**
         * @brief 解析文件夹
         * 静态方法，用于异步解析文件夹内容
         * @param t_self FilesImporter对象指针
         */
        static void parseFolders(FilesImporter* t_self);
        
        /**
         * @brief 检查是否有新的系列需要处理
         * @return 是否有新系列
         */
        [[nodiscard]] bool newSeries() const;
    };
}

#endif // FILESIMPORTER_H
