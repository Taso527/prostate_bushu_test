#include <algorithm>
#include "corerepository.h"

//-----------------------------------------------------------------------------
/**
 * @brief 添加患者数据到仓库
 * 
 * 检查患者是否已存在，如果不存在则添加到患者集合中，并更新最后患者指针
 * @param t_patient 患者数据的唯一指针
 */
void ProstateVision::core::CoreRepository::addPatient(std::unique_ptr<Patient> t_patient)
{
    // 查找患者在仓库中的索引
    auto index = findPatient(t_patient.get());
    
    // 如果患者不存在，则添加到集合中
    if (index == m_patients.size())
    {
        m_patients.emplace_back(std::move(t_patient));
        index = m_patients.size() - 1;
    }
    
    // 更新最后患者指针和索引
    m_lastPatient = m_patients.at(index).get();
    m_lastPatient->setIndex(index);
}

//-----------------------------------------------------------------------------
/**
 * @brief 添加研究数据到仓库
 * 
 * 设置研究的父对象为当前最后一个患者，并添加到患者的研究集合中
 * @param t_study 研究数据的唯一指针
 */
void ProstateVision::core::CoreRepository::addStudy(std::unique_ptr<Study> t_study)
{
    // 设置研究的父对象为当前最后一个患者
    t_study->setParentObject(m_lastPatient);
    
    // 添加研究到患者并更新最后研究指针
    m_lastStudy = m_lastPatient->addStudy(std::move(t_study));
}

//-----------------------------------------------------------------------------
/**
 * @brief 添加序列数据到仓库
 * 
 * 如果序列有效，则设置其父对象为当前最后一个研究，并添加到研究的序列集合中
 * @param t_series 序列数据的唯一指针
 */
void ProstateVision::core::CoreRepository::addSeries(std::unique_ptr<Series> t_series)
{
    // 检查序列是否有效
    if (!t_series)
    {
        // 重置相关指针和标志
        m_lastSeries = nullptr;
        m_lastImage = nullptr;
        m_newSeries = false;
        m_newImage = false;
        return;
    }
    
    // 设置序列的父对象为当前最后一个研究
    t_series->setParentObject(m_lastStudy);
    
    // 添加序列到研究并更新最后序列指针
    m_lastSeries = m_lastStudy->addSeries(std::move(t_series), m_newSeries);
}

//-----------------------------------------------------------------------------
/**
 * @brief 添加图像数据到仓库
 * 
 * 如果图像有效，则设置其父对象为当前最后一个序列，并根据图像类型添加到相应的集合中
 * @param t_image 图像数据的唯一指针
 */
void ProstateVision::core::CoreRepository::addImage(std::unique_ptr<Image> t_image)
{
    // 检查图像是否有效
    if (!t_image)
    {
        // 重置相关指针和标志
        m_lastImage = nullptr;
        m_newImage = false;
        return;
    }
    
    // 设置图像的父对象为当前最后一个序列
    t_image->setParentObject(m_lastSeries);
    
    // 根据图像是否为多帧图像，添加到相应的集合中
    m_lastImage = t_image->getIsMultiFrame()
                      ? m_lastSeries->addMultiFrameImage(std::move(t_image), m_newImage)
                      : m_lastSeries->addSingleFrameImage(std::move(t_image), m_newImage);
}

//-----------------------------------------------------------------------------
/**
 * @brief 从仓库中删除特定患者
 * 
 * 查找并删除指定的患者数据
 * @param t_patient 要删除的患者对象指针
 */
void ProstateVision::core::CoreRepository::deletePatient(Patient* t_patient)
{
    // 查找患者在仓库中的索引
    const auto index = findPatient(t_patient);
    
    // 如果找到患者，则从集合中删除
    if (index != m_patients.size())
    {
        m_patients.erase(m_patients.begin() + index);
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 重置最后患者相关的数据
 * 
 * 清空所有最后添加的数据指针和状态标志
 */
void ProstateVision::core::CoreRepository::resetLastPatientData()
{
    m_lastPatient = nullptr;
    m_lastStudy = nullptr;
    m_lastSeries = nullptr;
    m_lastImage = nullptr;
    m_newSeries = false;
    m_newImage = false;
}

//-----------------------------------------------------------------------------
/**
 * @brief 查找患者在仓库中的索引
 * 
 * 使用std::find_if算法通过患者ID查找患者在集合中的索引位置
 * @param t_patient 要查找的患者对象指针
 * @return 患者在集合中的索引，如果不存在则返回集合大小
 */
std::size_t ProstateVision::core::CoreRepository::findPatient(Patient* t_patient)
{
    // 使用std::find_if算法查找患者
    const auto it = std::find_if(m_patients.begin(),
                                 m_patients.end(), [&t_patient](const std::unique_ptr<Patient>& patient)
                                 {
                                     return t_patient->getID() == patient->getID();
                                 });
    
    // 计算并返回患者索引
    return std::distance(m_patients.begin(), it);
}

