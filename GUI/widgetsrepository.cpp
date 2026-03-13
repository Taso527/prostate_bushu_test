#include "widgetsrepository.h"

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetsRepository::removeWidget()
{
    auto* widget = m_widgets.back();
    delete widget;
    widget = nullptr;
    m_widgets.pop_back();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetsRepository::removeWidget3D()
{
    m_widgets.pop_back();
}
