#include "widgetscontroller.h"
#include "widget2d.h"
#include "widgetmpr.h"

/**
 * @file widgetscontroller.cpp
 * @brief WidgetsController类实现 - 管理应用程序的所有视图窗口部件
 * 
 * 该文件实现了WidgetsController类的所有方法，负责窗口的创建、管理、布局控制、
 * 图像数据填充和窗口间的交互等核心功能。
 */

/**
 * @brief 构造函数实现 - 初始化窗口控制器
 * 
 * 在构造函数中调用initData()方法初始化必要的数据结构和组件
 */
ProstateVision::gui::WidgetsController::WidgetsController()
{
    initData();
}


/**
 * @brief 创建指定布局的窗口部件
 * 
 * 根据指定的布局类型创建或调整窗口部件数量，并设置适当的布局和连接
 * @param t_layout 布局类型，决定窗口的数量和排列方式
 */
void ProstateVision::gui::WidgetsController::createWidgets(const WidgetsContainer::layouts& t_layout)
{
    // 1. 重置现有连接和窗口状态
    resetConnections();
    // 2. 根据布局计算并调整窗口数量
    createRemoveWidgets(computeNumberWidgetsFromLayout(t_layout));
    // 3. 设置布局排列方式
    m_widgetsContainer->setLayout(t_layout);
    // 4. 建立窗口之间的信号连接
    createConnections();
    // 5. 将第一个窗口设置为焦点状态
    (*m_widgetsRepository->getWidgets().begin())->onFocus(true);
}

//-----------------------------------------------------------------------------
/**
 * @brief 创建MPR或3D视图窗口部件
 * 
 * 在当前活动窗口中创建指定类型的MPR或3D视图
 * @param t_type 窗口类型，指定创建MPR或3D视图
 * 
 * 正确的调用顺序应该是：
 * 1.创建 WidgetMPR
 * 2.initAfterQApp()
 * 3.把 Image/Series 传给 WidgetMPR
 * 4.最后才调用 render()
 */
void ProstateVision::gui::WidgetsController::createWidgetMPR3D(const WidgetBase::WidgetType& t_type) const
{
    qDebug() << "[Controller] createWidgetMPR3D() called";  // 确保这个方法被调用
    // 创建 MPR 视图的代码
    qDebug() << "[Controller] MPR widget created";  // 确认视图创建成功

    // 检查必要条件：活动窗口存在且包含序列和图像数据
    if (!m_activeWidget || !m_activeWidget->getTabbedWidget()->getSeries()
        || !m_activeWidget->getTabbedWidget()->getImage())
    {
        return;
    }
    // 在活动窗口中创建指定类型的MPR或3D视图
    m_activeWidget->createWidgetMPR3D(t_type);

}

//-----------------------------------------------------------------------------
/**
 * @brief 创建并渲染3D窗口
 * 
 * 触发3D窗口的渲染操作，显示三维重建结果
 */
void ProstateVision::gui::WidgetsController::createWidget3D() const
{
    // 调用3D窗口的渲染方法
    m_widget3D->getTabbedWidget()->render();
}

////-----------------------------------------------------------------------------
//void ProstateVision::gui::WidgetsController::applyTransformation(const transformationType& t_type) const
//{
//    if (auto* const widget2d = dynamic_cast<Widget2D*>(m_activeWidget->getTabbedWidget());
//        widget2d && widget2d->getWidgetType() == WidgetBase::WidgetType::widget2d
//        && widget2d->getFuture().isFinished() && widget2d->getImage())
//    {
//        dynamic_cast<vtkWidget2D*>(widget2d->getWidgetVTK())->applyTransformation(t_type);
//    }
//}

//-----------------------------------------------------------------------------
/**
 * @brief 重置所有窗口数据
 * 
 * 清空所有窗口中的图像数据，但保留窗口结构，并重新初始化3D窗口
 */
