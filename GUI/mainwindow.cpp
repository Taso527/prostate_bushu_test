#include "mainwindow.h"
#include "widgetscontroller.h"
// #include "prostate.h"
#include "dcm2niiThread.h"
#include "qapplicationcheck.h"
#include "tabwidget.h"

#include "widget2d.h"
#include "widget3d.h"
#include "widgetmpr.h"
#include <QWidget>
#include "widgettripleimage.h"

#include <QDialog>  
#include <QLabel>  
#include <QPixmap>  
#include <QVBoxLayout>  
#include <QHBoxLayout>  
#include <QGridLayout>  
#include <QScrollArea>        // 新增：解决auto推导问题  
#include <QWheelEvent>        // 新增：支持滚轮事件  
#include <QObject>  
#include <QEvent>

/**
 * @brief MainWindow构造函数实现
 * @param parent 父窗口指针
 * 
 * 构造函数按照一定顺序调用初始化函数，确保UI和数据正确设置
 */
ProstateVision::gui::MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
   //, ui(new Ui::MainWindow)
{
    // 检查QApplication是否已初始化
    util::QApplicationChecker::checkQApplicationInitialized("MainWindow构造函数");
    
    initView();  // 初始化UI界面组件
    initData();  // 初始化数据模型和控制器
    createConnections();  // 创建信号槽连接


    //实现分割一键化-----------------
    //ui->setupUi(this);
    //m_tabWidget = new TabWidget(this); // 初始化
    //this->centralWidget()->layout()->addWidget(m_tabWidget);

    ////ui->someLayout->addWidget(m_tabWidget); // 将 TabWidget 添加到 UI 布局中

    //
    //auto* segmentAction = new QAction(this);
    //segmentAction->setIcon(QIcon(":/resource/定位.png"));
    //segmentAction->setToolTip("一键分割显示");
    //ui->toolBar->addAction(segmentAction);

    //connect(segmentAction, &QAction::triggered,
    //    this, &MainWindow::onSegmentOnceClicked);
    //----------------------------
}

/**
 * @brief MainWindow析构函数实现
 * 
 * 负责清理资源，停止文件导入器线程和等待渲染线程完成
 */
ProstateVision::gui::MainWindow::~MainWindow()
{
    // 确保文件导入器线程安全停止
    if (m_filesImporter->isRunning())
    {
        m_filesImporter->stopImporter();
    }
    // 等待所有渲染线程完成，避免资源泄漏
    m_widgetsController->waitForRenderingThreads();
}

//-----------------------------------------------------------------------------
/**
 * @brief 打开文件夹槽函数实现
 * 
 * 显示文件夹选择对话框，用户选择包含DICOM文件的文件夹后，将路径添加到文件导入器中进行处理
 */
