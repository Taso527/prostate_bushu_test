#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFileDialog>
#include <QString>
#include "ui_mainwindow.h"
#include "filesimporter.h"
#include "thumbnailswidget.h"
#include "widgetscontroller.h"


namespace ProstateVision::gui
{
    /**
     * @brief 应用程序主窗口类
     * 
     * 负责管理整个应用程序的界面和交互逻辑，包括文件导入、布局切换、3D可视化等功能
     */
    class MainWindow : public QMainWindow
    {
        Q_OBJECT

    public:
        /**
         * @brief 构造函数
         * @param parent 父窗口指针
         */
        explicit MainWindow(QWidget* parent = nullptr);
        
        /**
         * @brief 析构函数
         */
        ~MainWindow();

        // ---------- 新增：在 QApplication 创建后，统一初始化含 QVTK 的子 widget ----------
    // 由 main() 调用（或由 MainWindow 自己在合适时机调用）
        void initVTKWidgetsAfterQApp();

    private slots:
        /**
         * @brief 打开文件夹对话框，选择DICOM文件所在目录
         */
        void onOpenFolder();
        
        /**
         * @brief 更改视图布局
         * @param t_layout 目标布局类型
         */
        void onChangeLayout(const WidgetsContainer::layouts& t_layout) const;
        
        /**
         * @brief 控制缩略图窗口的显示状态
         * @param t_flag 显示标志，true为显示，false为隐藏
         */
        void onShowThumbnailsWidget(const bool& t_flag) const;
        
        /**
         * @brief 创建MPR（多平面重建）视图窗口
         */
        void onCreateWidgetMPR() const;
        
        /**
         * @brief 创建3D重建视图窗口
         */
        void onCreateWidget3D() const;
        
        /**
         * @brief 关闭所有已打开的病例
         */
        void onCloseAllPatients() const;
        
        /**
         * @brief DICOM转NIfTI完成后的回调函数，用于模型推理和3D可视化
         * @param result 转换结果代码
         */
        void onModelInfer(int result);
        
        /**
         * @brief 处理布局相关菜单项的触发事件
         * @param t_action 被触发的动作对象
         */
        void onActionTriggered(QAction* t_action);

        /**
         * @brief 一键分割按钮
         * 12.30更改
         */
        /*void onSegmentOnceClicked();*/
        void onShowImage();  // 显示图片

        void onShowTripleImage();  // 显示三张图片

    private:
        TabWidget* m_tabWidget; // 声明 TabWidget 指针__12.30
        // 路径配置参数
        QString outputPath = "C:/Users/86130/Desktop/ProstateAI/result";  ///< 结果输出路径
        QString t2Path = "C:/Users/86130/Desktop/ProstateAI/result/T2.nii.gz";  ///< T2加权图像路径
        QString adcPath = "C:/Users/86130/Desktop/ProstateAI/result/ADC.nii.gz";  ///< ADC图像路径
        QString dwiPath = "C:/Users/86130/Desktop/ProstateAI/result/DWI.nii.gz";  ///< DWI图像路径
        QString pythonHome = "C:/users/86130/anaconda3/envs/pv";  ///< Python环境路径
        
        // UI组件
        Ui::MainWindow m_ui = {};  ///< 主窗口UI
        ////12.30
        //Ui::MainWindow* ui;
        
        // 核心控制器和组件
        std::shared_ptr<core::FilesImporter> m_filesImporter = {};  ///< 文件导入器，负责加载DICOM文件
        std::unique_ptr<WidgetsController> m_widgetsController = {};  ///< 控件控制器，管理各种视图窗口
        std::vector<TabWidget*>* m_widgetsReference = {};  ///< 窗口引用列表
        ThumbnailsWidget* m_thumbnailsWidget = {};  ///< 缩略图窗口组件
        QFileDialog* filedialog = nullptr;  ///< 文件对话框指针

        /**
         * @brief 初始化UI界面
         */
        void initView();
        
        /**
         * @brief 初始化数据和控制器
         */
        void initData();
        
        /**
         * @brief 创建所有必要的信号槽连接
         */
        void createConnections() const;
        
        /**
         * @brief 连接菜单动作与对应的槽函数
         */
        void connectActions() const;
        
        /**
         * @brief 连接文件导入器的信号与对应的处理函数
         */
        void connectFilesImporter() const;
        
        /**
         * @brief 断开文件导入器的信号连接
         */
        void disconnectFilesImporter() const;
        
        /**
         * @brief 更新主窗口样式表
         * @param style 样式文件名
         */
        void updateMainStyle(QString style);
    };
}

#endif // MAINWINDOW_H
