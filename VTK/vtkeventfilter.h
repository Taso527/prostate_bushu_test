#ifndef VTKEVENTFILTER_H
#define VTKEVENTFILTER_H

#include <QObject>

namespace ProstateVision::vtk
{
    class vtkEventFilter final : public QObject
    {
        Q_OBJECT
    public:
        explicit vtkEventFilter(QObject* t_parent) : QObject(t_parent) {}
        ~vtkEventFilter() = default;

    signals:
        void activateWidget(const bool& t_flag, QObject* t_object = nullptr);
        void setMaximized();

    protected:
        bool eventFilter(QObject* t_watched, QEvent* t_event) override;
    };
}

#endif // VTKEVENTFILTER_H