void ProstateVision::gui::MainWindow::onOpenFolder()
{
    filedialog = new QFileDialog(this, "Select folder");
    filedialog->setFileMode(QFileDialog::Directory);  // 设置只能选择文件夹
    filedialog->setOptions(QFileDialog::ShowDirsOnly);  // 设置只显示文件夹
    if (filedialog->exec() == QDialog::Accepted)
    {
        // 将选中的文件夹路径添加到文件导入器处理队列
        m_filesImporter->addFolders(filedialog->selectedFiles());
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 更改布局槽函数实现
 * @param t_layout 目标布局类型
 * 
 * 根据选择的布局类型重新创建视图窗口布局，并恢复默认鼠标光标样式
 */
void ProstateVision::gui::MainWindow::onChangeLayout(const WidgetsContainer::layouts& t_layout) const
{
    // 调用控件控制器根据指定布局类型重新创建窗口布局
    m_widgetsController->createWidgets(t_layout);
    QApplication::restoreOverrideCursor();  // 恢复光标为默认样式
}

//-----------------------------------------------------------------------------
/**
 * @brief 控制缩略图窗口显示状态槽函数实现
 * @param t_flag 显示标志，true为显示，false为隐藏
 * 
 * 根据传入的标志控制缩略图窗口的可见性
 */
void ProstateVision::gui::MainWindow::onShowThumbnailsWidget(const bool& t_flag) const
{
    // 获取容器控件并设置缩略图窗口的可见性
    m_widgetsController->getWidgetsContainer()->getUI().widgetPatients->setVisible(t_flag);
}

//-----------------------------------------------------------------------------
/**
 * @brief 创建MPR视图窗口槽函数实现
 * 
 * 调用控件控制器创建MPR（多平面重建）视图窗口，用于医学影像的多平面查看
 */
void ProstateVision::gui::MainWindow::onCreateWidgetMPR() const
{
    // 添加日志，确认点击 MPR 后会调用这个方法
    qDebug() << "[UI] onCreateWidgetMPR3D() called";  
    // 创建MPR类型的视图窗口
    m_widgetsController->createWidgetMPR3D(WidgetBase::WidgetType::widgetmpr);
}

//-----------------------------------------------------------------------------
/**
 * @brief 创建3D视图窗口槽函数实现
 * 
 * 处理DICOM文件转NIfTI格式并启动3D可视化流程。首先检查选择的目录是否存在，
 * 然后创建DICOM转NIfTI的线程并启动转换过程，完成后触发后续处理
 */
void ProstateVision::gui::MainWindow::onCreateWidget3D() const
{
    if (filedialog != nullptr) {
        QStringList selectedPaths = filedialog->selectedFiles();
        if (!selectedPaths.isEmpty()) {
            QString selectedPath = selectedPaths.at(0);
            QDir dir(selectedPath);
            if (dir.exists()) {
                qDebug() << "Selected directory exists: " << selectedPath;

                // 设置鼠标光标为等待光标，提示用户操作正在进行
                QApplication::setOverrideCursor(Qt::WaitCursor);
                
                // 创建DICOM到NIfTI转换线程，传入Python环境路径、输入路径和输出路径
                core::Dcm2NiiThread* dcm2niiThread = new core::Dcm2NiiThread(pythonHome, selectedPath, outputPath);

                // 连接线程完成信号到onModelInfer槽函数，用于后续处理
                QObject::connect(dcm2niiThread, &core::Dcm2NiiThread::conversionFinished, this, &MainWindow::onModelInfer);

                // 启动转换线程
                dcm2niiThread->start();
            } else {
                qDebug() << "Selected directory does not exist: " << selectedPath;
            }
        }
    } else {
        qDebug("filedialog 变量不存在！");
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 模型推理和3D可视化处理槽函数
 * @param result DICOM转NIfTI的转换结果代码
 * 
 * DICOM转NIfTI完成后的回调处理函数，负责触发后续的模型推理和3D可视化操作
 */
void ProstateVision::gui::MainWindow::onModelInfer(int result)
{
    qDebug() << "Conversion finished with result: " << result;

    // 根据转换结果进行后续处理（分割、分类和3D重建）
    
    // 销毁发送信号的线程指针，防止内存泄漏
    QObject::sender()->deleteLater();

    // 注释掉的前列腺分割模型推理代码
    // algorithm::ProstateSeg* prostateSeg = new algorithm::ProstateSeg(t2Path, adcPath, dwiPath);
    // prostateSeg->infer();

    // 创建3D视图窗口进行可视化展示
    m_widgetsController->createWidget3D();

    // 恢复鼠标光标为默认形状
    QApplication::restoreOverrideCursor();
}

//-----------------------------------------------------------------------------
/**
 * @brief 关闭所有病例槽函数实现
 * 
 * 清理所有已加载的病例数据和视图窗口，重置应用程序状态
 */
void ProstateVision::gui::MainWindow::onCloseAllPatients() const
{
    // 设置等待光标
    QApplication::setOverrideCursor(Qt::WaitCursor);
    
    // 断开文件导入器的信号连接，防止在重置过程中触发事件
    disconnectFilesImporter();
    
    // 隐藏缩略图窗口
    onShowThumbnailsWidget(false);
    
    // 停止文件导入器
    m_filesImporter->stopImporter();
    
    // 重置各组件的数据状态
    m_widgetsController->resetData();
    m_thumbnailsWidget->resetData();
    m_filesImporter->getCoreController()->resetData();
    
    // 重新连接文件导入器信号
    connectFilesImporter();
    
    // 重新启动文件导入器
    m_filesImporter->startImporter();
    
    // 恢复默认光标
    QApplication::restoreOverrideCursor();
}
//void ProstateVision::gui::MainWindow::onCloseAllPatients()
//{
//    QApplication::setOverrideCursor(Qt::WaitCursor);
//
//    // 1. 停止导入并断开信号（防止清理过程中又有新数据弹出来）
//    m_filesImporter->stopImporter();
//
//    // 2. 重置控制器状态（调用我们刚刚修改的函数）
//    // 这步会把 m_pSeries 设为 nullptr
//    m_widgetsController->resetData();
//
//    // 3. 重置核心数据层
//    m_coreController->resetData();
//
//    // 4. 清理 UI 列表和 Tab
//    ui->studyList->clear();
//    m_thumbnailsWidget->resetData(); // 内部通常是 ui->tabWidget->clear()
//
//    QApplication::restoreOverrideCursor();
//}

//-----------------------------------------------------------------------------
/**
 * @brief 初始化UI界面函数实现
 * 
 * 设置主窗口UI组件并应用样式表
 */
void ProstateVision::gui::MainWindow::initView()
{
    // 初始化UI组件
    m_ui.setupUi(this);
    
    // 应用深色样式主题
    updateMainStyle("myDark.qss");
}

//-----------------------------------------------------------------------------
/**
 * @brief 更新主窗口样式函数实现
 * @param style 样式表文件名
 * 
 * 尝试从不同路径加载QSS样式表文件并应用到主窗口
 */
void ProstateVision::gui::MainWindow::updateMainStyle(QString style)
{
    // 尝试从相对路径加载QSS样式表
    QFile qss("qss/" + style);
    if(qss.open(QFile::ReadOnly))
    {
        qDebug()<<"qss load";
        QTextStream filetext(&qss);
        QString stylesheet = filetext.readAll();
        this->setStyleSheet(stylesheet);
        qss.close();
    }
    else
    {
        // 相对路径加载失败，尝试使用绝对路径
        qDebug() << "qss not load";
        qss.setFileName("/qss/" + style);
        if(qss.open(QFile::ReadOnly))
        {
            qDebug() << "qss load";
            QTextStream filetext(&qss);
            QString stylesheet = filetext.readAll();
            this->setStyleSheet(stylesheet);
            qss.close();
        }
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 初始化数据和控制器函数实现
 * 
 * 创建并初始化文件导入器、窗口控制器和患者缩略图窗口组件
 */
void ProstateVision::gui::MainWindow::initData()
{
    // 创建文件导入器，负责加载和处理DICOM文件
    m_filesImporter = std::make_shared<core::FilesImporter>(this);
    m_filesImporter->startImporter();

    // 创建窗口控制器，管理所有视图窗口
    m_widgetsController = std::make_unique<WidgetsController>();
    // 默认创建2×2网格布局的视图窗口
    m_widgetsController->createWidgets(WidgetsContainer::layouts::row22);
    // 设置文件导入器引用
    m_widgetsController->setFilesImporter(m_filesImporter.get());
    // 获取窗口容器并设置为主窗口中心部件
    auto* const widgetsContainer = m_widgetsController->getWidgetsContainer();
    setCentralWidget(widgetsContainer);

    // 创建患者缩略图窗口，用于显示病例列表
    m_thumbnailsWidget = new ThumbnailsWidget();
    // 默认隐藏缩略图窗口
    onShowThumbnailsWidget(false);
    // 将缩略图窗口添加到容器布局中
    widgetsContainer->getUI().widgetPatients->layout()->addWidget(m_thumbnailsWidget);
}

//-----------------------------------------------------------------------------
/**
 * @brief 创建信号槽连接函数实现
 * 
 * 调用子函数创建所有必要的信号槽连接，包括菜单项和文件导入器
 */
void ProstateVision::gui::MainWindow::createConnections() const
{
    // 连接菜单项动作
    connectActions();
    // 连接文件导入器信号
    connectFilesImporter();
}

//-----------------------------------------------------------------------------
/**
 * @brief 连接菜单项动作函数实现
 * 
 * 将菜单动作与对应的槽函数连接起来，处理用户交互事件
 */
void ProstateVision::gui::MainWindow::connectActions() const
{
    // 连接打开文件夹动作与槽函数
    connect(m_ui.actionOpenFolder, &QAction::triggered, this, &MainWindow::onOpenFolder);
    // 连接MPR视图动作与槽函数
    connect(m_ui.actionMPR, &QAction::triggered, this, &MainWindow::onCreateWidgetMPR);
    // 连接前列腺3D视图动作与槽函数
    connect(m_ui.actionProstate, &QAction::triggered, this, &MainWindow::onCreateWidget3D);
    // 连接关闭所有病例动作与槽函数
    connect(m_ui.actionCloseAllPatients, &QAction::triggered, this, &MainWindow::onCloseAllPatients);
    // 连接布局菜单的触发事件到统一的处理函数
    Q_UNUSED(connect(m_ui.menuLayout, &QMenu::triggered, this, &MainWindow::onActionTriggered));
    //12.30添加seg_img显示
    connect(m_ui.actionShowImage, &QAction::triggered, this, &MainWindow::onShowImage);
    //12.30
    connect(m_ui.actionShowTripleImage, &QAction::triggered, this, &MainWindow::onShowTripleImage);
}

//-----------------------------------------------------------------------------
/**
 * @brief 连接文件导入器信号函数实现
 * 
 * 将文件导入器的信号与对应的处理函数连接，实现文件处理后的界面更新
 */
void ProstateVision::gui::MainWindow::connectFilesImporter() const
{
    // 连接添加新缩略图信号，用于更新患者列表显示
    Q_UNUSED(connect(m_filesImporter.get(),
                     &core::FilesImporter::addNewThumbnail,
                     m_thumbnailsWidget,
                     &ThumbnailsWidget::addThumbnail));
    // 连接填充窗口信号，用于在视图窗口中显示加载的DICOM图像
    Q_UNUSED(connect(m_filesImporter.get(),
                     &core::FilesImporter::populateWidget,
                     m_widgetsController.get(),
                     &WidgetsController::populateWidget));
    // 连接显示缩略图窗口信号，用于控制患者列表的显示状态
    Q_UNUSED(connect(m_filesImporter.get(),
                     &core::FilesImporter::showThumbnailsWidget,
                     this, &MainWindow::onShowThumbnailsWidget));
}

//-----------------------------------------------------------------------------
/**
 * @brief 断开文件导入器信号连接函数实现
 * 
 * 断开文件导入器的所有信号连接，通常在重置应用程序状态时使用
 */
void ProstateVision::gui::MainWindow::disconnectFilesImporter() const
{
    // 断开所有文件导入器信号连接
    disconnect(m_filesImporter.get(),
               &core::FilesImporter::addNewThumbnail,
               m_thumbnailsWidget,
               &ThumbnailsWidget::addThumbnail);
    disconnect(m_filesImporter.get(),
               &core::FilesImporter::populateWidget,
               m_widgetsController.get(),
               &WidgetsController::populateWidget);
    disconnect(m_filesImporter.get(),
               &core::FilesImporter::showThumbnailsWidget,
               this, &MainWindow::onShowThumbnailsWidget);
}

//-----------------------------------------------------------------------------
/**
 * @brief 菜单项触发处理函数实现
 * @param t_action 被触发的动作对象
 * 
 * 处理布局菜单项的触发事件，根据不同的动作名称设置不同的窗口布局
 */
void ProstateVision::gui::MainWindow::onActionTriggered(QAction* t_action)
{
    // 设置等待光标
    QApplication::setOverrideCursor(Qt::WaitCursor);
    
    // 获取触发动作的对象名称
    const auto action = t_action->objectName();
    
    // 根据动作名称选择不同的布局类型
    if (action == "actionRow22")
    {
        // 设置2×2网格布局
        onChangeLayout(WidgetsContainer::layouts::row22);
    }
    else if (action == "actionRow33")
    {
        // 设置3×3网格布局
        onChangeLayout(WidgetsContainer::layouts::row33);
    }
}
void ProstateVision::gui::MainWindow::initVTKWidgetsAfterQApp()
{
    // 确保 m_widgetsController 和容器存在
    if (!m_widgetsController) {
        qWarning() << "initVTKWidgetsAfterQApp: m_widgetsController is null";
        return;
    }

    // 尝试从 WidgetsController 拿到容器（你的 WidgetsController 已有 getWidgetsContainer()）
    auto* container = m_widgetsController->getWidgetsContainer();
    if (!container) {
        qWarning() << "initVTKWidgetsAfterQApp: widgets container is null";
        return;
    }

    // 遍历容器里所有 WidgetBase（或 QWidget）子对象，针对已知类型调用 initAfterQApp()
    // 这里使用 findChildren 搜索（假设所有子 widget 都是 QWidget 派生，且在容器内）
    const auto widgets = container->findChildren<QWidget*>();
    for (QWidget* w : widgets) {
        // 尝试 dynamic_cast 到已知的 Widget 类型并调用 initAfterQApp()
        if (auto* w2 = dynamic_cast<ProstateVision::gui::Widget2D*>(w)) {
            w2->initAfterQApp();
        }
        else if (auto* w3 = dynamic_cast<ProstateVision::gui::Widget3D*>(w)) {
            w3->initAfterQApp();
        }
        else if (auto* wm = dynamic_cast<ProstateVision::gui::WidgetMPR*>(w)) {
            wm->initAfterQApp();
        }
        // 如果后续还有其它含 QVTK 的自定义 widget，请按同样模式加入
    }

    qDebug() << "initVTKWidgetsAfterQApp: finished initializing VTK widgets";
}

//12.30
//void ProstateVision::gui::MainWindow::onSegmentOnceClicked()
//{
//    qDebug() << "[UI] One-click segmentation triggered";
//
//    auto* widget = m_tabWidget->getActiveTabbedWidget();
//    if (!widget) return;
//
//    // 2D
//    if (widget->getWidgetType() == WidgetBase::WidgetType::widget2d)
//    {
//        auto* w2d = dynamic_cast<Widget2D*>(widget);
//        if (!w2d) return;
//
//        w2d->showSegmentationOverlay("resource/segmentation/axial.png");
//    }
//
//    // MPR
//    if (widget->getWidgetType() == WidgetBase::WidgetType::widgetmpr)
//    {
//        auto* wmpr = dynamic_cast<WidgetMPR*>(widget);
//        if (!wmpr) return;
//
//        wmpr->showSegmentationOverlay();
//    }
//}

//12.30测试一张
void ProstateVision::gui::MainWindow::onShowImage()
{
    // 创建图片显示对话框  
    QDialog* imageDialog = new QDialog(this);
    imageDialog->setWindowTitle("Image Viewer");

    // 创建标签显示图片  
    QLabel* imageLabel = new QLabel(imageDialog);
    QPixmap pixmap(":/resource/segmentation/axial.png");//
    imageLabel->setPixmap(pixmap);
    imageLabel->setScaledContents(true);

    // 设置布局  
    QVBoxLayout* layout = new QVBoxLayout(imageDialog);
    layout->addWidget(imageLabel);
    imageDialog->setLayout(layout);

    // 显示对话框  
    imageDialog->exec();
}

//12.30
void ProstateVision::gui::MainWindow::onShowTripleImage()
{
    QDialog* quadrupleImageDialog = new QDialog(this);
    quadrupleImageDialog->setWindowTitle("Segmentation");
    quadrupleImageDialog->resize(800, 600);

    // 设置对话框黑色背景（参考项目中其他组件的样式 [1](#14-0) ）  
    quadrupleImageDialog->setStyleSheet("#QDialog { background-color: black; }");

    // 使用网格布局实现四宫格  
    auto* layout = new QGridLayout(quadrupleImageDialog);
    layout->setAlignment(Qt::AlignCenter);  // 整体布局居中  

    // 加载四张图片  
    QPixmap originalPixmaps[4] = {
        QPixmap(":resource/segmentation/axial.png"),
        QPixmap(":/resource/segmentation/coronal.png"),
        QPixmap(":/resource/segmentation/sagittal.png"),
        QPixmap(":/resource/segmentation/update.png")
    };

    // 创建图片标签和缩放因子数组  
    QLabel* imageLabels[4];
    double scaleFactors[4] = { 1.0, 1.0, 1.0, 1.0 };

    // 动态计算最佳尺寸的lambda函数  
    auto calculateOptimalSize = [&](const QPixmap& pixmap) -> QSize {
        if (pixmap.isNull()) return QSize(400, 300);
        QSize availableSize = quadrupleImageDialog->size() / 2;
        QSize effectiveSize = availableSize - QSize(40, 40);
        return pixmap.scaled(effectiveSize, Qt::KeepAspectRatio).size();
    };

    // 更新图片缩放的lambda函数  
    auto updateScaledPixmap = [&](int index) {
        if (!originalPixmaps[index].isNull()) {
            QSize scaledSize = originalPixmaps[index].size() * scaleFactors[index];
            QPixmap scaledPixmap = originalPixmaps[index].scaled(
                scaledSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            imageLabels[index]->setPixmap(scaledPixmap);
        }
    };

    // 创建四个图片区域  
    for (int i = 0; i < 4; ++i) {
        auto* scrollArea = new QScrollArea();
        scrollArea->setStyleSheet("QScrollArea { background-color: black; }");
        scrollArea->setAlignment(Qt::AlignCenter);  // 滚动区域内容居中  

        imageLabels[i] = new QLabel();
        // 关键：设置标签居中对齐  
        imageLabels[i]->setAlignment(Qt::AlignCenter | Qt::AlignVCenter);
        imageLabels[i]->setStyleSheet("QLabel { background-color: transparent; }");

        // 初始显示  
        QSize optimalSize = calculateOptimalSize(originalPixmaps[i]);
        QPixmap initialScaled = originalPixmaps[i].scaled(
            optimalSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        imageLabels[i]->setPixmap(initialScaled);

        // 滚轮缩放事件处理  
        class WheelEventFilter : public QObject {
        public:
            WheelEventFilter(int index, QLabel* label, double* scaleFactor,
                const QPixmap& originalPixmap,
                std::function<void(int)> updateFunc, QObject* parent)
                : QObject(parent), m_index(index), m_label(label),
                m_scaleFactor(scaleFactor), m_originalPixmap(originalPixmap),
                m_updateFunc(updateFunc) {}

            bool eventFilter(QObject* watched, QEvent* event) override {
                if (event->type() == QEvent::Wheel) {
                    auto* wheelEvent = static_cast<QWheelEvent*>(event);
                    const double delta = wheelEvent->angleDelta().y() / 120.0;
                    const double scaleFactor = 1.15;

                    if (delta > 0) {
                        *m_scaleFactor *= scaleFactor;
                    }
                    else {
                        *m_scaleFactor /= scaleFactor;
                    }

                    *m_scaleFactor = qBound(0.1, *m_scaleFactor, 10.0);
                    m_updateFunc(m_index);

                    wheelEvent->accept();
                    return true;
                }
                return QObject::eventFilter(watched, event);
            }

        private:
            int m_index;
            QLabel* m_label;
            double* m_scaleFactor;
            QPixmap m_originalPixmap;
            std::function<void(int)> m_updateFunc;
        };

        auto* wheelFilter = new WheelEventFilter(i, imageLabels[i], &scaleFactors[i],
            originalPixmaps[i], updateScaledPixmap, scrollArea);
        scrollArea->installEventFilter(wheelFilter);

        scrollArea->setWidget(imageLabels[i]);
        scrollArea->setWidgetResizable(false);

        // 2x2网格布局  
        int row = i / 2;
        int col = i % 2;
        layout->addWidget(scrollArea, row, col);
    }

    quadrupleImageDialog->exec();
}