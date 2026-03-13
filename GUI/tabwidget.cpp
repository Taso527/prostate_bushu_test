#include <QFocusEvent>
#include <qstyle.h>
#include <QMimeData>
#include <QJsonDocument>
#include <QTabBar>
#include <QDebug>
#include <QTimer> // [新增] 用于异步延时调用
#include "widgetmpr.h"
#include "tabwidget.h"
#include "study.h"
#include "patient.h"
#include "widget2d.h"
#include "widget3d.h"

ProstateVision::gui::TabWidget::TabWidget(QWidget* parent)
    : QWidget(parent)
{
    m_ui.setupUi(this);
//    dynamic_cast<QTabWidget*>
//        (findChild<QTabWidget*>("tab"))->
//        setStyleSheet(inActiveTabStyle);
//    setStyleSheet(inActiveTabStyle);
    setAcceptDrops(true);
    Q_UNUSED(connect(m_ui.tab, &QTabWidget::tabCloseRequested,
                     this, &ProstateVision::gui::TabWidget::closeWidget));
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::createWidget2D()
{
    delete m_tabbedWidget;
    m_tabbedWidget = new Widget2D(this);
    m_tabbedWidget->setWidgetType(WidgetBase::WidgetType::widget2d);
    m_ui.tab->addTab(m_tabbedWidget, {}, "2D");
    m_ui.tab->setTabsClosable(true);
    m_ui.tab->tabBar()->setTabButton(0, QTabBar::RightSide, nullptr);
    m_ui.tab->tabBar()->setTabButton(0, QTabBar::LeftSide, nullptr);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::createWidget3D(const QString& pztzPath)
{
    delete m_tabbedWidget;
    m_tabbedWidget = new Widget3D(this, pztzPath);
    m_tabbedWidget->setWidgetType(WidgetBase::WidgetType::widget3d);
    m_ui.tab->addTab(m_tabbedWidget, {}, "3D");
    m_ui.tab->setTabsClosable(true);
    m_ui.tab->tabBar()->setTabButton(0, QTabBar::RightSide, nullptr);
    m_ui.tab->tabBar()->setTabButton(0, QTabBar::LeftSide, nullptr);
}

//-----------------------------------------------------------------------------
using ProstateVision::gui::WidgetMPR; // 可选，方便书写

void ProstateVision::gui::TabWidget::createWidgetMPR3D(const WidgetBase::WidgetType& t_type)
{
    if (!canCreateWidgetMPR3D())
    {
        return;
    }

    WidgetBase* widget = nullptr;
    QString name;

    if (t_type == WidgetBase::WidgetType::widget3d)
    {
        widget = new WidgetMPR(this);
        name = "Volume";
    }
    else
    {
        widget = new WidgetMPR(this);
        name = "MPR";
    }

    // 1. 设置数据和类型
    widget->setSeries(m_tabbedWidget->getSeries());
    widget->setImage(m_tabbedWidget->getImage());
    widget->setWidgetType(t_type); // <--- 关键：确保类型被设置

    // 2. 先添加到界面，触发 showEvent (从而调用 initAfterQApp 来创建 m_widgetMPR)
    int newIndex = m_ui.tab->addTab(widget, name);
    m_ui.tab->setCurrentIndex(newIndex);
    widget->setVisible(true);

    // 3. 延时调用 render()。
    // 此时 showEvent 已经完成，m_widgetMPR 已经创建且非空。
    QTimer::singleShot(50, widget, [widget]() {
        if (widget) {
            widget->render();
        }
        });
}


//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::resetWidget()
{
    auto* const widget = dynamic_cast<Widget2D*>(m_tabbedWidget);
    widget->getFuture().waitForFinished();
    delete m_tabbedWidget;
    m_tabbedWidget = nullptr;
    while (m_ui.tab->count())
    {
        delete m_ui.tab->widget(0);
    }
    createWidget2D();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::resetWidget3D()
{
    auto* const widget = dynamic_cast<Widget3D*>(m_tabbedWidget);
    delete m_tabbedWidget;
    m_tabbedWidget = nullptr;
    while (m_ui.tab->count())
    {
        delete m_ui.tab->widget(0);
    }
}

//-----------------------------------------------------------------------------
ProstateVision::gui::WidgetBase::WidgetType ProstateVision::gui::TabWidget::getWidgetType() const
{
    return m_tabbedWidget
               ? m_tabbedWidget->getWidgetType()
               : WidgetBase::WidgetType::none;
}

//-----------------------------------------------------------------------------
ProstateVision::gui::WidgetBase* ProstateVision::gui::TabWidget::getActiveTabbedWidget() const
{
    return dynamic_cast<WidgetBase*>(m_ui.tab->widget(m_ui.tab->currentIndex()));
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::setTabTitle(const int& t_index, const QString& t_name) const
{
    m_ui.tab->setTabText(t_index, t_name);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::onFocus(const bool& t_flag)
{
    m_isActive = t_flag;
    auto* const tab =
        dynamic_cast<QTabWidget*>(findChild<QTabWidget*>("tab"));
    tab->setProperty("active", t_flag);
    if (m_isActive)
    {
        // tab->setStyleSheet(activeTabStyle);
        // setStyleSheet(activeTabStyle);
        emit focused(this);
    }
    else
    {
        // tab->setStyleSheet(inActiveTabStyle);
        // setStyleSheet(inActiveTabStyle);
    }
    style()->unpolish(tab);
    style()->polish(tab);
    update();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::onMaximize()
{
    emit setMaximized(this);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::closeWidget(const int& t_index) const
{
    delete m_ui.tab->widget(t_index);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::focusInEvent(QFocusEvent* event)
{
    if (event->reason() == Qt::FocusReason::MouseFocusReason
        && !m_isActive)
    {
        onFocus(true);
    }
    QWidget::focusInEvent(event);
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::dragEnterEvent(QDragEnterEvent* event)
{
    qDebug() << "[TabWidget] dragEnterEvent mimeTypes:" << event->mimeData()->formats();
    // 仅接受文本（你 createMimeData 用 text）
    if (event->mimeData()->hasText()) {
        event->acceptProposedAction();
        qDebug() << "[TabWidget] drag accepted";
    }
    else {
        event->ignore();
        qDebug() << "[TabWidget] drag ignored (no text)";
    }
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::dragLeaveEvent(QDragLeaveEvent* event)
{
    qDebug() << "[TabWidget] dragLeaveEvent";
    event->accept();
}

//-----------------------------------------------------------------------------
void ProstateVision::gui::TabWidget::dropEvent(QDropEvent* event)
{
    qDebug() << "[TabWidget] dropEvent";
    const QString data = event->mimeData()->text();
    qDebug() << "[TabWidget] drop raw data:" << data;
    if (data.isEmpty()) {
        qDebug() << "[TabWidget] drop data empty";
        event->ignore();
        return;
    }
    auto const [series, image] = getDropData(data);
    if (!series || !image) {
        qDebug() << "[TabWidget] drop parsed invalid pointers series:" << series << "image:" << image;
        event->ignore();
        return;
    }

    // —— 不要立刻 resetWidget()（会删除当前 tab），而是把数据填到“当前 active widget”或为其新建 tab
    WidgetBase* targetWidget = getActiveTabbedWidget();
    if (!targetWidget) {
        qDebug() << "[TabWidget] no active widget, creating default 2D";
        createWidget2D();
        targetWidget = getActiveTabbedWidget();
    }

    // 填充数据到对应 widget（populateWidget 现在会根据类型分发）
    populateWidgetForTarget(targetWidget, series, image);

    event->acceptProposedAction();
}

// [tabwidget.cpp] - 修正后的 populateWidget 函数
void ProstateVision::gui::TabWidget::populateWidget(core::Series* t_series, core::Image* t_image)
{
    qDebug() << "[TabWidget] populateWidget";

    // 关键修正：将 m_tabbedWidget 转换为通用基类 WidgetBase*
    auto* const widget = dynamic_cast<Widget2D*>(m_tabbedWidget);

    // 如果转换失败（通常不会，除非 m_tabbedWidget 被设置为 nullptr 或其他类型）
    if (!widget)
    {
        qWarning() << "[TabWidget] populateWidget failed: Active tab widget is not a valid WidgetBase*";
        return;
    }

    // 以下逻辑现在可以对 WidgetMPR 和 Widget2D 都有效
    widget->setSeries(t_series);
    widget->setImage(t_image);

    auto* const study = t_series->getParentObject();
    widget->setIndexes(study->getParentObject()->getIndex(),
        study->getIndex(), t_series->getIndex(),
        t_image->getIndex());

    widget->setIsImageLoaded(true);

    // 触发渲染，对于 MPR/3D 可能是异步渲染
    widget->render();

    // 强制更新和重绘，确保 VTK/Qt 渲染刷新
    widget->update();

    if (!m_isActive)
    {
        auto* ev = new QFocusEvent(QEvent::FocusIn,
            Qt::FocusReason::MouseFocusReason);
        focusInEvent(ev);
        delete ev;
    }
}
//新增，将populateWidget()换掉
void ProstateVision::gui::TabWidget::populateWidgetForTarget(WidgetBase* t_widget, core::Series* t_series, core::Image* t_image)
{
    qDebug() << "[TabWidget] populateWidgetForTarget, widget ptr:" << reinterpret_cast<void*>(t_widget);

    if (!t_widget) return;

    // CASE 1: Widget2D
    if (auto* w2 = dynamic_cast<Widget2D*>(t_widget))
    {
        qDebug() << "[TabWidget] target is Widget2D";
        w2->setSeries(t_series);
        w2->setImage(t_image);
        auto* const study = t_series->getParentObject();
        w2->setIndexes(study->getParentObject()->getIndex(),
            study->getIndex(), t_series->getIndex(),
            t_image->getIndex());
        w2->setIsImageLoaded(true);
        w2->render();
        return;
    }

    // CASE 2: WidgetMPR
    if (auto* wm = dynamic_cast<WidgetMPR*>(t_widget))
    {
        qDebug() << "[TabWidget] target is WidgetMPR";
        wm->setSeries(t_series);
        wm->setImage(t_image);
        // 确保在 MPR 中也有 setSeries/setImage 的实现。然后再 render。
        wm->render();
        return;
    }

    // CASE 3: Widget3D
    if (auto* w3 = dynamic_cast<Widget3D*>(t_widget))
    {
        qDebug() << "[TabWidget] target is Widget3D";
        w3->setSeries(t_series);
        w3->setImage(t_image);
        w3->render();
        return;
    }

    // 其它类型：尝试通过 base 类接口
    qDebug() << "[TabWidget] target unknown type, trying generic set";
    t_widget->setSeries(t_series);
    t_widget->setImage(t_image);
    t_widget->render();
}


//-----------------------------------------------------------------------------
std::tuple<ProstateVision::core::Series*, ProstateVision::core::Image*> ProstateVision::gui::TabWidget::getDropData(const QString& t_data)
{
    qDebug() << "[TabWidget] getDropData raw:" << t_data;

    const auto jsonDoc = QJsonDocument::fromJson(t_data.toUtf8());
    if (!jsonDoc.isObject()) {
        qDebug() << "[TabWidget] ERROR: Invalid JSON format";
        return { nullptr, nullptr };
    }

    const auto obj = jsonDoc.object();
    QString sStr = obj["Series"].toString();
    QString iStr = obj["Image"].toString();
    qDebug() << "[TabWidget] json Series/Image strings:" << sStr << iStr;

    auto* sPtr = reinterpret_cast<core::Series*>(sStr.toULongLong(nullptr, 16));
    auto* iPtr = reinterpret_cast<core::Image*>(iStr.toULongLong(nullptr, 16));
    qDebug() << "[TabWidget] parsed pointers:" << sPtr << iPtr;

    return std::make_tuple(sPtr, iPtr);
}

//-----------------------------------------------------------------------------
bool ProstateVision::gui::TabWidget::canCreateWidgetMPR3D() const
{
    auto* const series = m_tabbedWidget->getSeries();
    return m_tabbedWidget->getImage() &&
           (series->getSinlgeFrameImages().size() > 2
            || !series->getMultiFrameImages().empty());
}

