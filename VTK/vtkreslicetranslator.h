#ifndef VTKRESLICETRANSLATOR_H
#define VTKRESLICETRANSLATOR_H

class vtkImageResliceToColors;
class vtkImageResliceToColor;
class vtkMatrix4x4;

namespace ProstateVision::vtk
{
    class vtkResliceTranslator
    {
    public:
        vtkResliceTranslator() = default;
        ~vtkResliceTranslator() = default;
        static void movePlaneX(vtkMatrix4x4*,
                               vtkMatrix4x4*, vtkMatrix4x4*, double* t_point);
    };
}

#endif // VTKRESLICETRANSLATOR_H
