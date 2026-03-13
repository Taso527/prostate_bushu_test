#ifndef PROSTATE_H
#define PROSTATE_H

#include <itkImage.h>
#include <itkImageFileReader.h>
#include <itkImageFileWriter.h>
#include <itkResampleImageFilter.h>
#include <itkIdentityTransform.h>
#include <itkLinearInterpolateImageFunction.h>
#include <itkConnectedComponentImageFilter.h>
#include <itkLabelShapeKeepNObjectsImageFilter.h>
#include <itkBinaryThresholdImageFilter.h>
#include <itkImageRegionIterator.h>
#undef slots
#include <torch/torch.h>
#include <torch/script.h>
#define slots Q_SLOTS
#include <QString>

typedef unsigned char PixelType;
typedef itk::Image<float, 3> ImageType;
typedef itk::ResampleImageFilter<ImageType, ImageType> ResampleFilterType;
typedef itk::Image<float, 3> InputImageType;
typedef itk::Image<float, 3> OutputImageType;
typedef itk::Image<PixelType, 3> ImageArgType;
const unsigned int Dimension = 3; // 三维图像
typedef itk::Image<PixelType, Dimension> ImageType_;

namespace ProstateVision::algorithm
{
    class ProstateSeg
    {
    public:
        ProstateSeg(const QString& t2wPath, const QString& adcPath, const QString& dwiPath);

        ~ProstateSeg() = default;

        void infer();

        private:

        QString t2wFilePath;
        QString adcFilePath;
        QString dwiFilePath;
        QString modelPath = QString("C:/Users/86130/Desktop/ProstateVision_cmake/algorithm/model/mtl#20230927.pt");
        QString outputFilePath = QString("C:/Users/86130/Desktop/ProstateVision_cmake/result/pz_tz.nii.gz");

        std::vector<OutputImageType::Pointer> resampledImages;
        torch::Tensor predictions;

        ImageType_::Pointer GetLargestConnectedComponent(ImageType_::Pointer image, PixelType label);

        ImageType_::Pointer MergeImages(ImageType_::Pointer image1, ImageType_::Pointer image2);

        void WriteImage(ImageType_::Pointer image, const QString& fileName);

        std::vector<OutputImageType::Pointer> ResampleNiiFiles(const QString& t2wFilePath, const QString& adcFilePath, const QString& dwiFilePath);

        ImageType_::Pointer reset_shape(ImageType_::Pointer inputImage);

        void slidingWindowInference(torch::jit::script::Module model, ImageType::Pointer image0, ImageType::Pointer image1, ImageType::Pointer image2, int window_size, int stride);
    };
}

#endif // PROSTATE_H