#include "pyThreadStateLock.h"
#include "dcm2niiThread.h"

ProstateVision::core::Dcm2NiiThread::Dcm2NiiThread(const QString& pythonHome, const QString& inputPath, const QString& outputPath)
    : pythonHome_(pythonHome), inputPath_(inputPath), outputPath_(outputPath)
{
    if (!Py_IsInitialized())
        {
            //1.初始化Python解释器，这是调用操作的第一步
            Py_SetPythonHome(pythonHome_.toStdWString().c_str());
            Py_Initialize();
            if (!Py_IsInitialized()) {
                qDebug("初始化Python解释器失败");
            }
            else {
                PyRun_SimpleString("import sys");
                PyRun_SimpleString("sys.path.append('C:/Users/86130/Desktop/ProstateAI/core')");
                // 初始化线程支持
                PyEval_InitThreads();
                // 启动子线程前执行，为了释放PyEval_InitThreads获得的全局锁，否则子线程可能无法获取到全局锁。
                PyEval_ReleaseThread(PyThreadState_Get());
                qDebug("初始化Python解释器成功");
            }
        }
}

//-----------------------------------------------------------------------------
void ProstateVision::core::Dcm2NiiThread::run()
{
    int result = ConvertDcmToNii(inputPath_, outputPath_);
    emit conversionFinished(result);
}

//-----------------------------------------------------------------------------
int ProstateVision::core::Dcm2NiiThread::ConvertDcmToNii(const QString& inputPath, const QString& outputPath)
{
    //获取全局锁
    class PyThreadStateLock PyThreadLock;

    // Import the Python module
    PyObject* module = PyImport_ImportModule("dcm2nii");
    if (module == nullptr) {
        qDebug("Module not found: dcm2nii");
        return 0;
    }

    // Get the function object
    PyObject* func = PyObject_GetAttrString(module, "dcm2nii");
    if (!func || !PyCallable_Check(func)) {
        qDebug("Function not found: dcm2nii");
        return 0;
    }

    // Define parameters
    PyObject* pArgs = PyTuple_Pack(2,
        PyUnicode_DecodeFSDefault(inputPath.toUtf8().constData()),
        PyUnicode_DecodeFSDefault(outputPath.toUtf8().constData()));

    // Call the function
    PyObject_CallObject(func, pArgs);

    return 1;
}