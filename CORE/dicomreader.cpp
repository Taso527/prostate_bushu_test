#include <QDebug>
#include <QString>
#include <dcmtk/dcmdata/dcdeftag.h>
#include <dcmtk/dcmdata/dcxfer.h>   // 用于 DcmXfer 获取 Transfer Syntax UID
#include <dcmtk/dcmimgle/dcmimage.h>
#include "dicomreader.h"

//-----------------------------------------------------------------------------
/**
 * @brief 读取DICOM文件
 * 
 * 打开并加载指定路径的DICOM文件，如果文件无法打开则抛出异常
 * @param t_filePath DICOM文件的路径
 * @throws std::runtime_error 当文件无法打开时抛出异常
 */
void ProstateVision::core::DicomReader::readFile(const std::string& t_filePath)
{
    // 确定reader代码是否被调用
    std::cout << "[DicomReader] readFile called with: " << t_filePath << std::endl;

    // 保存文件路径
    m_filePath = t_filePath;

    // 创建DICOM文件格式对象
    m_file = std::make_unique<DcmFileFormat>();

    // 尝试加载文件
    if (m_file->loadFile(t_filePath.c_str()).bad())
    {
        // 文件加载失败，清理资源并抛出异常
        m_file.release();
        m_dataSet = nullptr;
        throw std::runtime_error("Cannot open file!");
    }

    // 获取数据集指针
    m_dataSet = m_file->getDataset();

 // ======================
 // DICOM 元数据快照（适配你的工程）
 // ======================

 // 1. dataset 指针就是 m_dataSet
    DcmDataset* ds = m_dataSet;
    if (!ds) {
        qDebug() << "[DICOM META] dataset == nullptr!";
        return;
    }

    // 当前文件路径（QString 格式）
    QString fname = QString::fromStdString(m_filePath);

    // 打印一些基本 DICOM 标签
    OFString tmp;

    // ---- 读取基本像素信息 ----
    Sint32 rows = 0, cols = 0;
    Uint16 bitsAllocated = 0, bitsStored = 0, samplesPerPixel = 0;
    Sint32 pixelRepresentation = 0;   // 0 = unsigned, 1 = signed

    ds->findAndGetSint32(DCM_Rows, rows);
    ds->findAndGetSint32(DCM_Columns, cols);
    ds->findAndGetUint16(DCM_BitsAllocated, bitsAllocated);
    ds->findAndGetUint16(DCM_BitsStored, bitsStored);
    ds->findAndGetUint16(DCM_SamplesPerPixel, samplesPerPixel);
    ds->findAndGetSint32(DCM_PixelRepresentation, pixelRepresentation);

    // ---- PhotometricInterpretation ----
    OFString photo;
    ds->findAndGetOFString(DCM_PhotometricInterpretation, photo);

    // ---- RescaleSlope / RescaleIntercept ----
    OFString slopeStr, interceptStr;
    ds->findAndGetOFString(DCM_RescaleSlope, slopeStr);
    ds->findAndGetOFString(DCM_RescaleIntercept, interceptStr);

    // ---- TransferSyntaxUID ----
    // 不用 getOwner()，我们可以直接从 m_file->getMetaInfo() 获取
    // 使用 DcmXfer 从 dataset 获取 transfer syntax 的 UID 字符串，避免依赖 DcmMetaInfo 头
    // 先取 dataset 的原始 transfer syntax（文件中原本的）
    E_TransferSyntax origXfer = ds->getOriginalXfer();
    // 如果 getOriginalXfer 返回 EXS_Unknown，可以改用 getCurrentXfer()，这里优先用 original
    if (origXfer == EXS_Unknown) origXfer = ds->getCurrentXfer();

    DcmXfer xferObj(origXfer);
    const char* xferID_cstr = xferObj.getXferID(); // e.g. "1.2.840.10008.1.2.4.90" or others
    OFString tsUID;
    if (xferID_cstr) tsUID = OFString(xferID_cstr);
    qDebug() << "TransferSyntaxUID (detected via DcmXfer):" << QString::fromUtf8(tsUID.c_str());


    // >>> 打印出来 <<<
    qDebug() << "================ DICOM META ================";
    qDebug() << "File:" << fname;
    qDebug() << "Rows:" << rows << " Cols:" << cols;
    qDebug() << "SamplesPerPixel:" << samplesPerPixel;
    qDebug() << "BitsAllocated:" << bitsAllocated << "BitsStored:" << bitsStored;
    qDebug() << "PixelRepresentation (0=unsigned,1=signed):" << pixelRepresentation;
    qDebug() << "PhotometricInterpretation:" << QString::fromUtf8(photo.c_str());
    qDebug() << "RescaleSlope:" << QString::fromUtf8(slopeStr.c_str());
    qDebug() << "RescaleIntercept:" << QString::fromUtf8(interceptStr.c_str());
    qDebug() << "TransferSyntaxUID:" << QString::fromUtf8(tsUID.c_str());

    // ---- 检查 PixelData 是否存在 ----
    const Uint8* pixelPtr = nullptr;      // 注意：const Uint8*
    unsigned long pixelLength = 0;

    if (ds->findAndGetUint8Array(DCM_PixelData, pixelPtr, &pixelLength).good()) {
        qDebug() << "[DICOM PIXEL] PixelData array found, length(bytes):" << (qint64)pixelLength;
    }
    else {
        qDebug() << "[DICOM PIXEL] Cannot get PixelData array directly.";
    }


    // ======================
    // 元数据快照结束
    // ======================


}



