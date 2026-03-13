#include <QKeyEvent>
#include <QtConcurrent/qtconcurrentrun.h>
#include <vtkProperty.h>
#include <vtkMarchingCubes.h>
#include <QCoreApplication>
#include <QDebug>

#include "widget3d.h"
#include "tabwidget.h"
#include "qapplicationcheck.h"

ProstateVision::gui::Widget3D::Widget3D(QWidget* parent, const QString& pztzPath)
    : WidgetBase(parent)
{
    // 不在构造中执行会创建 QWidget 的初始化
    m_tabWidget = parent;
    m_pztzPath = pztzPath;
}

//render!!!!!!!!!!!!!!!!!!!!-----------------------------------------------------------------------------
void ProstateVision::gui::Widget3D::render()
{
    vtkNew<vtkImageData> volume;
    vtkNew<vtkNIFTIImageReader> reader; // 使用vtkNIFTIImageReader
    reader->SetFileName(m_pztzPath.toStdString().c_str()); // 设置NIfTI文件名
    reader->Update();
    volume->DeepCopy(reader->GetOutput());

    vtkNew<vtkDiscreteMarchingCubes> discrete;
    discrete->SetInputData(volume);
    discrete->GenerateValues(2, 1, 2);

    unsigned int smoothingIterations = 20;  //15
    double passBand = 0.001;
    double featureAngle = 120.0;

    vtkNew<vtkWindowedSincPolyDataFilter> smoother;
    smoother->SetInputConnection(discrete->GetOutputPort());
    smoother->SetNumberOfIterations(smoothingIterations);
    smoother->BoundarySmoothingOff();
    smoother->FeatureEdgeSmoothingOff();
    smoother->SetFeatureAngle(featureAngle);
    smoother->SetPassBand(passBand);
    smoother->NonManifoldSmoothingOn();
    smoother->NormalizeCoordinatesOn();
    smoother->Update();

    vtkNew<vtkLookupTable> lut;
    lut->SetNumberOfColors(2);
    lut->SetTableRange(1, 2);
    lut->SetScaleToLinear();
    lut->Build();

    lut->SetTableValue(0, 1.0, 1.0, 0.0, 1.0);
    lut->SetTableValue(1, 0.0, 0.7, 0.7, 0.5);

    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(smoother->GetOutputPort());
    mapper->SetLookupTable(lut);
    mapper->SetScalarRange(1, 2);

    vtkNew<vtkRenderer> ren1;
    auto* const renWin = m_qtvtkWidget->renderWindow();
    renWin->AddRenderer(ren1); // 将渲染器添加到渲染窗口

    vtkNew<vtkActor> actor;
    actor->SetMapper(mapper);
    ren1->AddActor(actor);
    renWin->Render();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget3D::onActivateWidget(const bool& t_flag)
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
void ProstateVision::gui::Widget3D::onSetMaximized() const
{
    if (m_tabWidget)
    {
        dynamic_cast<TabWidget*>
            (m_tabWidget)->onMaximize();
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget3D::initData()
{
    m_qtvtkWidget = new QVTKOpenGLNativeWidget(this);
    m_qtvtkWidget->setRenderWindow(vtkNew<vtkGenericOpenGLRenderWindow>());
    m_qtvtkWidget->renderWindow()->SetDoubleBuffer(true);
    // m_vtkWidget = std::make_unique<vtkWidget3D>();
    m_vtkEvents = std::make_unique<vtk::vtkEventFilter>(this);
    setWidgetType(WidgetType::widget3d);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget3D::initView()
{
    m_ui.setupUi(this);
    // setAttribute(Qt::WA_DeleteOnClose);
    auto* const layout = new QVBoxLayout(this);
    layout->setSpacing(0);
    layout->setMargin(0);
    layout->addWidget(m_qtvtkWidget);
    setLayout(layout);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::Widget3D::createConnections()
{
    setFocusPolicy(Qt::FocusPolicy::WheelFocus);
    m_qtvtkWidget->installEventFilter(m_vtkEvents.get());
    Q_UNUSED(connect(m_vtkEvents.get(),
        &vtk::vtkEventFilter::activateWidget,
        this, &Widget3D::onActivateWidget));
    Q_UNUSED(connect(m_vtkEvents.get(),
        &vtk::vtkEventFilter::setMaximized,
        this, &Widget3D::onSetMaximized));
}

//-----------------------------------------------------------------------------
// 延迟初始化，在 QApplication 创建之后调用
void ProstateVision::gui::Widget3D::initAfterQApp()
{
    if (QCoreApplication::instance() == nullptr) {
        qWarning() << "Widget3D::initAfterQApp called before QApplication exists!";
        return;
    }

    initData();
    initView();
    createConnections();
}
