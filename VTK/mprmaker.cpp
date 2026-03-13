#include <vtkDICOMMetaData.h>
#include <vtkImageData.h>
#include <vtkRenderer.h>
#include <vtkImageProperty.h>
#include <vtkCamera.h>
#include <vtkInformation.h>
#include <vtkStreamingDemandDrivenPipeline.h>
#include <vtkImageActor.h>
#include <vtkScalarsToColors.h>
#include <vtkMatrix4x4.h>
#include <vtkImageResliceMapper.h>
#include "mprmaker.h"
#include "image.h"
#include "series.h"
#include <QDebug>


//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::SetRenderWindows(const vtkSmartPointer<vtkRenderWindow>& t_sagittalWindow,
                                                     const vtkSmartPointer<vtkRenderWindow>& t_coronalWindow,
                                                     const vtkSmartPointer<vtkRenderWindow>& t_axialWindow)
{
    m_renderWindow[0] = t_sagittalWindow;
    m_renderWindow[1] = t_coronalWindow;
    m_renderWindow[2] = t_axialWindow;
    //12.10添加
    qDebug() << "[MPRMaker] windows received:"
        << m_renderWindow[0]
        << m_renderWindow[1]
        << m_renderWindow[2];

}

//-----------------------------------------------------------------------------
vtkImageReslice* ProstateVision::vtk::MPRMaker::getOriginalValueImageReslice(const int t_plane)
{
    m_originalValuesReslicer[t_plane]->SetResliceAxes(m_reslicer[t_plane]->GetResliceAxes());
    return m_originalValuesReslicer[t_plane];
}

// ���ຯ������ createMPR, renderPlaneOffScreen �ȣ����ֲ��䡣

//-----------------------------------------------------------------------------
double ProstateVision::vtk::MPRMaker::getCenterSliceZPosition(const int t_plane) const
{
    int* const extent = m_reader->GetOutput()->GetExtent();
    return 0.5 * (extent[t_plane * 2] + extent[t_plane * 2 + 1]);
}

//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::create3DMatrix()
{
    qDebug() << "[MPR] create3DMatrix() called";

    if (!m_series)
    {
        m_series = m_image ? m_image->getParentObject() : nullptr;
    }

    // debug: print whether m_image and m_series exist
    qDebug() << "[MPR] m_image is" << (m_image ? "present" : "null")
        << ", m_series is" << (m_series ? "present" : "null")
        << ", m_image->isMultiFrame() is" << (m_image ? m_image->getIsMultiFrame() : false);

    // choose reader based on whether image is multi-frame or series of single frames
    m_reader =
        (m_image && m_image->getIsMultiFrame())
        ? m_image->getImageReader()
        : (m_series ? m_series->getReaderForAllSingleFrameImages() : nullptr);

    // 检查 m_reader 是否正确初始化
    if (!m_reader) {
        qDebug() << "[MPR] ERROR: m_reader is null after create3DMatrix()";
        qDebug() << "[MPRMaker] Initializing vtkDICOMReader.";
        m_reader = vtkSmartPointer<vtkDICOMReader>::New();  // 初始化 m_reader
    }

    // ensure reader has read data
    qDebug() << "[MPR] Calling m_reader->Update() to ensure output is available";
    m_reader->Update();

    // quick dump of output meta
    if (m_reader->GetOutput()) {
        int dims[3];
        double spacing[3];
        m_reader->GetOutput()->GetDimensions(dims);
        m_reader->GetOutput()->GetSpacing(spacing);
        qDebug() << "[MPR] Reader output dims:" << dims[0] << dims[1] << dims[2];
        qDebug() << "[MPR] Reader spacing:" << spacing[0] << spacing[1] << spacing[2];
    }
    else {
        qDebug() << "[MPR] WARNING: m_reader->GetOutput() == nullptr after Update()";
    }
}


//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::createMPR()
{
    qDebug() << "[MPRMaker] createMPR() called"; 
  
    createMprViews();
    qDebug() << "[MPRMaker] createMPR() finished";  


    qDebug() << "[MPR] createMPR() called";
    if (!m_reader) {
        qDebug() << "[MPR] m_reader is null in createMPR(); calling create3DMatrix()";
        create3DMatrix();
    }
    if (m_reader) {
        qDebug() << "[MPR] m_reader present, proceed to createMprViews()";
        createMprViews();
    }
    else {
        qDebug() << "[MPR] ERROR: cannot create MPR because m_reader is still null";
    }
}


