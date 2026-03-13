#include "prostate.h"

ProstateVision::algorithm::ProstateSeg::ProstateSeg(const QString& t2wPath, const QString& adcPath, const QString& dwiPath)
{
    t2wFilePath = t2wPath;
    adcFilePath = adcPath;
    dwiFilePath = dwiPath;
}

//-----------------------------------------------------------------------------
void ProstateVision::algorithm::ProstateSeg::infer()
{
    // Resample input images
    resampledImages = ResampleNiiFiles(t2wFilePath, adcFilePath, dwiFilePath);

    // Load the model
    torch::jit::script::Module model;
    // model = torch::jit::load("C:/Users/86130/Desktop/ProstateVision_cmake/algorithm/model/mtl#20230927.pt");
    model = torch::jit::load(modelPath.toStdString().c_str());

    // Perform sliding window inference
    slidingWindowInference(model, resampledImages[0], resampledImages[1], resampledImages[2], 96, 96);
}

//-----------------------------------------------------------------------------
ImageType_::Pointer ProstateVision::algorithm::ProstateSeg::GetLargestConnectedComponent(ImageType_::Pointer image, PixelType label)
{
    // 使用itkBinaryThresholdImageFilter来提取指定的label
    typedef itk::BinaryThresholdImageFilter<ImageType_, ImageType_> BinaryThresholdFilterType;
    BinaryThresholdFilterType::Pointer binary = BinaryThresholdFilterType::New();
    binary->SetInput(image);
    binary->SetLowerThreshold(label); // 下限为label值
    binary->SetUpperThreshold(label); // 上限为label值
    binary->SetInsideValue(label); // 内部值为label值
    binary->SetOutsideValue(0); // 外部值为0

    // 使用itkConnectedComponentImageFilter来标记连通区域
    typedef itk::ConnectedComponentImageFilter<ImageType_, ImageType_> ConnectedComponentFilterType;
    ConnectedComponentFilterType::Pointer connected = ConnectedComponentFilterType::New();
    connected->SetInput(binary->GetOutput());
    connected->Update();

    // 使用itkLabelShapeKeepNObjectsImageFilter来保留最大的连通区域
    typedef itk::LabelShapeKeepNObjectsImageFilter<ImageType_> LabelShapeKeepNObjectsImageFilterType;
    LabelShapeKeepNObjectsImageFilterType::Pointer labelShapeKeepNObjectsImageFilter = LabelShapeKeepNObjectsImageFilterType::New();
    labelShapeKeepNObjectsImageFilter->SetInput(connected->GetOutput());
    labelShapeKeepNObjectsImageFilter->SetBackgroundValue(0); // 背景值为0
    labelShapeKeepNObjectsImageFilter->SetNumberOfObjects(1); // 保留一个对象
    labelShapeKeepNObjectsImageFilter->SetAttribute(LabelShapeKeepNObjectsImageFilterType::LabelObjectType::NUMBER_OF_PIXELS); // 根据像素数目选择最大的对象
    labelShapeKeepNObjectsImageFilter->Update();

    return labelShapeKeepNObjectsImageFilter->GetOutput();
}

//-----------------------------------------------------------------------------
ImageType_::Pointer ProstateVision::algorithm::ProstateSeg::MergeImages(ImageType_::Pointer image1, ImageType_::Pointer image2)
{
    // 创建一个空的输出图像，大小和输入图像一致
    ImageType_::Pointer output = ImageType_::New();
    output->CopyInformation(image1);
    output->SetRegions(image1->GetLargestPossibleRegion());
    output->Allocate();
    
    // 遍历每个像素，将两个输入图像中的非零值复制到输出图像中
    itk::ImageRegionIterator<ImageType_> it1(image1, image1->GetLargestPossibleRegion());
    itk::ImageRegionIterator<ImageType_> it2(image2, image2->GetLargestPossibleRegion());
    itk::ImageRegionIterator<ImageType_> it(output, output->GetLargestPossibleRegion());
    
    for (it1.GoToBegin(), it2.GoToBegin(), it.GoToBegin(); !it.IsAtEnd(); ++it1, ++it2, ++it)
    {
        PixelType value1 = it1.Get();
        PixelType value2 = it2.Get();
        if (value1 > 0) // 如果第一个图像中的像素值大于0，就复制到输出图像中
        {
            it.Set(1);
        }
        else if (value2 > 0) // 如果第二个图像中的像素值大于0，就复制到输出图像中
        {
            it.Set(2);
        }
        else // 否则，输出图像中的像素值为0
        {
            it.Set(0);
        }
    }

    return output;
}

