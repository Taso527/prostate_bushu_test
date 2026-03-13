#ifndef WIDGETMPR_H
#define WIDGETMPR_H

#include <QFuture>
#include <QVTKOpenGLNativeWidget.h>
#include "ui_widgetmpr.h"
#include "vtkwidgetmpr.h"
#include "toolbarwidgetmpr.h"
#include "widgetbase.h"

namespace ProstateVision::gui
{
    class WidgetMPR final : public WidgetBase
    {
        Q_OBJECT
    public:
        explicit WidgetMPR(QWidget* parent = Q_NULLPTR);
        ~WidgetMPR() { m_future.waitForFinished(); }

        //getters
        [[nodiscard]] QFuture<void> getFuture() const { return m_future; }

        void render() override;
        void initAfterQApp();
        //12.30三视图叠加分割
        void showSegmentationOverlay();

    signals:
        void finishedRenderAsync();
    //m_widgetmprΪ��
    protected:
        void showEvent(QShowEvent* event) override;

    private slots:
        void onActivateResliceWidget(const bool& t_flag) const;
        void onResetResliceWidget() const;
        void onSetMaximized() const;
        void onActivateWidget(const bool& t_flag, QObject* t_object);
        void onFinishedRenderAsync();

    private:
        Ui::WidgetMPR m_ui = {};
        QVTKOpenGLNativeWidget* m_qtvtkWidgets[3] = {};
        std::unique_ptr<vtk::vtkWidgetMPR> m_widgetMPR = {};
        ToolbarWidgetMPR* m_toolbar = {};
        QFuture<void> m_future = {};

        void initData() override;
        void initView() override;
        void createConnections() override;
        void startLoadingAnimation() override;
        void static onRenderAsync(WidgetMPR* t_self);
        ProstateVision::vtk::MPRMaker* m_mprMaker;
        bool m_isViewInitialized = false; // ����ȷ��ֻ��ʼ��һ��
    };
}

#endif // WIDGETMPR_H
