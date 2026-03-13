#include <vtkGenericOpenGLRenderWindow.h>
#include <QFocusEvent>
#include <QtConcurrent/QtConcurrent>
#include <QCoreApplication>
#include <QDebug>

#include "widget2d.h"
#include "tabwidget.h"
#include "vtkwidget2dinteractorstyle.h"
#include "study.h"
#include "patient.h"
#include "qapplicationcheck.h"
//vtk类型对应的头文件
#include <vtkImageActor.h>
#include <vtkImageMapper3D.h>
#include <vtkPNGReader.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRendererCollection.h>


ProstateVision::gui::Widget2D::Widget2D(QWidget* parent)
    : WidgetBase(parent)
{
    // 不在构造中创建 QVTK/Qt GUI 对象，避免在 QApplication 之前创建 QWidget
    m_tabWidget = parent;
    // 其他轻量级构造可以放在这里（不涉及 QWidget 创建）
}

//render!!!!!!!!!-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::render()
{
    if (m_qtvtkWidget && m_vtkWidget && m_renderWindow->Get())
    {
        qDebug() << "[Widget2D] render() called";

        // 确认数据有效性
        if (!m_series || !m_image) {
            qDebug() << "[Widget2D] ERROR: Series or Image not valid.";
            return;  // 数据无效时提前返回
        }

        try
        {
            if (m_image->getIsMultiFrame())
            {
                startLoadingAnimation();
            }
            dynamic_cast<TabWidget*>(m_tabWidget)->setTabTitle(0, m_series->getDescription().c_str());
            auto* const vtkWidget = dynamic_cast<vtk::vtkWidget2D*>(m_vtkWidget.get());
            vtkWidget->setSeries(m_series);
            vtkWidget->setImage(m_image);
            vtkWidget->resetOverlay();
            m_tabWidget->setAcceptDrops(false);
            m_future = QtConcurrent::run(initImageReader, vtkWidget, this);
            Q_UNUSED(connect(this, &Widget2D::imageReaderInitialized,
                this, &Widget2D::onRenderFinished));
        }
        catch (std::exception& ex)
        {
            m_future = {};
            //todo log
        }
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::onActivateWidget(const bool& t_flag)
{
    if (t_flag)
    {
        auto* event = new QFocusEvent(QEvent::FocusIn,
            Qt::FocusReason::MouseFocusReason);
        focusInEvent(event);
        delete event;
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::onRefreshScrollValues(core::Series* t_series, core::Image* t_image)
{
    auto* const study = t_series->getParentObject();
    if (canScrollBeRefreshed(study->getParentObject()->getIndex(),
        study->getIndex(), t_series->getIndex()))
    {
        if (!m_image->getIsMultiFrame())
        {
            const auto size = static_cast<int>(t_series->getSinlgeFrameImages().size());
            const auto value =
                (t_image->getIndex() <= m_scroll->value()
                    && size > 1 && t_image->getIndex() > 0)
                ? m_scroll->value() + 1
                : m_scroll->value();
            setSliderValues(0, size - 1, value);
            dynamic_cast<vtk::vtkWidget2D*>(m_vtkWidget.get())->updateOvelayImageNumber(0,
                size,
                std::stoi(m_series->getNumber()));
        }
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::onChangeScrollValue(vtkObject* t_obj, unsigned long, void*, void*) const
{
    const QSignalBlocker blocker(m_scroll);
    auto* const  style =
        dynamic_cast<vtk::vtkWidget2DInteractorStyle*>(t_obj);
    if (style)
    {
        m_scroll->setValue(style->getCurrentImageIndex());
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::onSetMaximized() const
{
    if (m_tabWidget)
    {
        dynamic_cast<TabWidget*>(m_tabWidget)->onMaximize();
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::onChangeImage(int t_index)
{
    try
    {
        auto* interactorStyle =
            dynamic_cast<vtk::vtkWidget2DInteractorStyle*>(
                m_qtvtkWidget->renderWindow()->
                GetInteractor()->GetInteractorStyle());
        if (interactorStyle)
        {
            onActivateWidget(true);
            interactorStyle->changeImage(t_index);
        }
    }
    catch (const std::exception& ex)
    {
        //todo
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::onRenderFinished()
{
    m_vtkWidget->setInteractor(m_qtvtkWidget->
        renderWindow()->GetInteractor());
    m_vtkWidget->render();
    auto const max = m_image->getIsMultiFrame()
        ? m_image->getNumberOfFrames() - 1
        : static_cast<int>(m_series->getSinlgeFrameImages().size()) - 1;
    m_scroll->setMaximum(max);
    dynamic_cast<vtk::vtkWidget2D*>(m_vtkWidget.get())
        ->updateOvelayImageNumber(0, max + 1,
            std::stoi(m_series->getNumber()));
    connectScroll();
    m_scroll->setVisible(m_scroll->maximum());
    m_tabWidget->setAcceptDrops(true);
    m_future = {};
    disconnect(this, &Widget2D::imageReaderInitialized,
        this, &Widget2D::onRenderFinished);
    stopLoadingAnimation();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::closeEvent(QCloseEvent* t_event)
{
    initView();
    initData();
    QWidget::closeEvent(t_event);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::initView()
{
    m_ui.setupUi(this);
    setLayout(new QHBoxLayout(this));
    layout()->setMargin(0);
    layout()->setSpacing(0);
    layout()->addWidget(m_qtvtkWidget);
    layout()->addWidget(m_scroll);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::initData()
{
    disconnectScroll();
    delete m_scroll;
    delete m_qtvtkWidget;
    m_scroll = new QScrollBar(Qt::Vertical, this);
    // setScrollStyle();
    m_renderWindow[0] =
        vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    m_vtkWidget = std::make_unique<vtk::vtkWidget2D>();
    m_qtvtkWidget = new QVTKOpenGLNativeWidget(this);
    m_qtvtkWidget->setRenderWindow(m_renderWindow[0]);
    m_vtkWidget->setRenderWindow(m_qtvtkWidget->renderWindow());
    m_vtkEvents = std::make_unique<vtk::vtkEventFilter>(this);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::createConnections()
{
    setFocusPolicy(Qt::FocusPolicy::WheelFocus);
    m_qtvtkWidget->installEventFilter(m_vtkEvents.get());
    Q_UNUSED(connect(m_vtkEvents.get(),
        &vtk::vtkEventFilter::activateWidget,
        this, &Widget2D::onActivateWidget));
    Q_UNUSED(connect(m_vtkEvents.get(),
        &vtk::vtkEventFilter::setMaximized,
        this, &Widget2D::onSetMaximized));
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::resetView()
{
    resetWidgets();
    resetScroll();
    m_isImageLoaded = false;
    m_image = nullptr;
    m_series = nullptr;
    //todo reset title of tab
    disconnectScroll();
    createConnections();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::connectScroll()
{
    if (!m_scrollConnection)
    {
        m_scrollConnection = vtkSmartPointer<vtkEventQtSlotConnect>::New();
    }
    m_scrollConnection->Connect(
        m_qtvtkWidget->renderWindow()->GetInteractor()->GetInteractorStyle(),
        changeScrollValue, this,
        SLOT(onChangeScrollValue(vtkObject*, unsigned long, void*, void*)));
    Q_UNUSED(connect(m_scroll, &QScrollBar::valueChanged,
        this, &Widget2D::onChangeImage));
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::startLoadingAnimation()
{
    m_loadingAnimation = std::make_unique<LoadingAnimation>(this);
    m_loadingAnimation->setWindowFlags(Qt::Widget);
    layout()->addWidget(m_loadingAnimation.get());
    m_loadingAnimation->show();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::disconnectScroll() const
{
    if (m_scroll)
    {
        disconnect(m_scroll, &QScrollBar::valueChanged,
            this, &Widget2D::onChangeImage);
    }
    if (m_scrollConnection)
    {
        m_scrollConnection->Disconnect(
            m_qtvtkWidget->renderWindow()
            ->GetInteractor()->GetInteractorStyle(),
            changeScrollValue,
            this, SLOT(onChangeScrollValue(vtkObject*, unsigned long, void*, void*)));
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::resetWidgets()
{
    if (m_vtkWidget)
    {
        m_vtkWidget.reset();
    }
    m_vtkWidget = std::make_unique<vtk::vtkWidget2D>();
    m_qtvtkWidget->setRenderWindow(vtkNew<vtkGenericOpenGLRenderWindow>());
    m_renderWindow[0] = m_qtvtkWidget->renderWindow();
    m_vtkWidget->setRenderWindow(m_renderWindow[0]);
    m_renderWindow[0]->Render();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::resetScroll()
{
    if (m_scroll)
    {
        const QSignalBlocker blocker(m_scroll);
        m_scroll->setValue(0);
        m_scroll->setMaximum(0);
    }
    else
    {
        m_scroll = new QScrollBar(Qt::Vertical, this);
        // setScrollStyle();
    }
}

////-----------------------------------------------------------------------------
//void ProstateVision::gui::Widget2D::setScrollStyle() const
//{
//    m_scroll->hide();
//    QFile file(scroll2DStyle);
//    if (file.open(QFile::ReadOnly))
//    {
//        const QString styleSheet = QLatin1String(file.readAll());
//        m_scroll->setStyleSheet(styleSheet);
//    }
//}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::setSliderValues(const int& t_min, const int& t_max, const int& t_value)
{
    if (m_scroll)
    {
        const QSignalBlocker blocker(m_scroll);
        m_scroll->setMinimum(t_min);
        m_scroll->setMaximum(t_max);
        m_scroll->setValue(t_value);
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget2D::initImageReader(vtk::vtkWidget2D* t_vtkWidget2D, Widget2D* t_self)
{
    t_vtkWidget2D->initImageReader();
    emit t_self->imageReaderInitialized();
}

//-----------------------------------------------------------------------------
bool ProstateVision::gui::Widget2D::canScrollBeRefreshed(const int& t_patientIndex, const int& t_studyIndex,
    const int& t_seriesIndex) const
{
    return m_vtkWidget && m_vtkWidget->getImage() && t_patientIndex == m_patientIndex &&
        t_studyIndex == m_studyIndex && m_seriesIndex == t_seriesIndex;
}

//-----------------------------------------------------------------------------
// 延迟初始化，在 QApplication 创建之后调用
void ProstateVision::gui::Widget2D::initAfterQApp()
{
    if (QCoreApplication::instance() == nullptr) {
        qWarning() << "Widget2D::initAfterQApp called before QApplication exists!";
        return;
    }

    initData();
    initView();
    createConnections();
}

////12.30
//void ProstateVision::gui::Widget2D::showSegmentationOverlay(const QString& imagePath)
//{
//    qDebug() << "[Widget2D] showSegmentationOverlay:" << imagePath;
//
//    if (!m_qtvtkWidget || !m_qtvtkWidget->renderWindow())
//    {
//        qWarning() << "[Widget2D] RenderWindow not ready";
//        return;
//    }
//
//    // 1. 读取 PNG
//    auto reader = vtkSmartPointer<vtkPNGReader>::New();
//    reader->SetFileName(imagePath.toStdString().c_str());
//    reader->Update();
//
//    // 2. 创建 ImageActor
//    auto actor = vtkSmartPointer<vtkImageActor>::New();
//    actor->GetMapper()->SetInputData(reader->GetOutput());
//    actor->SetOpacity(0.4);   // 半透明 overlay
//
//    // 3. 获取 RenderWindow
//    vtkRenderWindow* rw = m_qtvtkWidget->renderWindow();
//
//    // 4. 获取或创建 Renderer
//    vtkRenderer* renderer = nullptr;
//    if (rw->GetRenderers()->GetNumberOfItems() > 0)
//    {
//        renderer = rw->GetRenderers()->GetFirstRenderer();
//    }
//    else
//    {
//        renderer = vtkRenderer::New();
//        rw->AddRenderer(renderer);
//        renderer->Delete(); // VTK 引用计数
//    }
//
//    // 5. 添加 Overlay Actor
//    renderer->AddActor(actor);
//
//    // 6. 刷新
//    rw->Render();
//}

