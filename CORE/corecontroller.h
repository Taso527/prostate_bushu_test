#ifndef CORECONTROLLER_H
#define CORECONTROLLER_H

#include <memory>
#include "corerepository.h"
#include "utils.h"
#include "dicomreader.h"

namespace ProstateVision::core
{
    /**
     * @brief 核心控制器类
     * 
     * 管理应用程序的核心数据处理流程，协调数据读取、存储和访问
     */
    class export CoreController
    {
    public:
        /**
         * @brief 构造函数
         */
        CoreController();
        
        /**
         * @brief 析构函数
         */
        ~CoreController() = default;

        /**
         * @brief 读取数据
         * @param t_filepath 文件路径
         */
        void readData(const std::string& t_filepath) const;
        
        /**
         * @brief 获取所有患者数据
         * @return 患者数据指针向量的引用
         */
        [[nodiscard]] std::vector<std::unique_ptr<Patient>>& getPatients() const { return m_coreRepository->getPatients(); }
        
        /**
         * @brief 获取最后一位患者
         * @return 患者对象指针
         */
        [[nodiscard]] Patient* getLastPatient() const { return m_coreRepository->getLastPatient(); }
        
        /**
         * @brief 获取最后一位患者的索引
         * @return 患者索引
         */
        [[nodiscard]] int getLastPatientIndex() const { return m_coreRepository->getLastPatient()->getIndex(); }
        
        /**
         * @brief 获取最后一个研究
         * @return 研究对象指针
         */
        [[nodiscard]] Study* getLastStudy() const { return m_coreRepository->getLastStudy(); }
        
        /**
         * @brief 获取最后一个研究的索引
         * @return 研究索引
         */
        [[nodiscard]] int getLastStudyIndex() const { return m_coreRepository->getLastStudy()->getIndex(); }
        
        /**
         * @brief 获取最后一个序列
         * @return 序列对象指针
         */
        [[nodiscard]] Series* getLastSeries() const { return m_coreRepository->getLastSeries(); }
        
        /**
         * @brief 获取最后一个序列的大小
         * @return 序列大小
         */
        [[nodiscard]] int getLastSeriesSize() const;
        
        /**
         * @brief 获取最后一个序列的索引
         * @return 序列索引
         */
        [[nodiscard]] int getLastSeriesIndex() const { return m_coreRepository->getLastSeries()->getIndex(); }
        
        /**
         * @brief 获取最后一个图像
         * @return 图像对象指针
         */
        [[nodiscard]] Image* getLastImage()  const { return m_coreRepository->getLastImage(); }
        
        /**
         * @brief 获取最后一个图像的索引
         * @return 图像索引
         */
        [[nodiscard]] int getLastImageIndex() const { return m_coreRepository->getLastImage()->getIndex(); }
        
        /**
         * @brief 检查是否有新序列添加
         * @return 是否有新序列添加
         */
        [[nodiscard]] bool newSeriesAdded() const { return m_coreRepository->newSeriesAdded(); }
        
        /**
         * @brief 检查是否有新图像添加
         * @return 是否有新图像添加
         */
        [[nodiscard]] bool newImageAdded() const { return m_coreRepository->newImageAdded(); }

        /**
         * @brief 重置所有数据
         */
        void resetData();

    private:
        std::unique_ptr<CoreRepository> m_coreRepository = {};  ///< 核心数据仓库，存储患者、研究、序列和图像数据
        std::unique_ptr<DicomReader> m_dicomReader = {};  ///< DICOM文件读取器，负责解析DICOM文件

        /**
         * @brief 初始化数据结构
         */
        void initData();
        
        /**
         * @brief 将读取的数据插入到仓库中
         */
        void insertDataInRepo() const;
    };
}

#endif // CORECONTROLLER_H
