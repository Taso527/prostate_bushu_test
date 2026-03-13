#ifndef WIDGETSCONTROLLER_H
#define WIDGETSCONTROLLER_H

#include <memory>
#include <QString>
#include "widgetscontainer.h"
#include "widgetsrepository.h"
#include "filesimporter.h"

namespace ProstateVision::gui
{
    /**
     * @brief WidgetsController类 - 管理应用程序的所有视图窗口部件
     * 
     * 该类负责创建、组织和控制所有图像显示窗口，管理窗口布局、焦点和最大化等操作，
     * 并处理将图像数据填充到窗口中的逻辑。作为MVC架构中的控制器，协调视图组件与数据层的交互。
     */
    class WidgetsController final : public QObject
    {
        Q_OBJECT
    public:
        /**
         * @brief 构造函数 - 初始化窗口控制器
         */
        WidgetsController();
        /**
         * @brief 析构函数 - 默认实现
         */
        ~WidgetsController() = default;

        //getters
        /**
         * @brief 获取窗口部件仓库指针
         * @return WidgetsRepository指针，用于访问所有创建的窗口部件
         */
        [[nodiscard]] WidgetsRepository* getWidgetsRepository() const { return m_widgetsRepository.get(); }
        /**
         * @brief 获取窗口容器指针
         * @return WidgetsContainer指针，用于管理窗口布局
         */
        [[nodiscard]] WidgetsContainer* getWidgetsContainer() const { return m_widgetsContainer.get(); }
        /**
         * @brief 获取当前活动窗口
         * @return TabWidget指针，指向当前获得焦点的窗口部件
         */
        [[nodiscard]] TabWidget* getActiveWidget() const { return m_activeWidget; }

        //setters
        /**
         * @brief 设置文件导入器
         * @param t_importer 文件导入器指针，用于数据加载和刷新操作
         */
        void setFilesImporter(core::FilesImporter* t_importer) { m_filesImporter = t_importer; }

        /**
         * @brief 创建指定布局的窗口部件
         * @param t_layout 布局类型，决定窗口数量和排列方式
         */
        void createWidgets(const WidgetsContainer::layouts& t_layout);
        /**
         * @brief 创建MPR或3D窗口部件
         * @param t_type 窗口类型，指定创建MPR或3D窗口
         */
        void createWidgetMPR3D(const WidgetBase::WidgetType& t_type) const;
        /**
         * @brief 创建3D窗口
         */
        void createWidget3D() const;
        // void applyTransformation(const transformationType& t_type) const;
        /**
         * @brief 重置所有窗口数据
         * 
         * 清空当前所有窗口中的图像数据，但保留窗口结构
         */
        void resetData();
        /**
         * @brief 等待所有渲染线程完成
         * 
         * 确保所有窗口中的图像渲染操作都已完成
         */
        void waitForRenderingThreads() const;

    public slots:
        /**
         * @brief 设置活动窗口槽函数
         * @param t_widget 要设置为活动状态的窗口部件
         */
        void setActiveWidget(TabWidget* t_widget);
        /**
         * @brief 最大化/还原窗口槽函数
         * @param t_widget 要最大化或还原的窗口部件
         */
        void setMaximize(TabWidget* t_widget) const;
        /**
         * @brief 向可用窗口填充图像数据
         * @param t_series 图像序列指针
         * @param t_image 图像数据指针
         */
        void populateWidget(core::Series* t_series, core::Image* t_image) const;

    private:
        // 路径配置参数
        /**
         * @brief 前列腺分区和病变预测结果文件路径
         */
        QString m_pztzPath = "C:/Users/86130/Desktop/ProstateAI/result/pz_tz_lesion.nii.gz";
        
        // 核心控制器和组件
        /**
         * @brief 窗口仓库 - 管理所有创建的窗口部件
         */
        std::unique_ptr<WidgetsRepository> m_widgetsRepository = {};
        /**
         * @brief 窗口容器 - 负责窗口布局管理
         */
        std::unique_ptr<WidgetsContainer> m_widgetsContainer = {};
        /**
         * @brief 当前活动窗口
         */
        TabWidget* m_activeWidget = {};
        /**
         * @brief 文件导入器指针
         */
        core::FilesImporter* m_filesImporter = {};
        /**
         * @brief 3D窗口部件指针
         */
        TabWidget* m_widget3D = {};

        /**
         * @brief 初始化数据成员
         */
        void initData();
        /**
         * @brief 创建或移除窗口以匹配指定数量
         * @param t_nrWidgets 所需窗口数量
         */
        void createRemoveWidgets(const std::size_t& t_nrWidgets);
        /**
         * @brief 创建窗口部件间的信号连接
         */
        void createConnections() const;
        /**
         * @brief 重置窗口部件间的信号连接
         */
        void resetConnections();
        /**
         * @brief 创建新的窗口部件
         * @return 新创建的TabWidget指针
         */
        [[nodiscard]] TabWidget* createNewWidget() const;
        /**
         * @brief 查找下一个可用的窗口部件
         * @return 可用窗口指针，如果没有可用窗口则返回nullptr
         */
        [[nodiscard]] TabWidget* findNextAvailableWidget() const;
        /**
         * @brief 根据布局类型计算所需窗口数量
         * @param t_layout 布局类型
         * @return 所需窗口数量
         */
        [[nodiscard]] std::size_t computeNumberWidgetsFromLayout(const WidgetsContainer::layouts& t_layout);
    };
}

#endif // WIDGETSCONTROLLER_H
