#include "corecontroller.h"

/**
 * @brief CoreController构造函数
 * 
 * 在构造函数中调用initData()初始化数据结构和组件
 */
ProstateVision::core::CoreController::CoreController()
{
    initData();
}

//-----------------------------------------------------------------------------
/**
 * @brief 读取DICOM数据文件
 * 
 * 尝试读取指定路径的DICOM文件，并将读取的数据插入到数据仓库中
 * @param t_filepath DICOM文件路径
 */
void ProstateVision::core::CoreController::readData(const std::string& t_filepath) const
{
    try
    {
        // 调用DICOM读取器读取文件
        m_dicomReader->readFile(t_filepath);
        
        // 检查数据集是否存在，存在则插入到仓库，否则抛出异常
        m_dicomReader->dataSetExists()
            ? insertDataInRepo()
            : throw std::exception("File not supported");
    }
    catch (std::exception& ex)
    {
        //todo log exception
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 获取最后一个序列的大小
 * 
 * 根据图像是多帧还是单帧图像集返回不同的大小计算方式
 * @return 序列大小
 */
int ProstateVision::core::CoreController::getLastSeriesSize() const
{
    auto* const image = m_coreRepository->getLastImage();
    
    // 如果是多帧图像则返回帧数，否则返回单帧图像集的大小
    return image->getIsMultiFrame()
               ? image->getNumberOfFrames()
               : static_cast<int>(m_coreRepository->
                                  getLastSeries()->getSinlgeFrameImages().size());
}

//-----------------------------------------------------------------------------
/**
 * @brief 重置所有数据
 * 
 * 销毁并重新创建核心仓库，清空所有已加载的数据
 */
void ProstateVision::core::CoreController::resetData()
{
    m_coreRepository.reset();
    m_coreRepository = nullptr;
    m_coreRepository = std::make_unique<CoreRepository>();
}

//-----------------------------------------------------------------------------
/**
 * @brief 初始化数据结构和组件
 * 
 * 创建核心仓库和DICOM读取器对象
 */
void ProstateVision::core::CoreController::initData()
{
    m_coreRepository = std::make_unique<CoreRepository>();
    m_dicomReader = std::make_unique<DicomReader>();
}

//-----------------------------------------------------------------------------
/**
 * @brief 将读取的数据插入到仓库中
 * 
 * 重置上一个患者数据，并按照患者-研究-序列-图像的层次结构添加到仓库
 */
void ProstateVision::core::CoreController::insertDataInRepo() const
{
    // 重置最后一个患者的数据
    m_coreRepository->resetLastPatientData();
    
    // 添加患者、研究、序列和图像数据
    m_coreRepository->addPatient(m_dicomReader->getReadPatient());
    m_coreRepository->addStudy(m_dicomReader->getReadStudy());
    m_coreRepository->addSeries(m_dicomReader->getReadSeries());
    
    // 确保序列存在时才添加图像
    if(m_coreRepository->getLastSeries())
    {
        m_coreRepository->addImage(m_dicomReader->getReadImage());
    }
}
