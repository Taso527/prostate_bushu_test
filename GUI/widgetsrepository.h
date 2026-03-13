#ifndef WIDGETSREPOSITORY_H
#define WIDGETSREPOSITORY_H

#include "tabwidget.h"

namespace ProstateVision::gui
{
    class WidgetsRepository
    {
        public:
            WidgetsRepository() = default;
            ~WidgetsRepository() = default;

            //getters
            [[nodiscard]] std::vector<TabWidget*>& getWidgets() { return m_widgets; }

            void addWidget(TabWidget* t_widget) { m_widgets.push_back(t_widget); }
            void removeWidget();
            void removeWidget3D();

        private:
            std::vector<TabWidget*> m_widgets = {};
    };
}

#endif // WIDGETSREPOSITORY_H
