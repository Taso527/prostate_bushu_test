#ifndef VTKWIDGETMPR_H
#define VTKWIDGETMPR_H

#include <vtkAxisActor2D.h>
#include "vtkwidgetbase.h"
#include "mprmaker.h"
#include "vtkwidgetoverlay.h"
#include "vtkreslicewidget.h"
#include "vtkwidgetmprcallback.h"

namespace ProstateVision::vtk
{
    class vtkWidgetMPR final : public vtkWidgetBase
    {
    public:
        vtkWidgetMPR() { initializeWidget(); }
        ~vtkWidgetMPR();

        //getters
        [[nodiscard]] int getNumberOfRenderWindow(vtkRenderWindow* t_window) const;

        //setters
        void setInteractor([[maybe_unused]] const vtkSmartPointer<vtkRenderWindowInteractor>& t_interactor) override {}
        void setActiveRenderWindow(vtkRenderWindow* t_window) { m_activeRenderWindow = t_window; }
        void setWindowLevel(const int& t_window, const int& t_level);
        void setCameraCentered(const int& t_centered) const;
        void setShowCursor(const bool& t_flag) const { m_resliceWidget->setVisible(t_flag); }

        void render() override;
        void resetResliceWidget();
        void changeWindowLevel(vtkRenderWindow* t_renderWindow, const int& t_window,
                               const int& t_level, bool t_append = true);
        void create3DMatrix() const;
        //12.10添加——接收外部传入的widgetmpr————————————
        

        // 新增 setter（WidgetMPR 调用）
        void setMPRMaker(ProstateVision::vtk::MPRMaker* maker)
        {
            m_mprMaker = maker;
        }
        //——————————————————————————————

        //12.30真正叠加到三个renderer
        void showSegmentationOverlay(
            const QString& sag,
            const QString& cor,
            const QString& axi);


    private:
        vtkSmartPointer<vtkWidgetMPRCallback> m_callback = {};
        vtkSmartPointer<vtkResliceWidget> m_resliceWidget = {};
        //vtkSmartPointer<vtkRenderWindowInteractor> m_interactors[3];


        //12.10注释
        //std::unique_ptr<MPRMaker> m_mprMaker = {};

        // 声明（仅声明，不创建、不管理生命周期）
        ProstateVision::vtk::MPRMaker* m_mprMaker = nullptr;

        std::unique_ptr<vtkWidgetOverlay> m_widgetOverlay[3] = {};
        unsigned int m_callbackTags[3] = {};

        void initializeWidget();
        void createResliceWidget();
        void createVTKkWidgetOverlay(vtkRenderWindow* t_window, int& t_windowNumber);
        void refreshOverlayInCorner(vtkRenderWindow* t_window, int t_windowNumber, int t_corner);
        [[nodiscard]] vtkAxisActor2D* createScaleActor(vtkRenderWindow* t_window);
    };
}

#endif // VTKWIDGETMPR_H
