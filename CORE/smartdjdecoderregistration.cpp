#include <dcmtk/dcmjpeg/djdecode.h>
#include "smartdjdecoderregistration.h"

void ProstateVision::core::SmartDJDecoderRegistration::registerCodecs()
{
    if (!m_referenceCount)
    {
        DJDecoderRegistration::registerCodecs();
    }
    ++m_referenceCount;
}

//-----------------------------------------------------------------------------
void ProstateVision::core::SmartDJDecoderRegistration::cleanup()
{
    if (m_referenceCount > 0)
    {
        --m_referenceCount;
    }
    if (!m_referenceCount)
    {
        DJDecoderRegistration::cleanup();
    }
}
