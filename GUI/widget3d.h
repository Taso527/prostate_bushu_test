#ifndef WIDGET3D_H
#define WIDGET3D_H

#include <vtkGenericOpenGLRenderWindow.h>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkActor.h>
#include <vtkDiscreteMarchingCubes.h>
#include <vtkLookupTable.h>
#include <vtkWindowedSincPolyDataFilter.h>
#include <vtkNIFTIImageReader.h> 
#include <vtkImageData.h>
#include <vtkNew.h>
#include <vtkPolyDataMapper.h>
#include <vtkRenderer.h>
#include <QString>
#include "ui_widget3d.h"
#include "widgetbase.h"

namespace ProstateVision::gui
{
    class Widget3D final : public WidgetBase
    {
        Q_OBJECT
    public:
        explicit Widget3D(QWidget* parent = Q_NULLPTR, const QString& pztzPath = "");
        ~Widget3D() = default;

        void render() override;
        void initAfterQApp();


    private slots:
        void onActivateWidget(const bool& t_flag);
		void onSetMaximized() const;

    private:
        QString m_pztzPath;
        Ui::Widget3D m_ui = {};
        QVTKOpenGLNativeWidget* m_qtvtkWidget = {};

		void initData() override;
        void initView() override;
		void createConnections() override;
        void startLoadingAnimation() override {}
    };
}

#endif // WIDGET3D_H
