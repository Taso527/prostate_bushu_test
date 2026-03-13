///////////////////////////////////////////////////////////////////////////////
// ProstateAI - 前列腺图像分析系统
// StudyList类实现文件
// 负责在GUI界面中显示和管理DICOM研究列表，支持项目拖放、缩略图生成等功能
///////////////////////////////////////////////////////////////////////////////

#include <QDrag>             // Qt拖放功能支持
#include <QFileDialog>       // 文件对话框支持
#include <QMetaMethod>       // Qt元对象系统方法访问
#include <QMimeData>         // 拖放操作中的数据传输
#include <dcmtk/dcmimgle/dcmimage.h> // DCMTK库中的DicomImage类
#include <QtConcurrent/qtconcurrentrun.h> // Qt并发执行支持
#include <QJsonDocument>     // JSON文档处理
#include <QJsonObject>       // JSON对象处理
#include "studylist.h"       // 对应头文件
#include "smartdjdecoderregistration.h" // 解码器注册相关

///////////////////////////////////////////////////////////////////////////////
// StudyList构造函数
// 参数：parent - 父窗口组件指针
// 功能：初始化StudyList对象，设置父窗口并调用initView初始化视图
///////////////////////////////////////////////////////////////////////////////
ProstateVision::gui::StudyList::StudyList(QWidget* parent)
    : QListWidget(parent)
{
    initView(); // 初始化视图设置
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 插入新的系列到研究列表
// 参数：
//   t_series - 要插入的Series对象指针
//   t_image - 对应的Image对象指针，用于生成缩略图
// 功能：创建新的SeriesItem并通过并发线程生成缩略图
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::gui::StudyList::insertNewSeries(core::Series* t_series, core::Image* t_image)
{
    // 创建新的SeriesItem并设置其属性
    auto* newSeriesItem = new SeriesItem(this);
    newSeriesItem->setSizeHint(QSize(155, 200)); // 设置项目显示大小
    newSeriesItem->setText(getDescription(m_study, t_series)); // 设置显示文本
    newSeriesItem->setData(Qt::UserRole, createMimeData(t_series, t_image)); // 存储MIME数据用于拖放
    
    // 注册元类型用于信号槽传递
    qRegisterMetaType<QVector<int>> ("QVector<int>");
    
    // 并发执行缩略图生成操作
    m_futures.push_back(QtConcurrent::run(createImageForItem, this, t_image, newSeriesItem));
    
    // 连接清理信号，如果尚未连接
    if (!isSignalConnected(QMetaMethod::fromSignal(&StudyList::finishConcurrent)))
    {
        Q_UNUSED(connect(this, &StudyList::finishConcurrent, this, &StudyList::cleanUp))
    }
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 开始拖放操作
// 参数：supportedActions - 支持的拖放操作类型
// 功能：创建并启动拖放操作，设置拖放数据和图标
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::gui::StudyList::startDrag(Qt::DropActions supportedActions)
{
    // 打印日志，确认 drag 事件是否触发
    qDebug() << "[StudyList] startDrag";  // 确认是否进入该函数

    auto* const drag = new QDrag(this);
    
    // 设置拖放过程中显示的图标
    const auto icon = selectedItems().at(0)->icon();
    drag->setPixmap(icon.pixmap(100, 100)); // 设置图标大小
    
    // 创建MIME数据并设置文本内容
    auto* const mimeData = new QMimeData();
    QString json = selectedItems().at(0)->data(Qt::UserRole).toString();
    qDebug() << "[StudyList] MIME data:" << json;  // <-- 这里确认 mime 数据的内容
    mimeData->setText(json);  // 设置 JSON 格式的 MIME 数据

    drag->setMimeData(mimeData);

    drag->exec(); // 执行拖放操作
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 清理资源
// 功能：释放解码器资源，避免内存泄漏
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::gui::StudyList::cleanUp()
{
    core::SmartDJDecoderRegistration::cleanup(); // 清理已注册的解码器
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 初始化视图设置
// 功能：配置StudyList的UI属性和显示模式
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::gui::StudyList::initView()
{
    m_ui.setupUi(this); // 设置UI组件
    
    // 配置列表属性
    setAcceptDrops(true);   // 启用拖放功能
    setFlow(LeftToRight);   // 设置排列方向为从左到右
    setResizeMode(Adjust);  // 设置自动调整模式
    setViewMode(IconMode);  // 设置为图标显示模式
    setSpacing(4);          // 设置项目间距为4像素
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 获取研究和系列的描述文本
// 参数：
//   t_study - 研究对象指针
//   t_series - 系列对象指针
// 返回值：格式化的描述文本
// 功能：组合研究描述和系列描述作为显示文本
///////////////////////////////////////////////////////////////////////////////
QString ProstateVision::gui::StudyList::getDescription(core::Study* t_study,
                                                  core::Series* t_series) const
{
    QString description;
    
    // 组合研究和系列的描述信息，使用换行符分隔
    description.append(QString::fromLatin1(t_study->getDescription().c_str()))
        .append('\n').append(QString::fromLatin1(t_series->getDescription().c_str()));
    
    return description;
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 创建MIME数据
// 参数：
//   t_series - 系列对象指针
//   t_image - 图像对象指针
// 返回值：JSON格式的MIME数据字符串
// 功能：将Series和Image对象指针转换为JSON格式的字符串，用于拖放操作
///////////////////////////////////////////////////////////////////////////////
QString ProstateVision::gui::StudyList::createMimeData(core::Series* t_series, core::Image* t_image)
{
    QString series;
    QString image;
    
    // 将指针转换为16进制字符串格式
    series.sprintf("%16p", t_series);
    image.sprintf("%16p", t_image);
    
    // 创建JSON对象并插入数据
    QJsonDocument data;
    QJsonObject obj;
    obj.insert("Series", series);
    obj.insert("Image", image);
    data.setObject(obj);
    
    return data.toJson(); // 转换为JSON字符串
}

//-----------------------------------------------------------------------------
///////////////////////////////////////////////////////////////////////////////
// 创建项目缩略图
// 参数：
//   t_self - StudyList对象指针
//   t_image - 图像对象指针
//   t_item - 要显示缩略图的SeriesItem对象指针
// 功能：加载DICOM图像，生成缩略图并设置到SeriesItem
///////////////////////////////////////////////////////////////////////////////
void ProstateVision::gui::StudyList::createImageForItem(StudyList* t_self, core::Image* t_image, SeriesItem* t_item)
{
    try
    {
        // 设置项目尺寸信息
        t_item->setWidth(t_image->getColumns());
        t_item->setHeight(t_image->getRows());
        
        // 注册解码器以支持各种DICOM图像格式
        core::SmartDJDecoderRegistration::registerCodecs();
        
        // 创建DicomImage对象，设置部分访问PixelData和AcrNema兼容性
        // 第三个参数(0)为帧索引，第四个参数(1)为帧数
        const auto dcmImage = std::make_unique<DicomImage>(t_image->getImagePath().c_str(),
                                                           CIF_UsePartialAccessToPixelData | CIF_AcrNemaCompatibility,
                                                           0, 1);
        
        // 设置窗宽窗位参数
        dcmImage->setWindow(t_image->getWindowCenter(), t_image->getWindowWidth());
        
        // 创建缩放图像，宽度为300像素
        auto* scaledImage = dcmImage->createScaledImage(300ul);
        
        // 生成临时BMP文件路径
        const auto thpath = t_image->getImagePath() + ".bmp";
        
        if (scaledImage)
        {
            // 保存为24位BMP文件
            scaledImage->writeBMP(thpath.c_str(), 24);
            
            // 加载BMP文件到QPixmap并设置为项目图标
            t_item->setSeriesPhoto(QPixmap(thpath.c_str()));
            
            // 删除临时BMP文件
            QFile::remove(QString(thpath.c_str()));
        }
        
        // 清理资源
        delete scaledImage;
        
        // 添加项目到列表
        t_self->addItem(t_item);
        
        // 发送完成信号
        emit t_self->finishConcurrent();
    }
    catch (const std::exception& ex)
    {
        // 发生异常时仍发送完成信号，以确保流程继续
        emit t_self->finishConcurrent();
        //todo log - 待实现异常日志记录
    }
}
