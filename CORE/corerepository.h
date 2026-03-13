#ifndef COREREPOSITORY_H
#define COREREPOSITORY_H

#include <memory>
#include <vector>
#include "patient.h"

namespace ProstateVision::core
{
    /**
     * @brief 核心数据仓库类
     * 
     * 负责存储和管理应用程序中的所有患者、研究、序列和图像数据
     */
    class CoreRepository
    {
    public:
        /**
         * @brief 默认构造函数
         */
        CoreRepository() = default;
        
        /**
         * @brief 默认析构函数
         */
        ~CoreRepository() = default;

        //getters
        /**
         * @brief 获取所有患者数据
         * @return 患者数据指针向量的引用
         */
        [[nodiscard]] std::vector<std::unique_ptr<Patient>>& getPatients() { return m_patients; }
        
        /**
         * @brief 获取最后一位患者
         * @return 患者对象指针
         */
        [[nodiscard]] Patient* getLastPatient() const { return m_lastPatient; }
        
        /**
         * @brief 获取最后一个研究
         * @return 研究对象指针
         */
        [[nodiscard]] Study* getLastStudy() const { return m_lastStudy; }
        
        /**
         * @brief 获取最后一个序列
         * @return 序列对象指针
         */
        [[nodiscard]] Series* getLastSeries() const { return m_lastSeries; }
        
        /**
         * @brief 获取最后一个图像
         * @return 图像对象指针
         */
        [[nodiscard]] Image* getLastImage()  const { return m_lastImage; }
        
        /**
         * @brief 检查是否有新序列添加
         * @return 是否有新序列添加
         */
        [[nodiscard]] bool newSeriesAdded() const { return m_newSeries; }
        
        /**
         * @brief 检查是否有新图像添加
         * @return 是否有新图像添加
         */
        [[nodiscard]] bool newImageAdded() const { return m_newImage; }

        //add
        /**
         * @brief 添加患者数据
         * @param t_patient 患者数据的唯一指针
         */
        void addPatient(std::unique_ptr<Patient> t_patient);
        
        /**
         * @brief 添加研究数据
         * @param t_study 研究数据的唯一指针
         */
        void addStudy(std::unique_ptr<Study> t_study);
        
        /**
         * @brief 添加序列数据
         * @param t_series 序列数据的唯一指针
         */
        void addSeries(std::unique_ptr<Series> t_series);
        
        /**
         * @brief 添加图像数据
         * @param t_image 图像数据的唯一指针
         */
        void addImage(std::unique_ptr<Image> t_image);

        //delete
        /**
         * @brief 删除特定患者
         * @param t_patient 患者对象指针
         */
        void deletePatient(Patient* t_patient);
        
        /**
         * @brief 删除所有患者数据
         */
        void deleteAllPatients() { m_patients.clear(); }
        
        /**
         * @brief 重置最后一个患者相关数据
         */
        void resetLastPatientData();

        //find
        /**
         * @brief 查找患者在仓库中的索引
         * @param t_patient 患者对象指针
         * @return 患者索引
         */
        [[nodiscard]] std::size_t findPatient(Patient* t_patient);

    private:
        // 数据存储
        std::vector<std::unique_ptr<Patient>> m_patients = {};  ///< 患者数据集合
        
        // 最后添加的数据指针，用于快速访问
        Patient* m_lastPatient = {};  ///< 最后一位患者指针
        Study* m_lastStudy = {};  ///< 最后一个研究指针
        Series* m_lastSeries = {};  ///< 最后一个序列指针
        Image* m_lastImage = {};  ///< 最后一个图像指针
        
        // 状态标志
        bool m_newSeries = false;  ///< 新序列添加标志
        bool m_newImage = false;  ///< 新图像添加标志
    };
}


#endif // COREREPOSITORY_H