//-----------------------------------------------------------------------------
void ProstateVision::algorithm::ProstateSeg::WriteImage(ImageType_::Pointer image, const QString& fileName)
{
    typedef itk::ImageFileWriter<ImageType_> WriterType;
    WriterType::Pointer writer = WriterType::New();
    writer->SetFileName(fileName.toStdString().c_str());
    writer->SetInput(image);
    writer->Update();
}

//-----------------------------------------------------------------------------
std::vector<OutputImageType::Pointer> ProstateVision::algorithm::ProstateSeg::ResampleNiiFiles(const QString& t2wFilePath, const QString& adcFilePath, const QString& dwiFilePath)
{
    // Create a vector to store the output images
    std::vector<OutputImageType::Pointer> outputImages;

    // Create a loop to process each input file
    for (int i = 0; i < 3; i++)
    {
        // Get the current input file name
        QString inputFileName;
        if (i == 0)
        {
            inputFileName = t2wFilePath;
        }
        else if (i == 1)
        {
            inputFileName = adcFilePath;
        }
        else
        {
            inputFileName = dwiFilePath;
        }

        // Create a reader to read the nii file
        auto reader = itk::ImageFileReader<InputImageType>::New();
        reader->SetFileName(inputFileName.toStdString().c_str());

        // Get the input image information
        auto inputImage = reader->GetOutput();
        reader->Update();
        auto inputSize = inputImage->GetLargestPossibleRegion().GetSize();
        auto inputSpacing = inputImage->GetSpacing();
        auto inputOrigin = inputImage->GetOrigin();

        // Define the output image information
        OutputImageType::SizeType outputSize;
        outputSize[0] = 384;
        outputSize[1] = 384;
        outputSize[2] = 96;
        OutputImageType::SpacingType outputSpacing;
        outputSpacing[0] = inputSpacing[0] * static_cast<double>(inputSize[0]) / static_cast<double>(outputSize[0]);
        outputSpacing[1] = inputSpacing[1] * static_cast<double>(inputSize[1]) / static_cast<double>(outputSize[1]);
        outputSpacing[2] = inputSpacing[2] * static_cast<double>(inputSize[2]) / static_cast<double>(outputSize[2]);

        OutputImageType::PointType outputOrigin;
        outputOrigin[0] = inputOrigin[0];
        outputOrigin[1] = inputOrigin[1];
        outputOrigin[2] = inputOrigin[2];

        // Create a resample filter to resample the image
        auto resampler = itk::ResampleImageFilter<InputImageType, OutputImageType>::New();
        resampler->SetInput(inputImage);
        resampler->SetSize(outputSize);
        resampler->SetOutputSpacing(outputSpacing);
        resampler->SetOutputDirection(inputImage->GetDirection());
        resampler->SetOutputOrigin(inputImage->GetOrigin());

		// Get the output image and add it to the vector
		auto outputImage = resampler->GetOutput();
        resampler->Update();
		outputImages.push_back(outputImage);
    }

    // Return the vector of images
    return outputImages;
}

