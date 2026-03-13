#include <vtkRenderWindowInteractor.h>
#include <vtkObjectFactory.h>
#include "vtkwidgetmprcallback.h"
#include "vtkwidgetmprinteractorstyle.h"

vtkStandardNewMacro(ProstateVision::vtk::vtkWidgetMPRCallback);

//-----------------------------------------------------------------------------
void ProstateVision::vtk::vtkWidgetMPRCallback::Execute(vtkObject* caller, const unsigned long eventId, void* callData)
{
    if (eventId == ModifiedEvent)
    {
        if (auto* const interactorStyle = dynamic_cast<vtkWidgetMPRInteractorStyle*>(
                vtkRenderWindow::SafeDownCast(caller)->GetInteractor()->GetInteractorStyle()))
        {
            interactorStyle->rescaleAxisActor();
        }
    }
}
