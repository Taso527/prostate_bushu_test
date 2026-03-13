#ifndef VTKRESLICEROTATOR_H
#define VTKRESLICEROTATOR_H

#include <vtkMatrix4x4.h>

class vtkImageResliceToColors;

namespace ProstateVision::vtk
{
class vtkResliceRotator
{
    public:
        vtkResliceRotator() = default;
        ~vtkResliceRotator() = default;
        static void rotatePlane(vtkMatrix4x4* t_sourceMatrix,
                                vtkMatrix4x4* t_destinationMatrix, double t_angle);
    };
}

#endif // VTKRESLICEROTATOR_H
