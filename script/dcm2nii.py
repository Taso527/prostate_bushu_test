import os
import shutil
import pydicom

import pandas as pd
import SimpleITK as sitk


def get_information(List):
    SeriesID = []
    SeriesDescription = []
    FilePath = []
    BValue = []

    for path in iter(List):
        information = {}
        ds = pydicom.dcmread(path)

        if 'SeriesDescription' in ds.dir():
            information['SeriesDescription'] = ds.SeriesDescription
        else:
            information['SeriesDescription'] = 'NA'
        information['SeriesID'] = ds.PatientID
        information['FilePath'] = path
        information['BValue'] = ds.DiffusionBValue if 'DiffusionBValue' in ds else 'NA'

        SeriesID.append(information['SeriesID'])
        SeriesDescription.append(information['SeriesDescription'])
        FilePath.append(information['FilePath'])
        BValue.append(information['BValue'])

    metadata = {
        'SeriesID': SeriesID,
        'SeriesDescription': SeriesDescription,
        'FilePath': FilePath,
        'BValue': BValue
    }

    metadata = pd.DataFrame(metadata)

    T2 = metadata[
        metadata['SeriesDescription'].str.contains('T2|t2')
        & ~metadata['SeriesDescription'].str.contains(
            'sag|cor|Cor|Sag|SPAIR|spair|T2W_HR|T2W_TSE PPS|VWIP T2W_mDixon_TSE|eT2_SPIR_AX_MVXD_HR_RT|eT2_AX_MVXD_HR_RT|eT2W_TSE PSS|T2W_TSE_ax2|T2W_TSE_ax4|WIP T2W_TSE_ax|RTr Ax T2 PROP|RTr Ax fs T2 Prop shim|RTr Ax fs T2 Propeller'
        )
    ]

    DWI = metadata[
        metadata['SeriesDescription'].str.contains('DWI|dwi')
        & ~metadata['SeriesDescription'].str.contains(
            'dADC|dDWI|epi_dwi_tra_ADC|epi_dwi_tra_3b_ADC|SNR'
        )
    ]
    DWI = DWI[DWI['BValue'] == 1000]

    ADC = metadata[
        metadata['SeriesDescription'].str.contains(
            'dDWI|dADC|dWIP|epi_dwi_tra_3b_ADC|epi_dwi_tra_ADC'
        )
    ]
    return T2, DWI, ADC


# 遍历文件夹，获取所有.dcm切片路径
def find_dcms(path):
    dcm_paths = []
    file_list = os.listdir(path)
    for file in file_list:
        cur_path = os.path.join(path, file)
        if os.path.isdir(cur_path):
            find_dcms(cur_path)
        else:
            if ".dcm" in file.lower():
                dcm_paths.append(os.path.join(path, file))
    return dcm_paths


def dcm2nii(input_dir, output_dir):
    modality_names = ['T2', 'DWI', 'ADC']

    dcms = find_dcms(input_dir)
    T2, DWI, ADC = get_information(dcms)
    T2_dcms = T2['FilePath'].tolist()
    DWI_dcms = DWI['FilePath'].tolist()
    ADC_dcms = ADC['FilePath'].tolist()
    dcms_lists = [T2_dcms, DWI_dcms, ADC_dcms]

    T2_dcm_dir = os.path.join(output_dir, 'T2')
    DWI_dcm_dir = os.path.join(output_dir, 'DWI')
    ADC_dcm_dir = os.path.join(output_dir, 'ADC')
    dcm_dir_paths = [T2_dcm_dir, DWI_dcm_dir, ADC_dcm_dir]
    os.makedirs(T2_dcm_dir, exist_ok=True)
    os.makedirs(DWI_dcm_dir, exist_ok=True)
    os.makedirs(ADC_dcm_dir, exist_ok=True)

    for i in range(3):
        dcms_list = dcms_lists[i]
        target_folder = dcm_dir_paths[i]
        for dcm_path in dcms_list:
            dcm_name = os.path.basename(dcm_path)
            shutil.copy(dcm_path, os.path.join(target_folder, dcm_name))

    for i in range(3):
        dcm_dir = dcm_dir_paths[i]
        series_IDs = sitk.ImageSeriesReader.GetGDCMSeriesIDs(dcm_dir)
        for series_ID in series_IDs:
            try:
                series_file_names = sitk.ImageSeriesReader.GetGDCMSeriesFileNames(
                    dcm_dir, series_ID
                )
                series_reader = sitk.ImageSeriesReader()
                series_reader.SetFileNames(series_file_names)
                image3D = series_reader.Execute()
                output_name = modality_names[i] + ".nii.gz"
                sitk.WriteImage(image3D, os.path.join(output_dir, output_name))
            except:
                pass

# dcm2nii("D:\\Private_datasets\\000016807", "C:\\Users\\86130\\Desktop\\dicom_preprocess")

                