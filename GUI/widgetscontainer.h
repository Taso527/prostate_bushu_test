#ifndef WIDGETSCONTAINER_H
#define WIDGETSCONTAINER_H

#include "ui_widgetscontainer.h"
#include "tabwidget.h"

namespace ProstateVision::gui
{
    class WidgetsContainer final : public QWidget
    {
        Q_OBJECT
    public:
        explicit WidgetsContainer(QWidget* t_parent = Q_NULLPTR);
        ~WidgetsContainer() = default;

        enum class layouts
        {
            none,
            row22,
            row33
        };

        //getters
        Ui::WidgetsContainer getUI() const { return m_ui; }

        //setters
        void setWidgetReference(std::vector<TabWidget*>* t_widgetsReference) {
            m_widgetsReference = t_widgetsReference; }

        void setLayout(const layouts& t_layout) const;
        // void setLayout3D(const layouts& t_layout, TabWidget* t_widget) const;

    signals:
        // void applyTransformation(const transformationType& t_type);
        void closePatients();
        // void createWidget3D();
        void createWidgetMPR();

    private slots:
        // void onApplyTransformation();
        void onClosePatients();
        // void onCreateWidget3D();
        void onCreateWidgetMPR();

    private:
        Ui::WidgetsContainer m_ui = {};
        std::vector<TabWidget*>* m_widgetsReference = {};

        void initView();
        // void setProperties() const;

        void Row22() const;
        void Row33() const;
    };
}


#endif // WIDGETSCONTAINER_H
