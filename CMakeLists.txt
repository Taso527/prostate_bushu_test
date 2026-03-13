# 设置编译类型
set(CMAKE_BUILD_TYPE "Debug")

# cmake最低版本要求
cmake_minimum_required(VERSION 3.5)

# 项目名称，使用C++语言
project(ProstateVision LANGUAGES CXX)

# 设置C++标准版版本，并强制使用此标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 开启自动包含当前目录的头文件
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# 设置Qt的安装路径，用于查找Qt组件
set(CMAKE_PREFIX_PATH "D:/softwares/Q/5.15.2/msvc2019_64")

# 启用Qt的自动UI、MOC(Meta-Object Compiler)和RCC(Resource Compiler)功能
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# 指定 MSVC UTF-8 编码   
add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

# 查找Qt5，并包含Widgets组件
find_package(Qt5 REQUIRED COMPONENTS Widgets)

# LibTorch
# set(LibTorch_DIR "C:/Users/86130/Desktop/LibTorch/libtorch-debug/share/cmake/Torch")
# find_package(Torch REQUIRED PATHS ${LibTorch_DIR})

# The following code block is suggested to be used on Windows.
# According to https://github.com/pytorch/pytorch/issues/25457,
# the DLLs need to be copied to avoid memory errors.
# if (MSVC)
#   file(GLOB TORCH_DLLS "${TORCH_INSTALL_PREFIX}/lib/*.dll")
#   add_custom_command(TARGET ${PROJECT_NAME}
#                      POST_BUILD
#                      COMMAND ${CMAKE_COMMAND} -E copy_if_different
#                      ${TORCH_DLLS}
#                      $<TARGET_FILE_DIR:${PROJECT_NAME}>)
# endif (MSVC)

# ITK
# set(ITK_DIR "C:/Users/86130/Desktop/ITK/install-debug")
# find_package(ITK REQUIRED)
# include(${ITK_USE_FILE})

# DCMTK
SET(DCMTK_DIR "D:/Libs/DCMTK/install-release")
SET(DCMTK_INCLUDE_DIRS ${DCMTK_DIR}/include)
SET(DCMTK_LIBRARIES ${DCMTK_DIR}/lib)
include_directories(${DCMTK_INCLUDE_DIRS})
link_directories(${DCMTK_LIBRARIES})

# VTK
SET(VTK_DIR "D:/Libs/VTK/install")
SET(VTK_INCLUDE_DIRS ${VTK_DIR}/include/vtk-9.3)
SET(VTK_LIBRARIES ${VTK_DIR}/lib)
include_directories(${VTK_INCLUDE_DIRS})
link_directories(${VTK_LIBRARIES})
file(GLOB VTK_LIB ${VTK_LIBRARIES}/*d.lib)

# 添加zlib库的路径
link_directories("D:/anaconda/Library/lib")

# 包含python头文件目录
include_directories("D:/anaconda/envs/prostateAI/include")

# 链接python库文件
link_directories("D:/anaconda/envs/prostateAI/libs")

# 可执行程序生成的路径
set(EXEC_PATH "./bin")
set(EXECUTABLE_OUTPUT_PATH ${EXEC_PATH})

# 头文件路径
# set(PV_ALGORITHM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/algorithm)
set(PV_CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/CORE)
set(PV_GUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/GUI)
set(PV_VTK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/VTK)
set(PV_SCRIPT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/script)

# include_directories(${PV_ALGORITHM_DIR})
include_directories(${PV_CORE_DIR})
include_directories(${PV_GUI_DIR})
include_directories(${PV_VTK_DIR})
include_directories(${PV_SCRIPT_DIR})

# 获取源文件
# file(GLOB PV_ALGORITHM_SOURCES ${PV_ALGORITHM_DIR}/*.cpp)

file(GLOB PV_CORE_SOURCES ${PV_CORE_DIR}/*.cpp)

file(GLOB PV_GUI_SOURCES ${PV_GUI_DIR}/*.cpp)
file(GLOB PV_GUI_UI_FILES  ${PV_GUI_DIR}/*.ui)
qt5_wrap_ui(PV_GUI_UI_HEADERS ${PV_GUI_UI_FILES})

file(GLOB PV_VTK_SOURCES ${PV_VTK_DIR}/*.cpp)
file(GLOB PV_VTK_JSON_FILES ${PV_VTK_DIR}/*.json)

file(GLOB PV_SCRIPT_SOURCES ${PV_SCRIPT_DIR}/*.cpp)

file(GLOB PV_RESOURCE "*.qrc")

file(GLOB PV_MAIN_SOURCES "*.cpp")

# 创建可执行程序并链接依赖库
add_executable(${PROJECT_NAME}
    WIN32 
    # ${PV_ALGORITHM_SOURCES}
    ${PV_CORE_SOURCES}
    ${PV_GUI_SOURCES}
    ${PV_GUI_UI_HEADERS}
    ${PV_VTK_SOURCES}
    ${PV_VTK_JSON_FILES}
    ${PV_SCRIPT_SOURCES}
    ${PV_RESOURCE}
    ${PV_MAIN_SOURCES} 
)
target_link_libraries(${PROJECT_NAME} PRIVATE Qt5::Widgets)
target_link_libraries(${PROJECT_NAME} PRIVATE "${TORCH_LIBRARIES}")
# target_link_libraries(${PROJECT_NAME} PRIVATE "${ITK_LIBRARIES}" )
target_link_libraries(${PROJECT_NAME} PRIVATE zlib)
target_link_libraries(${PROJECT_NAME} PRIVATE 
    oflog
    ofstd
    dcmdata
    dcmimgle
    dcmimage
    ijg8
    ijg12
    ijg16
    dcmjpeg
    iphlpapi
    advapi32
    ws2_32
    netapi32
    wsock32
)
target_link_libraries(${PROJECT_NAME} PRIVATE ${VTK_LIB})
target_link_libraries(${PROJECT_NAME} PRIVATE "D:/anaconda/envs/prostateAI/libs/python313.lib")

# 设置C++标志，包括编译标志和包含目录
# target_compile_options(${PROJECT_NAME} PRIVATE ${TORCH_CXX_FLAGS})
# target_include_directories(${PROJECT_NAME} PRIVATE ${TORCH_INCLUDE_DIRS})

# @@@@@@@@@@  告诉 CMake Debug 也使用 release lib ———————————————————— 调试阶段
# 自己将python313.lib重新复制，并重命名为python313_d.lib来骗过visual studio，以使用debug
set(PYTHON_LIBRARY_DEBUG "D:/anaconda/envs/prostateAI/libs/python313_d.lib")
set(PYTHON_LIBRARY_RELEASE "D:/anaconda/envs/prostateAI/libs/python313.lib")

find_package(PythonLibs 3 REQUIRED)

target_link_libraries(${PROJECT_NAME} PRIVATE ${PYTHON_LIBRARIES})
# @@@@@@@@@@@@  欺骗结束