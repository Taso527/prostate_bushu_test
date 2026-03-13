#ifndef DCM2NIITTHREAD_H
#define DCM2NIITTHREAD_H

#include <QThread>
#include <QString>

namespace ProstateVision::core
{
    class Dcm2NiiThread : public QThread
    {
        Q_OBJECT

    public:
        Dcm2NiiThread(const QString& pythonHome, const QString& inputPath, const QString& outputPath);

    protected:
        void run() override;

    signals:
        void conversionFinished(int result);

    private:
        QString pythonHome_;
        QString inputPath_;
        QString outputPath_;

        int ConvertDcmToNii(const QString& inputPath, const QString& outputPath);
    };
}

#endif // DCM2NIITHREAD_H
