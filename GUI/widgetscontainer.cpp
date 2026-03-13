#include "widgetscontainer.h"

ProstateVision::gui::WidgetsContainer::WidgetsContainer(QWidget* t_parent)
    : QWidget(t_parent)
{
    initView();
    // setProperties();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetsContainer::setLayout(const layouts& t_layout) const
{
    switch (t_layout)
    {
    case layouts::row22:
        Row22();
        break;
    case layouts::row33:
        Row33();
        break;
    default:
        break;
    }
}

// //-----------------------------------------------------------------------------
// void ProstateVision::gui::WidgetsContainer::setLayout3D(const layouts& t_layout, TabWidget* t_widget) const
// {
//     switch (t_layout)
//     {
//     case layouts::row22:
//         m_ui.gridLayout->addWidget(t_widget, 1, 1);
//         break;
//     case layouts::row33:
//         m_ui.gridLayout->addWidget(t_widget, 1, 2);
//         break;
//     default:
//         break;
//     }
// }

////-----------------------------------------------------------------------------
//void ProstateVision::gui::WidgetsContainer::onApplyTransformation()
//{
//    emit applyTransformation(static_cast<transformationType>(sender()
//                                                                 ->property("transformation").toInt()));
//}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetsContainer::onClosePatients()
{
    emit closePatients();
}

////-----------------------------------------------------------------------------
//void ProstateVision::gui::WidgetsContainer::onCreateWidget3D()
//{
//    emit createWidget3D();
//}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetsContainer::onCreateWidgetMPR()
{
    emit createWidgetMPR();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetsContainer::initView()
{
    m_ui.setupUi(this);
}

////-----------------------------------------------------------------------------
//void ProstateVision::gui::WidgetsContainer::setProperties() const
//{
//    m_ui.buttonInvert->setProperty("transformation",
//                                   static_cast<int>(transformationType::invert));
//    m_ui.buttonFlipHorizontal->setProperty("transformation",
//                                           static_cast<int>(transformationType::flipHorizontal));
//    m_ui.buttonFlipVerical->setProperty("transformation",
//                                        static_cast<int>(transformationType::flipVertical));
//    m_ui.buttonRotateLeft->setProperty("transformation",
//                                       static_cast<int>(transformationType::rotateLeft));
//    m_ui.buttonRotateRight->setProperty("transformation",
//                                        static_cast<int>(transformationType::rotateRight));
//}


//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetsContainer::Row22() const
{
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(0), 0, 0);
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(1), 0, 1);
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(2), 1, 0);
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(3), 1, 1);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::WidgetsContainer::Row33() const
{
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(0), 0, 0);
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(1), 0, 1);
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(2), 0, 2);
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(3), 1, 0);
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(4), 1, 1);
    m_ui.gridLayout->addWidget(*&m_widgetsReference->at(5), 1, 2);
}
