#ifndef WINDOWLEVELFILTER_H
#define WINDOWLEVELFILTER_H

#include <vtkImageViewer2.h>

namespace ProstateVision::vtk
{
    /**
     * @brief 窗口级滤波器类
     * 
     * 用于控制DICOM图像的窗口宽度、窗口中心以及颜色反转等显示参数
     */
    class WindowLevelFilter
    {
    public:
        /**
         * @brief 默认构造函数
         */
        WindowLevelFilter() = default;
        
        /**
         * @brief 默认析构函数
         */
        ~WindowLevelFilter() = default;

        /**
         * @brief 获取DICOM显示组件
         * @return vtkImageViewer2组件指针
         */
        [[nodiscard]] vtkImageViewer2* getDICOMWidget() const { return m_dicomWidget; }
        
        /**
         * @brief 获取颜色是否反转
         * @return 颜色反转标志
         */
        [[nodiscard]] bool getAreColorosInverted() const { return m_invert; }

        /**
         * @brief 设置DICOM显示组件
         * @param t_widget vtkImageViewer2组件指针
         */
        void setDICOMWidget(vtkImageViewer2* t_widget) { m_dicomWidget = t_widget; }
        
        /**
         * @brief 设置颜色反转标志
         * @param t_flag 颜色反转标志
         */
        void setAreColorsInverted(const bool& t_flag) { m_invert = t_flag; }
        
        /**
         * @brief 设置窗口宽度和中心值
         * @param t_width 窗口宽度
         * @param t_center 窗口中心
         */
        void setWindowWidthCenter(const int& t_width, const int& t_center) const;

    private:
        vtkImageViewer2* m_dicomWidget = {};  ///< DICOM图像显示组件指针
        bool m_invert = false;                ///< 颜色反转标志
    };
}

#endif // WINDOWLEVELFILTER_H