//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::resetMatrixesToInitialPosition()
{
    setInitialMatrix();
    for (auto i = 0; i < 3; ++i)
    {
        setMiddleSlice(i, m_reader);
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::resetWindowLevel()
{
    const double level =
        m_reader->GetMetaData()->Get(DC::WindowCenter).AsInt();
    const double window =
        m_reader->GetMetaData()->Get(DC::WindowWidth).AsInt();
    if (!m_colorMap)
    {
        m_colorMap = vtkSmartPointer<vtkScalarsToColors>::New();
    }
    m_colorMap->SetRange(level - 0.5 * window, level + 0.5 * window);
}

//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::initialize()
{
    for (auto i = 0; i < 3; ++i)
    {
        m_reslicer[i] = vtkSmartPointer<vtkImageResliceToColors>::New();
        m_originalValuesReslicer[i] = vtkSmartPointer<vtkImageReslice>::New();
    }
    setInitialMatrix();
}

//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::setInitialMatrix()
{
    vtkNew<vtkMatrix4x4> axialMatrix;
    axialMatrix->DeepCopy(m_axialMatrix);
    m_reslicer[2]->SetResliceAxes(axialMatrix);
    vtkNew<vtkMatrix4x4> sagittalMatrix;
    sagittalMatrix->DeepCopy(m_sagittalMatrix);
    m_reslicer[0]->SetResliceAxes(sagittalMatrix);
    vtkNew<vtkMatrix4x4> coronalMatrix;
    coronalMatrix->DeepCopy(m_coronalMatrix);
    m_reslicer[1]->SetResliceAxes(coronalMatrix);
}

//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::createMprViews()
{
    for (auto i = 0; i < 3; i++)
    {
        renderPlaneOffScreen(i);
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::setMiddleSlice(const int t_plane, const vtkSmartPointer<vtkDICOMReader>& t_reader)
{
    if (!t_reader) {
        qDebug() << "[MPR] setMiddleSlice: t_reader is null!";
        return;
    }
    // Ensure reader update
    t_reader->Update();

    // Check output exists
    vtkImageData* outImg = t_reader->GetOutput();
    if (!outImg) {
        qDebug() << "[MPR] setMiddleSlice: t_reader->GetOutput() == nullptr";
        return;
    }

    int extent[6];
    outImg->GetExtent(extent); // safe copy of extent
    double spacing[3];
    outImg->GetSpacing(spacing);
    double origin[3];
    outImg->GetOrigin(origin);

    qDebug() << "[MPR] setMiddleSlice: extent =" << extent[0] << extent[1] << extent[2] << extent[3] << extent[4] << extent[5];
    qDebug() << "[MPR] setMiddleSlice: spacing =" << spacing[0] << spacing[1] << spacing[2];
    qDebug() << "[MPR] setMiddleSlice: origin =" << origin[0] << origin[1] << origin[2];

    // compute center (use extent values safely)
    double center[3];
    center[0] = origin[0] + spacing[0] * 0.5 * (extent[0] + extent[1]);
    center[1] = origin[1] + spacing[1] * 0.5 * (extent[2] + extent[3]);
    center[2] = origin[2] + spacing[2] * 0.5 * (extent[4] + extent[5]);

    if (!m_reslicer[t_plane] || !m_reslicer[t_plane]->GetResliceAxes()) {
        qDebug() << "[MPR] setMiddleSlice: reslicer or reslicer axes is null for plane" << t_plane;
        return;
    }

    m_reslicer[t_plane]->GetResliceAxes()->SetElement(0, 3, center[0]);
    m_reslicer[t_plane]->GetResliceAxes()->SetElement(1, 3, center[1]);
    m_reslicer[t_plane]->GetResliceAxes()->SetElement(2, 3, center[2]);

    qDebug() << "[MPR] setMiddleSlice: center set to" << center[0] << center[1] << center[2];
}


//-----------------------------------------------------------------------------
void ProstateVision::vtk::MPRMaker::renderPlaneOffScreen(const int t_plane)
{
    qDebug() << "[MPR] renderPlaneOffScreen called for plane" << t_plane
        << "m_reader:" << m_reader
        << "renderWindow:" << m_renderWindow[t_plane];

    if (!m_reader) {
        qDebug() << "[MPR] ERROR: m_reader is null in renderPlaneOffScreen";
        return;
    }

    // Ensure reader has data
    m_reader->Update();

    vtkImageData* img = m_reader->GetOutput();
    if (!img) {
        qDebug() << "[MPR] ERROR: m_reader->GetOutput() == nullptr";
        return;
    }

    int dims[3];
    img->GetDimensions(dims);
    double spacing[3];
    img->GetSpacing(spacing);
    double origin[3];
    img->GetOrigin(origin);

    qDebug() << "[MPR] Reader output dimensions:" << dims[0] << dims[1] << dims[2];
    qDebug() << "[MPR] Reader spacing:" << spacing[0] << spacing[1] << spacing[2];
    qDebug() << "[MPR] Reader origin:" << origin[0] << origin[1] << origin[2];

    // Check: need dims[2] >= 2 for meaningful MPR (ideally >1)
    if (dims[2] <= 1) {
        qDebug() << "[MPR] WARNING: volume depth <= 1 (no stack of slices). MPR will not show meaningful orthoplane.";
        // still continue but likely nothing will render �� you can return early if you prefer
        // return;
    }

    // Check renderWindow exists
    if (!m_renderWindow[t_plane]) {
        qDebug() << "[MPR] ERROR: render window is null for plane" << t_plane;
        return;
    }

    // existing code below (set middle slice, colorMap, set input data etc.)
    // ...

    const double level = m_initialWindow == 0
                             ? m_reader->GetMetaData()->Get(DC::WindowCenter).AsInt()
                             : m_initialWindow;
    const double window = m_initialLevel == 0 ? m_reader->GetMetaData()->Get(DC::WindowWidth).AsInt() : m_initialLevel;
    setMiddleSlice(t_plane, m_reader);
    if (!m_colorMap)
    {
        m_colorMap = vtkSmartPointer<vtkScalarsToColors>::New();
        m_colorMap->SetRange(level - 0.5 * window, level + 0.5 * window);
    }
    m_reslicer[t_plane]->SetInputData(m_reader->GetOutput());
    m_reslicer[t_plane]->BypassOff();
    //������������������������������������������������������������������������
    //�����ݴ���MPR֮ǰ����һ��qDebug()
    qDebug() << "[MPR] Setting reslicer input data and information input";
    m_reslicer[t_plane]->SetInformationInput(m_reader->GetOutput());
    m_reslicer[t_plane]->SetOutputDimensionality(2);
    m_reslicer[t_plane]->SetSlabNumberOfSlices(0);
    m_reslicer[t_plane]->SetLookupTable(m_colorMap);
    m_reslicer[t_plane]->SetOutputFormatToRGB();
    m_reslicer[t_plane]->Update();
    //������������������������������������������������������������������������
    //��update֮���ӡreslicer���dims/range
    vtkImageData* resOut = vtkImageData::SafeDownCast(m_reslicer[t_plane]->GetOutput());
    if (resOut) {
        int rdims[3];
        resOut->GetDimensions(rdims);
        double rrange[2];
        resOut->GetScalarRange(rrange);
        qDebug() << "[MPR] reslicer output dims:" << rdims[0] << rdims[1] << rdims[2] << " range:" << rrange[0] << rrange[1];
    }
    else {
        qDebug() << "[MPR] reslicer output is null";
    }
    //������������������������������������������������������������������������
    m_originalValuesReslicer[t_plane]->SetInputData(m_reader->GetOutput());
    m_originalValuesReslicer[t_plane]->SetInformationInput(m_reader->GetOutput());
    m_originalValuesReslicer[t_plane]->SetOutputDimensionality(2);
    m_originalValuesReslicer[t_plane]->SetResliceAxes(m_reslicer[t_plane]->GetResliceAxes());
    m_originalValuesReslicer[t_plane]->Update();
    vtkNew<vtkImageActor> actor;
    vtkNew<vtkRenderer> renderer;
    vtkNew<vtkImageResliceMapper> mapper;
    mapper->SeparateWindowLevelOperationOff();
    mapper->SetInputConnection(m_reslicer[t_plane]->GetOutputPort());
    actor->GetProperty()->SetInterpolationTypeToCubic();
    actor->SetMapper(mapper);
    renderer->AddActor(actor);
    renderer->SetBackground(0, 0, 0);
    renderer->GetActiveCamera()->SetParallelProjection(1);
    renderer->ResetCamera();
    m_renderWindow[t_plane]->AddRenderer(renderer);
    m_renderWindow[t_plane]->Render();
}