//-----------------------------------------------------------------------------
ImageType_::Pointer ProstateVision::algorithm::ProstateSeg::reset_shape(ImageType_::Pointer inputImage)
{
    auto inputSize = inputImage->GetLargestPossibleRegion().GetSize();
    auto inputSpacing = inputImage->GetSpacing();
    auto inputOrigin = inputImage->GetOrigin();

    // Define the output image information
    ImageType_::SizeType outputSize;
    outputSize[0] = 384;
    outputSize[1] = 384;
    outputSize[2] = 32;
    ImageType_::SpacingType outputSpacing;
    outputSpacing[0] = inputSpacing[0] * static_cast<double>(inputSize[0]) / static_cast<double>(outputSize[0]);
    outputSpacing[1] = inputSpacing[1] * static_cast<double>(inputSize[1]) / static_cast<double>(outputSize[1]);
    outputSpacing[2] = inputSpacing[2] * static_cast<double>(inputSize[2]) / static_cast<double>(outputSize[2]);

    ImageType_::PointType outputOrigin;
    outputOrigin[0] = inputOrigin[0];
    outputOrigin[1] = inputOrigin[1];
    outputOrigin[2] = inputOrigin[2];

    auto resampler = itk::ResampleImageFilter<ImageType_, ImageType_>::New();
    resampler->SetInput(inputImage);

    resampler->SetSize(outputSize);
    resampler->SetOutputSpacing(outputSpacing);
    resampler->SetOutputDirection(inputImage->GetDirection());
    resampler->SetOutputOrigin(inputImage->GetOrigin());

    resampler->Update();
    return resampler->GetOutput();
}