//-----------------------------------------------------------------------------
/**
 * @brief 从DICOM文件中提取患者数据
 * 
 * 创建并返回包含患者相关DICOM标签信息的Patient对象
 * @return 包含患者数据的唯一指针
 */
std::unique_ptr<ProstateVision::core::Patient> ProstateVision::core::DicomReader::getReadPatient() const
{
    // 创建新的患者对象
    auto tempPatient = std::make_unique<Patient>();
    
    // 读取并设置患者年龄（默认为0）
    const auto age = getTagFromDataSet(DCM_PatientAge);
    tempPatient->setAge(age.empty() ? 0 : std::stoi(age));
    
    // 读取并设置患者出生日期、ID和姓名
    tempPatient->setBirthDate(getTagFromDataSet(DCM_PatientBirthDate));
    tempPatient->setID(getTagFromDataSet(DCM_PatientID));
    tempPatient->setName(getTagFromDataSet(DCM_PatientName));
    
    return tempPatient;
}

//-----------------------------------------------------------------------------
/**
 * @brief 从DICOM文件中提取研究数据
 * 
 * 创建并返回包含研究相关DICOM标签信息的Study对象
 * @return 包含研究数据的唯一指针
 */
std::unique_ptr<ProstateVision::core::Study> ProstateVision::core::DicomReader::getReadStudy() const
{
    // 创建新的研究对象
    auto tempStudy = std::make_unique<Study>();
    
    // 读取并设置研究ID、日期、描述和UID
    tempStudy->setID(getTagFromDataSet(DCM_StudyID));
    tempStudy->setDate(getTagFromDataSet(DCM_StudyDate));
    tempStudy->setDescription(getTagFromDataSet(DCM_StudyDescription));
    tempStudy->setUID(getTagFromDataSet(DCM_StudyInstanceUID));
    
    return tempStudy;
}

//-----------------------------------------------------------------------------
/**
 * @brief 从DICOM文件中提取序列数据
 * 
 * 检查序列的模态是否受支持，如果受支持则创建并返回包含序列相关信息的Series对象
 * @return 包含序列数据的唯一指针，如果模态不受支持则返回nullptr
 */
