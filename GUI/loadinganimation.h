#ifndef FORMLOADINGANIMATION_H
#define FORMLOADINGANIMATION_H

#include <qmovie.h>
#include <qdialog.h>
#include "ui_loadinganimation.h"

namespace ProstateVision::gui
{
    class LoadingAnimation final : public QDialog
    {
        Q_OBJECT
    public:
        explicit LoadingAnimation(QWidget* parent = Q_NULLPTR);
        ~LoadingAnimation() = default;

    private:
        Ui::LoadingAnimation m_ui = {};
        QMovie m_movie {};

        void initView();
    };
}

#endif // FORMLOADINGANIMATION_H