//-----------------------------------------------------------------------------
void ProstateVision::algorithm::ProstateSeg::slidingWindowInference(torch::jit::script::Module model, ImageType::Pointer image0, ImageType::Pointer image1, ImageType::Pointer image2, int window_size, int stride)
{
    // 获取图像的高度、宽度和深度
    int h = image0->GetLargestPossibleRegion().GetSize()[0];
    int w = image0->GetLargestPossibleRegion().GetSize()[1];
    int d = image0->GetLargestPossibleRegion().GetSize()[2];

    // 创建一个零张量来存储预测结果
    torch::Tensor predictions = torch::zeros({h, w, d}, torch::kFloat);
    torch::Tensor predictions_task2 = torch::zeros({h, w, d}, torch::kFloat);

    // 创建一个零张量来存储预测次数
    torch::Tensor count_predictions = torch::zeros({h, w, d}, torch::kFloat);

    torch::Tensor input2img = torch::zeros({h, w, d}, torch::kFloat);

    // 遍历图像的每个窗口
    for (int i = 0; i <= h - window_size; i += stride) {
        for (int j = 0; j <= w - window_size; j += stride) {
            for (int k = 0; k <= d - window_size; k += stride) {
                // 截取一个窗口
                ImageType::RegionType region;
                ImageType::IndexType index;
                index[0] = i;
                index[1] = j;
                index[2] = k;
                region.SetIndex(index);
                ImageType::SizeType size;
                size[0] = window_size;
                size[1] = window_size;
                size[2] = window_size;
                region.SetSize(size);

                itk::ImageRegionIterator<ImageType> it0(image0, region);
                torch::Tensor image_patch_tensor0 = torch::zeros({96,96,96}, torch::kFloat);
                itk::ImageRegionIterator<ImageType> it1(image1, region);
                torch::Tensor image_patch_tensor1 = torch::zeros({96,96,96}, torch::kFloat);
                itk::ImageRegionIterator<ImageType> it2(image2, region);
                torch::Tensor image_patch_tensor2 = torch::zeros({96,96,96}, torch::kFloat);

                for (; !it2.IsAtEnd() && !it1.IsAtEnd() && !it0.IsAtEnd(); ++it2, ++it1, ++it0) {
                    // 序列理论上都是一样的
                    ImageType::IndexType index = it2.GetIndex();

                    image_patch_tensor2[index[0]-i][index[1]-j][index[2]-k]= it2.Get();                                
                    image_patch_tensor1[index[0]-i][index[1]-j][index[2]-k]= it1.Get();                                
                    image_patch_tensor0[index[0]-i][index[1]-j][index[2]-k]= it0.Get();                                
                }

                auto stack = torch::stack({image_patch_tensor0.unsqueeze(0), image_patch_tensor2.unsqueeze(0), image_patch_tensor1.unsqueeze(0)}, 1);

                // // 送入模型进行预测
                auto output = model.forward({stack});

                torch::Tensor outputTensor_0 = output.toTuple()->elements()[0].toTensor();
                torch::Tensor softmax_output = torch::softmax(outputTensor_0, 1, torch::kFloat);
                torch::Tensor argmax_output = torch::argmax(softmax_output, 1);

                argmax_output = argmax_output.squeeze();
                argmax_output = argmax_output.to(torch::kFloat);

                torch::Tensor outputTensor_1 = output.toTuple()->elements()[1].toTensor();
                torch::Tensor softmax_output1 = torch::softmax(outputTensor_1, 1, torch::kFloat);
                torch::Tensor argmax_output1 = torch::argmax(softmax_output1, 1);
                argmax_output1 = argmax_output1.squeeze();
                argmax_output1 = argmax_output1.to(torch::kFloat);

                predictions.slice(0, i, i + window_size).slice(1, j, j + window_size).slice(2, k, k + window_size) += argmax_output;

                predictions_task2.slice(0, i, i + window_size).slice(1, j, j + window_size).slice(2, k, k + window_size) += argmax_output1;

                // // 累加预测次数
                count_predictions.slice(0, i, i + window_size).slice(1, j, j + window_size).slice(2, k, k + window_size) += 1;
            }
        }
    }

    // 取平均值作为最终的预测结果
    predictions = (predictions / count_predictions).round().to(torch::kFloat);
    predictions_task2 = (predictions_task2 / count_predictions).round().to(torch::kFloat);

    // 遍历保存结果
    ImageType_::Pointer output_task2_image = ImageType_::New();
    ImageType_::IndexType start_;
    start_.Fill(0);
    ImageType_::RegionType region_(start_, image0->GetLargestPossibleRegion().GetSize());
    output_task2_image->SetRegions(region_);
    output_task2_image->Allocate();
    itk::ImageRegionIterator<ImageType_> iterator_(output_task2_image, region_);
    while (!iterator_.IsAtEnd()) {
        ImageType_::IndexType index = iterator_.GetIndex();
        iterator_.Set(predictions_task2[index[0]][index[1]][index[2]].item<float>());
        ++iterator_; // 移动迭代器到下一个像素
    }
    output_task2_image->SetSpacing(image0->GetSpacing());
    output_task2_image->SetOrigin(image0->GetOrigin());
    output_task2_image->SetDirection(image0->GetDirection());

    output_task2_image = reset_shape(output_task2_image);

    // ImageType_::Pointer output_task1_image = ImageType_::New();
    // ImageType_::IndexType start;
    // start.Fill(0);
    // ImageType_::RegionType region(start, image0->GetLargestPossibleRegion().GetSize());
    // output_task1_image->SetRegions(region);
    // output_task1_image->Allocate();
    // itk::ImageRegionIterator<ImageType_> iterator(output_task1_image, region);
    // while (!iterator.IsAtEnd()) {
    //     ImageType_::IndexType index = iterator.GetIndex();
    //     iterator.Set(predictions[index[0]][index[1]][index[2]].item<float>());
    //     ++iterator; // 移动迭代器到下一个像素
    // }

    // output_task1_image->SetSpacing(image0->GetSpacing());
    // output_task1_image->SetOrigin(image0->GetOrigin());
    // output_task1_image->SetDirection(image0->GetDirection());
    // output_task1_image = reset_shape(output_task1_image);

    // task2 取最大联通域
    // 获取label为1的最大连通区域
    ImageType_::Pointer output_task2_label1 = GetLargestConnectedComponent(output_task2_image, 1);
    // 获取label为2的最大连通区域
    ImageType_::Pointer output_task2_label2 = GetLargestConnectedComponent(output_task2_image, 2);

    // 合并两个输出图像
    ImageType_::Pointer output_task2_large = MergeImages(output_task2_label1, output_task2_label2);
    output_task2_large->SetSpacing(image0->GetSpacing());
    output_task2_large->SetOrigin(image0->GetOrigin());
    output_task2_large->SetDirection(image0->GetDirection());
    WriteImage(output_task2_large, outputFilePath);

    // ImageType_::Pointer output_task1_large = GetLargestConnectedComponent(output_task1_image, 1);
    // output_task1_large->SetSpacing(image0->GetSpacing());
    // output_task1_large->SetOrigin(image0->GetOrigin());
    // output_task1_large->SetDirection(image0->GetDirection());
    // WriteImage(output_task1_large, "output_task1_large.nii.gz");
}
