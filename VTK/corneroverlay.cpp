#include "corneroverlay.h"

//-----------------------------------------------------------------------------
vtkOpenGLTextActor* ProstateVision::vtk::CornerOverlay::getTextActor()
{
    initTextActor();
    return m_textActor;
}

//-----------------------------------------------------------------------------
std::string ProstateVision::vtk::CornerOverlay::getOverlayFromInfo()
{
    std::string values;
    for (const auto& value : m_overlaysInfo)
    {
        values.append(value.second);
    }
    return values;
}
