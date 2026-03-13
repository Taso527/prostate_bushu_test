#ifndef VTKWIDGET2D_H
#define VTKWIDGET2D_H

#include "vtkwidgetbase.h"
#include "vtkwidgetdicom.h"
#include "vtkwidgetoverlay.h"

namespace ProstateVision::vtk
{
    /**
     * @brief 2D VTK窗口组件类
     * 
     * 继承自vtkWidgetBase，负责实现DICOM图像的2D显示功能
     */
    class vtkWidget2D final : public vtkWidgetBase
    {
    public:
        /**
         * @brief 默认构造函数
         */
        vtkWidget2D() = default;
        
        /**
         * @brief 默认析构函数
         */
        ~vtkWidget2D() = default;

        /**
         * @brief 获取DICOM图像读取器
         * @return vtkDICOMReader智能指针
         */
        [[nodiscard]] vtkSmartPointer<vtkDICOMReader> getImageReader() const { return m_imageReader; }
        
        /**
         * @brief 获取DICOM窗口组件
         * @return vtkWidgetDICOM智能指针
         */
        [[nodiscard]] vtkSmartPointer<vtkWidgetDICOM> getDCMWidget() const { return m_dcmWidget; }
        /**
         * @brief 获取渲染窗口交互器
         * @return vtkRenderWindowInteractor智能指针
         */
        [[nodiscard]] vtkSmartPointer<vtkRenderWindowInteractor> getInteractor() const { return m_interactor; }

        /**
         * @brief 设置DICOM图像读取器
         * @param t_reader vtkDICOMReader智能指针
         */
        void setImageReader(const  vtkSmartPointer<vtkDICOMReader>& t_reader) { m_imageReader = t_reader; }
        
        /**
         * @brief 设置渲染窗口交互器（重写基类方法）
         * @param t_interactor vtkRenderWindowInteractor智能指针
         */
        void setInteractor(const vtkSmartPointer<vtkRenderWindowInteractor>& t_interactor) override;

        /**
         * @brief 初始化DICOM图像读取器
         */
        void initImageReader();
        
        /**
         * @brief 渲染图像（重写基类方法）
         */
        void render() override;
        
        /**
         * @brief 更新覆盖层的缩放因子信息
         */
        void updateOverlayZoomFactor();
        
        /**
         * @brief 更新覆盖层的HU值信息
         * @param x 鼠标X坐标
         * @param y 鼠标Y坐标
         */
        void updateOverlayHUValue(const int& x, const int& y);
        
        /**
         * @brief 更新覆盖层的图像编号信息
         * @param t_current 当前图像编号
         * @param t_max 最大图像编号
         * @param t_numberOfSeries 序列数量
         */
        void updateOvelayImageNumber(const int& t_current, const int& t_max, const int& t_numberOfSeries);
        
        /**
         * @brief 更新覆盖层的窗口级别应用信息
         * @param t_window 窗口宽度
         * @param t_level 窗口中心
         * @param t_apply 应用标志
         */
        void updateOverlayWindowLevelApply(const int& t_window, const int& t_level, const bool& t_apply);
        
        /**
         * @brief 重置覆盖层
         */
        void resetOverlay();

    private:
        vtkSmartPointer<vtkDICOMReader> m_imageReader = {};              ///< DICOM图像读取器
        vtkSmartPointer<vtkWidgetDICOM> m_dcmWidget = {};                 ///< DICOM窗口组件
        vtkSmartPointer<vtkRenderWindowInteractor> m_interactor = {};     ///< 渲染窗口交互器
        vtkSmartPointer<vtkRenderer> m_vtkWidgetOverlayRenderer = {};     ///< 覆盖层渲染器
        std::unique_ptr<vtkWidgetOverlay> m_widgetOverlay = {};           ///< 覆盖层组件
        bool m_colorsInverted = false;                                   ///< 颜色反转标志

        /**
         * @brief 初始化渲染层
         */
        void initRenderingLayers();
        
        /**
         * @brief 初始化DICOM窗口组件
         */
        void initWidgetDICOM();
        
        /**
         * @brief 创建VTK覆盖层组件
         */
        void createvtkWidgetOverlay();
        
        /**
         * @brief 反转图像颜色
         */
        void invertColors();
        
        /**
         * @brief 适应窗口大小显示图像
         */
        void fitImage() const;
        
        /**
         * @brief 刷新指定角落的覆盖层
         * @param t_corner 角落索引
         */
        void refreshOverlayInCorner(const int& t_corner);
        
        /**
         * @brief 更新覆盖层的鼠标坐标信息
         * @param x 鼠标X坐标
         * @param y 鼠标Y坐标
         */
        void updateOverlayMouseCoordinates(const int& x, const int& y) const;
        
        /**
         * @brief 计算像素的HU值
         * @param t_pixel 像素值
         * @return HU值字符串
         */
        [[nodiscard]] std::string computeHUValueInPixel(const int& t_pixel) const;
        
        /**
         * @brief 计算缩放比例
         * @return 缩放比例
         */
        [[nodiscard]] double computeScale() const;
    };
}

#endif // VTKWIDGET2D_H