std::unique_ptr<ProstateVision::core::Series> ProstateVision::core::DicomReader::getReadSeries() const
{
    // 获取序列模态
    const auto modality = getTagFromDataSet(DCM_Modality);
    
    // 检查模态是否受支持
    if (!isModalitySupported(modality))
    {
        return nullptr;
    }
    
    // 创建新的序列对象
    auto tempSeries = std::make_unique<Series>();
    
    // 读取并设置序列UID、日期、描述和序列号
    tempSeries->setUID(getTagFromDataSet(DCM_SeriesInstanceUID));
    tempSeries->setDate(getTagFromDataSet(DCM_SeriesDate));
    tempSeries->setDescription(getTagFromDataSet(DCM_SeriesDescription));
    const auto seriesNumber = getTagFromDataSet(DCM_SeriesNumber);
    tempSeries->setNumber(seriesNumber.empty() ? "0" : seriesNumber);
    
    return tempSeries;
}

//-----------------------------------------------------------------------------
/**
 * @brief 从DICOM文件中提取图像数据
 * 
 * 创建并返回包含图像相关DICOM标签信息的Image对象，包括图像尺寸、窗口水平、像素间距等
 * @return 包含图像数据的唯一指针
 */
std::unique_ptr<ProstateVision::core::Image> ProstateVision::core::DicomReader::getReadImage() const
{
    // 获取图像模态
    const auto modality = getTagFromDataSet(DCM_Modality);
    
    // 创建新的图像对象
    auto tempImage = std::make_unique<Image>();
    
    // 设置基本信息
    tempImage->setModality(modality);
    tempImage->setImagePath(m_filePath);
    tempImage->setSOPInstanceUID(getTagFromDataSet(DCM_SOPInstanceUID));
    tempImage->setClassUID(getTagFromDataSet(DCM_SOPClassUID));
    
    // 获取并设置窗口中心和宽度
    const auto [winndow, level] = getWindowLevel();
    tempImage->setWindowCenter(winndow);
    tempImage->setWindowWidth(level);
    
    // 设置图像尺寸
    const auto rows = getTagFromDataSet(DCM_Rows);
    tempImage->setRows(rows.empty() ? 0 : std::stoi(rows));
    const auto columns = getTagFromDataSet(DCM_Columns);
    tempImage->setColumns(columns.empty() ? 0 : std::stoi(columns));
    
    // 设置图像位置信息
    const auto sliceLocation = getTagFromDataSet(DCM_SliceLocation);
    tempImage->setSliceLocation(sliceLocation.empty() ? 0 : std::stod(sliceLocation));
    
    // 设置采集编号
    const auto acquisitionNumber = getTagFromDataSet(DCM_AcquisitionNumber);
    tempImage->setAcquisitionNumber(acquisitionNumber.empty() ? 0 : std::stoi(acquisitionNumber));
    
    // 设置帧数信息并判断是否为多帧图像
    const auto numberFrames = getTagFromDataSet(DCM_NumberOfFrames);
    tempImage->setNumberOfFrames(numberFrames.empty() ? 0 : std::stoi(numberFrames));
    tempImage->setIsMultiFrame(tempImage->getNumberOfFrames() > 0);
    
    // 非多帧图像设置参考帧ID
    if (!tempImage->getIsMultiFrame())
    {
        tempImage->setFrameOfRefernceID(getTagFromDataSet(DCM_FrameOfReferenceUID));
    }
    
    // 获取并设置像素间距
    const auto [x, y] = getPixelSpacing();
    tempImage->setPixelSpacingX(x);
    tempImage->setPixelSpacingY(y);
    
    // 设置实例编号
    const auto instanceNumber = getTagFromDataSet(DCM_InstanceNumber);
    tempImage->setInstanceNumber(instanceNumber.empty() ? 0 : std::stoi(instanceNumber));
    
    return tempImage;
}

//-----------------------------------------------------------------------------
/**
 * @brief 从数据集中获取指定标签的值
 * 
 * 尝试从DICOM数据集中读取指定标签的字符串值，发生异常时返回空字符串
 * @param tagKey DICOM标签键
 * @return 标签的字符串值，如果读取失败则返回空字符串
 */