void ProstateVision::gui::WidgetsController::resetData()
{
    // 1. 等待渲染线程完成，防止销毁时崩溃
    waitForRenderingThreads();

    //// 2. 关键：清空当前持有的数据引用(12.29更新
    //m_pSeries = nullptr;
    //m_activeWidget = nullptr;

    // 3. 获取所有窗口并重置它们
    const auto widgets = m_widgetsRepository->getWidgets();
    if (widgets.size() > 0)
    {
        // 重置所有2D窗口（除了最后一个3D窗口）
        for (size_t i = 0; i < widgets.size() - 1; ++i)
        {
            TabWidget* widget = widgets[i];
            if (widget->getTabbedWidget()->getImage())
            {
                widget->resetWidget();
            }
        }
        // 重置3D窗口并重新创建
        m_widget3D = m_widgetsRepository->getWidgets().back();
        m_widget3D->resetWidget3D();
        m_widget3D->createWidget3D(m_pztzPath);
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 等待所有渲染线程完成
 * 
 * 确保所有2D窗口中的图像渲染操作都已完成，避免并发问题
 */
void ProstateVision::gui::WidgetsController::waitForRenderingThreads() const
{
    const auto widgets = m_widgetsRepository->getWidgets();
    if (widgets.size() > 0)
    {
        // 等待所有2D窗口的渲染线程完成
        for (size_t i = 0; i < widgets.size() - 1; ++i)
        {
            const auto& widget = widgets[i];
            dynamic_cast<Widget2D*>(widget->getTabbedWidget())
                ->getFuture().waitForFinished();
        }
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 设置活动窗口槽函数
 * 
 * 处理窗口焦点切换，将前一个活动窗口设为非焦点状态，设置新窗口为活动状态
 * @param t_widget 要设置为活动状态的窗口部件
 */
void ProstateVision::gui::WidgetsController::setActiveWidget(TabWidget* t_widget)
{
    // 如果已有活动窗口，将其设为非焦点状态
    if (m_activeWidget)
    {
        m_activeWidget->onFocus(false);
    }
    // 设置新的活动窗口
    m_activeWidget = t_widget;
}

//-----------------------------------------------------------------------------
/**
 * @brief 最大化/还原窗口槽函数
 * 
 * 处理窗口最大化和还原操作，切换窗口的最大化状态并相应地调整其他窗口的可见性
 * @param t_widget 要最大化或还原的窗口部件
 */
void ProstateVision::gui::WidgetsController::setMaximize(TabWidget* t_widget) const
{
    const auto widgets = m_widgetsRepository->getWidgets();
    // 切换窗口的最大化状态
    t_widget->setIsMaximized(!t_widget->getIsMaximized());
    // 根据是否最大化，调整其他窗口的可见性
    for (const auto& widget : widgets)
    {
        if (t_widget != widget)
        {
            widget->setVisible(!t_widget->getIsMaximized());
        }
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 向可用窗口填充图像数据
 * 
 * 查找可用窗口并将图像数据加载到其中，设置必要的参数和连接
 * @param t_series 图像序列指针
 * @param t_image 图像数据指针
 */
void ProstateVision::gui::WidgetsController::populateWidget(core::Series* t_series, core::Image* t_image) const
{
    // 1. 查找下一个可用的窗口
    auto* const widget = findNextAvailableWidget();
    if (widget)
    {
        // 2. 获取窗口的2D视图组件
        auto* const widget2d = dynamic_cast<Widget2D*>(widget->getActiveTabbedWidget());
        if(!widget2d)
        {
            return;
        }
        // 3. 设置数据指针
        //设置窗口类型和数据
        widget2d->setWidgetType(WidgetBase::WidgetType::widget2d);
        widget2d->setSeries(t_series);
        widget2d->setImage(t_image);
        // 设置索引信息（病人、研究、序列、图像层次）
        auto* const study = t_series->getParentObject();
        widget2d->setIndexes(study->getParentObject()->getIndex(),
                             study->getIndex(), t_series->getIndex(),
                             t_image->getIndex());
        // 4. 标记图像已加载并触发渲染
        widget2d->setIsImageLoaded(true);
        widget2d->render();
        // 建立与文件导入器的数据刷新连接
        Q_UNUSED(connect(m_filesImporter, &core::FilesImporter::refreshScrollValues,
                         widget2d, &Widget2D::onRefreshScrollValues));
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 初始化数据成员
 * 
 * 创建窗口仓库和窗口容器实例，并建立它们之间的联系
 */
void ProstateVision::gui::WidgetsController::initData()
{
    // 创建窗口仓库，用于管理所有窗口部件
    m_widgetsRepository = std::make_unique<WidgetsRepository>();
    // 创建窗口容器，用于管理窗口布局
    m_widgetsContainer = std::make_unique<WidgetsContainer>();
    // 建立窗口容器和窗口仓库之间的引用关系
    m_widgetsContainer->setWidgetReference(&m_widgetsRepository->getWidgets());
}

//-----------------------------------------------------------------------------
/**
 * @brief 创建或移除窗口以匹配指定数量
 * 
 * 根据目标窗口数量动态创建或移除窗口，保持一个专用的3D窗口
 * @param t_nrWidgets 所需窗口数量
 */
void ProstateVision::gui::WidgetsController::createRemoveWidgets(const std::size_t& t_nrWidgets)
{
    // 场景1：仓库为空且需要创建新窗口
    if (m_widgetsRepository->getWidgets().size() == 0 && m_widgetsRepository->getWidgets().size() < t_nrWidgets)
    {
        // 创建除3D窗口外的所有窗口
        while (m_widgetsRepository->getWidgets().size() != t_nrWidgets - 1)
        {
            m_widgetsRepository->addWidget(createNewWidget());
        }
        // 创建并添加3D窗口
        if (m_widget3D == nullptr)
        {
            m_widget3D = new TabWidget(m_widgetsContainer.get());
            m_widget3D->createWidget3D(m_pztzPath);
        }
        m_widgetsRepository->addWidget(m_widget3D);
    }
    // 场景2：窗口数量不足，需要添加窗口
    else if (m_widgetsRepository->getWidgets().size() > 0 && m_widgetsRepository->getWidgets().size() < t_nrWidgets)
    {
        // 临时移除3D窗口，添加新窗口后重新添加3D窗口
        m_widget3D = m_widgetsRepository->getWidgets().back();
        m_widget3D->resetWidget3D();
        m_widgetsRepository->removeWidget3D();
        while (m_widgetsRepository->getWidgets().size() != t_nrWidgets - 1)
        {
            m_widgetsRepository->addWidget(createNewWidget());
        }
        m_widgetsRepository->addWidget(m_widget3D);
    }
    // 场景3：窗口数量过多，需要移除窗口
    else if (m_widgetsRepository->getWidgets().size() > 0 && m_widgetsRepository->getWidgets().size() > t_nrWidgets)
    {
        // 临时移除3D窗口，移除多余窗口后重新添加3D窗口
        m_widget3D = m_widgetsRepository->getWidgets().back();
        m_widget3D->resetWidget3D();
        m_widgetsRepository->removeWidget3D();
        while (m_widgetsRepository->getWidgets().size() != t_nrWidgets - 1)
        {
            m_widgetsRepository->removeWidget();
        }
        m_widgetsRepository->addWidget(m_widget3D);
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 创建窗口部件间的信号连接
 * 
 * 建立窗口之间的焦点切换和最大化信号连接
 */
void ProstateVision::gui::WidgetsController::createConnections() const
{
    const auto widgets = m_widgetsRepository->getWidgets();
    // 为每个窗口建立焦点和最大化信号连接
    for (const auto& widget : widgets)
    {
        Q_UNUSED(connect(widget, &TabWidget::focused, this,
                         &WidgetsController::setActiveWidget));
        Q_UNUSED(connect(widget, &TabWidget::setMaximized, this,
                         &WidgetsController::setMaximize));
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 重置窗口部件间的信号连接
 * 
 * 清除所有窗口的连接和状态，重置为初始状态
 */
void ProstateVision::gui::WidgetsController::resetConnections()
{
    // 重置活动窗口指针
    m_activeWidget = nullptr;
    const auto widgets = m_widgetsRepository->getWidgets();
    // 重置每个窗口的状态和连接
    for (const auto& widget : widgets)
    {
        widget->onFocus(false);
        widget->setIsMaximized(false);
        widget->setVisible(true);
        disconnect(widget, &TabWidget::focused, this,
                   &WidgetsController::setActiveWidget);
        disconnect(widget, &TabWidget::setMaximized, this,
                   &WidgetsController::setMaximize);
        // 断开2D窗口与文件导入器的连接
        if (auto* const widget2d = dynamic_cast<Widget2D*>(widget->getTabbedWidget()))
        {
            disconnect(m_filesImporter, &core::FilesImporter::refreshScrollValues,
                       widget2d, &Widget2D::onRefreshScrollValues);
        }
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 创建新的窗口部件
 * 
 * 创建一个新的TabWidget并初始化2D视图功能
 * @return 新创建的TabWidget指针
 */
ProstateVision::gui::TabWidget* ProstateVision::gui::WidgetsController::createNewWidget() const
{
    auto* const widget = new TabWidget(m_widgetsContainer.get());
    widget->createWidget2D();
    return widget;
}

//-----------------------------------------------------------------------------
/**
 * @brief 查找下一个可用的窗口部件
 * 
 * 查找尚未加载图像数据的窗口，用于加载新图像
 * @return 可用窗口指针，如果没有可用窗口则返回nullptr
 */
ProstateVision::gui::TabWidget* ProstateVision::gui::WidgetsController::findNextAvailableWidget() const
{
    const auto widgets = m_widgetsRepository->getWidgets();
    // 使用std::find_if算法查找第一个未加载图像的窗口
    const auto it = std::find_if(widgets.begin(),
                                 widgets.end(), [](TabWidget* t_widget)
                                 {
                                     return !t_widget->getActiveTabbedWidget()->getIsImageLoaded();
                                 });
    // 如果找到则返回该窗口指针，否则返回nullptr
    return it == widgets.end() ? nullptr : *it;
}

//-----------------------------------------------------------------------------
/**
 * @brief 根据布局类型计算所需窗口数量
 * 
 * 根据指定的布局类型计算并返回所需的窗口总数
 * @param t_layout 布局类型
 * @return 所需窗口数量
 */
std::size_t ProstateVision::gui::WidgetsController::computeNumberWidgetsFromLayout(const WidgetsContainer::layouts& t_layout)
{
    // 返回计算的窗口数量公式：布局索引+1乘以2
    return (static_cast<std::size_t>(t_layout)+1)*2ul;
}


