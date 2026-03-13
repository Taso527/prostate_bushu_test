#ifndef SMARTDJDECODERREGISTRATION_H
#define SMARTDJDECODERREGISTRATION_H

#include <atomic>
#include "utils.h"

namespace ProstateVision::core
{
    class export SmartDJDecoderRegistration
    {
    public:
        SmartDJDecoderRegistration() = default;
        ~SmartDJDecoderRegistration() = default;

        static void registerCodecs();
        static void cleanup();

    private:
        inline static std::atomic<int> m_referenceCount = 0;
    };
}

#endif // SMARTDJDECODERREGISTRATION_H
