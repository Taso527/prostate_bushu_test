#include <QFocusEvent>
#include <vtkEventQtSlotConnect.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <QtConcurrent/qtconcurrentrun.h>
#include <QCoreApplication>
#include <QDebug>

#include "widgetmpr.h"
#include "mprmaker.h"
#include "tabwidget.h"
#include "qapplicationcheck.h"

ProstateVision::gui::WidgetMPR::WidgetMPR(QWidget* parent)
    : WidgetBase(parent)
{
    // 初始化 m_mprMaker，如果还没有初始化
    m_mprMaker = new ProstateVision::vtk::MPRMaker();

    // 不在构造中执行会创建 QWidget 的初始化
    m_tabWidget = parent;

 }

//void ProstateVision::gui::WidgetMPR::showEvent(QShowEvent* event)
//{
//    // 确保父类事件被处理
//    WidgetBase::showEvent(event);
//
//    if (m_image && !m_isViewInitialized)
//    {
//        // 1. 在这里执行 m_widgetMPR 相关的 VTK 初始化代码
//        // 确保 m_widgetMPR 已经有了尺寸和句柄
//        // 例如：设置 vtkRenderWindow, vtkRenderer 等
//
//        // 2. 调用 render() 触发 MPR 渲染
//        // 此时调用 render() 会通过 m_widgetMPR 非空的检查
//        render();
//
//        m_isViewInitialized = true;
//    }
//}
// [widgetmpr.cpp]
//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetMPR::showEvent(QShowEvent* event)
{
    // 确保父类事件被处理
    WidgetBase::showEvent(event);

    if (m_image && !m_isViewInitialized)
    {
        // 关键修复：在窗口显示时，执行延迟初始化。
        // 这会调用 initView() 来创建 m_widgetMPR 实例。
        initAfterQApp();

        // 此时 m_widgetMPR 已经创建完成。
        // 将 m_isViewInitialized 标志设置为 true，防止重复初始化。
        m_isViewInitialized = true;

        // 注意：此处不再直接调用 render()，我们依赖 tabwidget.cpp 中的 QTimer 
        // 或后续事件来触发第一次渲染，以确保窗口几何体已准备就绪。
    }
}

//-----------------------------------------------------------------------------
// [widgetmpr.cpp] - 修正后的 WidgetMPR::render() !!!!!!!!!!!!!!!!!!!!!!!!!!!
void ProstateVision::gui::WidgetMPR::render()
{
    qDebug() << "[WidgetMPR] render() called (D&D)";

    // 确保数据有效
    if (!m_image || !m_series || !m_mprMaker || !m_widgetMPR)
    {
        qWarning() << "[WidgetMPR] RENDER FAILED: Essential components are NULL. Aborting.";
        return;
    }

    // 缓存数据到局部变量，确保数据在异步任务期间有效
    auto cachedImage = m_image;
    auto cachedSeries = m_series;

    m_mprMaker->setImage(cachedImage);
    m_mprMaker->setSeries(cachedSeries);

    qDebug() << "[WidgetMPR] Calling m_mprMaker->createMPR()";

    startLoadingAnimation();
    m_future = QtConcurrent::run(onRenderAsync, this);

    Q_UNUSED(connect(this, &WidgetMPR::finishedRenderAsync, this, &WidgetMPR::onFinishedRenderAsync));

    qDebug() << "[WidgetMPR] Async rendering task launched.";
}