std::string ProstateVision::core::DicomReader::getTagFromDataSet(const DcmTagKey& tagKey) const
{
    try
    {
        // 从数据集中查找并获取标签值
        OFString result;
        m_dataSet->findAndGetOFStringArray(tagKey, result);
        return result.c_str();
    }
    catch (std::exception& ex)
    {
        //todo log exception
        [[maybe_unused]] const auto* const what = ex.what();
        return {};
    }
}

//-----------------------------------------------------------------------------
/**
 * @brief 检查模态是否受支持
 * 
 * 确定特定的DICOM模态是否被应用程序支持
 * @param t_modality 要检查的模态字符串
 * @return 如果模态受支持则返回true，否则返回false
 */
bool ProstateVision::core::DicomReader::isModalitySupported(const std::string& t_modality)
{
    // 排除不支持的模态：PR(打印)、KO(键对象)、SR(结构化报告)
    return t_modality != "PR" && t_modality != "KO" && t_modality != "SR";
}

//-----------------------------------------------------------------------------
/**
 * @brief 获取窗口中心和宽度值
 * 
 * 尝试从DICOM标签中获取窗口中心和宽度，如果不存在则计算默认值
 * @return 包含窗口中心和宽度的元组
 */
std::tuple<int, int> ProstateVision::core::DicomReader::getWindowLevel() const
{
    // 尝试从DICOM标签中获取窗口中心和宽度
    const auto windowStr = getTagFromDataSet(DCM_WindowCenter);
    const auto levelStr = getTagFromDataSet(DCM_WindowWidth);
    auto window = windowStr.empty() ? 0 : std::stod(windowStr);
    auto level = levelStr.empty() ? 0 : std::stod(levelStr);
    
    // 如果窗口值为0，则基于图像的最小/最大值计算默认值
    if (window == 0.00 && level == 0.00)
    {
        // 创建DICOM图像对象
        auto const dicomImage = 
            std::make_unique<DicomImage>
            (m_dataSet, m_dataSet->getCurrentXfer());
            
        // 获取图像的最小和最大值
        double minValue = 0;
        double maxValue = 0;
        dicomImage->setWindow(0, 0);
        dicomImage->getMinMaxValues(minValue, maxValue);
        
        // 计算默认窗口宽度和中心
        level = maxValue - minValue;
        window = minValue + level / 2;
    }
    
    // 返回窗口中心和宽度
    return std::make_tuple(static_cast<int>(window), 
                           static_cast<int>(level));
}

//-----------------------------------------------------------------------------
/**
 * @brief 获取像素间距
 * 
 * 尝试从DICOM标签中获取像素间距，如果不存在则使用默认值(1,1)
 * @return 包含X和Y方向像素间距的元组
 */
std::tuple<double, double> ProstateVision::core::DicomReader::getPixelSpacing() const
{
    // 尝试获取像素间距
    auto pixelSpacing = getTagFromDataSet(DCM_PixelSpacing);
    
    // 如果PixelSpacing不存在，尝试获取ImagerPixelSpacing
    if (pixelSpacing.empty())
    {
        pixelSpacing = getTagFromDataSet(DCM_ImagerPixelSpacing);
    }
    
    // 如果找到像素间距信息
    if (!pixelSpacing.empty())
    {
        // 查找分隔符位置
        const auto separatorPosition = pixelSpacing.find('\\');
        // 提取X方向间距
        const auto x = 
            pixelSpacing.substr(0, pixelSpacing.find('\\'));
            
        try
        {
            // 确保有分隔符且不是字符串的最后一个字符
            if (separatorPosition != pixelSpacing.length())
            {
                // 提取Y方向间距
                const auto y = 
                    pixelSpacing.substr(separatorPosition + 1, pixelSpacing.length());
                return std::make_tuple(std::stod(x), std::stod(y));
            }
        }
        catch (std::exception& ex)
        {
            //todo log exception
        }
    }
    
    // 默认返回(1,1)
    return std::make_tuple(1.0, 1.0);
}