//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetMPR::onActivateResliceWidget(const bool& t_flag) const
{
    if (m_widgetMPR)
    {
        m_widgetMPR->setShowCursor(t_flag);
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetMPR::onResetResliceWidget() const
{
    if (m_widgetMPR)
    {
        m_widgetMPR->resetResliceWidget();
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetMPR::onSetMaximized() const
{
    if (m_tabWidget)
    {
        dynamic_cast<TabWidget*>
            (m_tabWidget)->onMaximize();
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetMPR::onActivateWidget(const bool& t_flag, QObject* t_object)
{
    for (const auto& widget : m_qtvtkWidgets)
    {
        if (widget == t_object)
        {
            m_widgetMPR->setActiveRenderWindow(widget->renderWindow());
        }
    }
    if (t_flag)
    {
        auto* event = new QFocusEvent(QEvent::FocusIn,
            Qt::FocusReason::MouseFocusReason);
        focusInEvent(event);
        delete event;
    }
}

//-----------------------------------------------------------------------------
// 在 WidgetMPR 中同步数据
void ProstateVision::gui::WidgetMPR::onFinishedRenderAsync()
{
    qDebug() << "[WidgetMPR] Async rendering finished (UI thread)";

    // 停止加载动画并显示 qt-vtk widgets
    stopLoadingAnimation();
    for (const auto& widget : m_qtvtkWidgets)
    {
        widget->setVisible(true);
    }

    // 检查 render windows 是否可用 —— 必须在 UI 线程进行
    auto* rw0 = m_qtvtkWidgets[0] ? m_qtvtkWidgets[0]->renderWindow() : nullptr;
    auto* rw1 = m_qtvtkWidgets[1] ? m_qtvtkWidgets[1]->renderWindow() : nullptr;
    auto* rw2 = m_qtvtkWidgets[2] ? m_qtvtkWidgets[2]->renderWindow() : nullptr;

    qDebug() << "[WidgetMPR] renderWindow ptrs:" << rw0 << rw1 << rw2;

    if (!rw0 || !rw1 || !rw2) {
        qWarning() << "[WidgetMPR] ERROR: one or more render windows are null. Aborting MPR create.";
        // 仍然让 UI 可交互
        m_toolbar->getUI().toolButtonReslicer->setVisible(true);
        m_toolbar->getUI().toolButtonReset->setVisible(true);
        return;
    }

    // 把 render windows 传给 m_mprMaker（必须是相同的 m_mprMaker 实例）
    if (m_mprMaker) {
        m_mprMaker->SetRenderWindows(
            vtkSmartPointer<vtkRenderWindow>(rw0),
            vtkSmartPointer<vtkRenderWindow>(rw1),
            vtkSmartPointer<vtkRenderWindow>(rw2)
        );

        qDebug() << "[WidgetMPR] SetRenderWindows done for m_mprMaker:" << m_mprMaker;

        // 再次保证 image & series 已注入
        if (m_image) m_mprMaker->setImage(m_image);
        if (m_series) m_mprMaker->setSeries(m_series);

        // 最终调用 createMPR()（UI 线程或可改为在后台：createMprViews 里做 Update() 已是 heavy）
        qDebug() << "[WidgetMPR] Calling m_mprMaker->createMPR() now (UI thread)";
        m_mprMaker->createMPR();
        qDebug() << "[WidgetMPR] m_mprMaker->createMPR() returned";
    }
    else {
        qWarning() << "[WidgetMPR] ERROR: m_mprMaker is null in onFinishedRenderAsync()";
    }

    // 恢复工具栏按钮
    m_toolbar->getUI().toolButtonReslicer->setVisible(true);
    m_toolbar->getUI().toolButtonReset->setVisible(true);
}




//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetMPR::initData()
{
    m_toolbar = new ToolbarWidgetMPR(this);
    for (auto i = 0; i < 3; ++i)
    {
        m_qtvtkWidgets[i] = new QVTKOpenGLNativeWidget(this);
        m_renderWindow[i] = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
        m_qtvtkWidgets[i]->setRenderWindow(m_renderWindow[i]);
        m_qtvtkWidgets[i]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        m_qtvtkWidgets[i]->setVisible(false);
    }
    m_widgetMPR = std::make_unique<vtk::vtkWidgetMPR>();
    m_widgetMPR->setMPRMaker(m_mprMaker);//12.10添加，让 WidgetMPR 把它自己的 m_mprMaker 传给 vtkWidgetMPR
    
    m_vtkEvents = std::make_unique<vtk::vtkEventFilter>(this);
    setWidgetType(WidgetType::widgetmpr);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetMPR::initView()
{
    m_ui.setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);

    // 1. 拿到 UI 中的 frame（你必须在 UI 中创建它）
    QWidget* container = this;   // ← 关键

    // 2. 清除 frame 的原布局（避免 Qt Designer 默认布局干扰）
    if (container->layout()) {
        delete container->layout();
    }

    // 3. 创建新的布局，100% 占满 frame
    auto* widgetsLayout = new QGridLayout(container);

    widgetsLayout->addWidget(m_qtvtkWidgets[0], 0, 0);
    widgetsLayout->addWidget(m_qtvtkWidgets[1], 1, 0);
    widgetsLayout->addWidget(m_qtvtkWidgets[2], 0, 1, 2, 1);

    widgetsLayout->setColumnStretch(0, 1);
    widgetsLayout->setColumnStretch(1, 1);
    widgetsLayout->setRowStretch(0, 1);
    widgetsLayout->setRowStretch(1, 1);

    widgetsLayout->setMargin(0);
    widgetsLayout->setSpacing(0);

    container->setLayout(widgetsLayout);
}


//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetMPR::createConnections()
{
    if (m_toolbar)
    {
        Q_UNUSED(connect(m_toolbar,
            &ToolbarWidgetMPR::activateResliceWidget,
            this, &WidgetMPR::onActivateResliceWidget));
        Q_UNUSED(connect(m_toolbar,
            &ToolbarWidgetMPR::resetResliceWidget,
            this, &WidgetMPR::onResetResliceWidget));
    }
    setFocusPolicy(Qt::FocusPolicy::WheelFocus);
    for (const auto& widgets : m_qtvtkWidgets)
    {
        widgets->installEventFilter(m_vtkEvents.get());
    }
    Q_UNUSED(connect(m_vtkEvents.get(),
        &vtk::vtkEventFilter::activateWidget,
        this, &WidgetMPR::onActivateWidget));
    Q_UNUSED(connect(m_vtkEvents.get(),
        &vtk::vtkEventFilter::setMaximized,
        this, &WidgetMPR::onSetMaximized));
}

//-----------------------------------------------------------------------------
// 延迟初始化，在 QApplication 创建之后调用
void ProstateVision::gui::WidgetMPR::initAfterQApp()
{
    if (QCoreApplication::instance() == nullptr) {
        qWarning() << "WidgetMPR::initAfterQApp called before QApplication exists!";
        return;
    }

    initData();
    initView();
    createConnections();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetMPR::startLoadingAnimation()
{
    // 1. 创建 LoadingAnimation，父对象设置为 this
    m_loadingAnimation = std::make_unique<LoadingAnimation>(this);

    // 2. 设置窗口标志为 Qt::Widget 是正确的。
    m_loadingAnimation->setWindowFlags(Qt::Widget);

    // 3. [关键修复] 移除将 LoadingAnimation 添加到布局的代码，并让它覆盖整个父窗口。
    //    QWidget 的 resize() 和 move() 只有在其没有布局管理器时才有效。
    m_loadingAnimation->resize(size()); // 设置动画的尺寸与父 Widget 相同
    m_loadingAnimation->move(0, 0);     // 移动到父 Widget 的左上角

    // 4. 显示
    m_loadingAnimation->show();
}

// 确保异步渲染任务使用正确的数据
// static
void ProstateVision::gui::WidgetMPR::onRenderAsync(WidgetMPR* t_self)
{
    if (!t_self) return;
    qDebug() << "[onRenderAsync] Async render started";

    // 只做准备工作（例如：create3DMatrix() -> 初始化 reader）
    if (t_self->m_mprMaker) {
        t_self->m_mprMaker->create3DMatrix(); // 只准备 reader / 数据
        qDebug() << "[onRenderAsync] create3DMatrix() finished";
    }
    else {
        qDebug() << "[onRenderAsync] ERROR: m_mprMaker is null";
    }

    // 发信号，主线程（UI）去设置窗口并最终调用 createMPR()
    emit t_self->finishedRenderAsync();

    qDebug() << "[onRenderAsync] Emitted finishedRenderAsync()";
}

////12.30
//void ProstateVision::gui::WidgetMPR::showSegmentationOverlay()
//{
//    qDebug() << "[WidgetMPR] showSegmentationOverlay";
//
//    m_widgetMPR->showSegmentationOverlay(
//        "resource/segmentation/sagittal.png",
//        "resource/segmentation/coronal.png",
//        "resource/segmentation/axial.png"
//    );
//}
