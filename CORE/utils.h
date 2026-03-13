#ifndef UTILS_H
#define UTILS_H

#include <vtkCommand.h>
#include <vtkDICOMTag.h>

#define export __declspec(dllexport)
#define unused(x) (void)x;
constexpr auto overlaysInformation = "VTK/overlays.json";

enum class transformationType
{
    none,
    flipHorizontal,
    flipVertical,
    rotateLeft,
    rotateRight,
    invert,
    scrollMouse,
    zoom,
    pan,
    windowLevel
};

enum class overlayKey
{
    zoom = 1001,
    series = 1003,
    window = 2625616,
    level = 2625617
};

enum vtkCustomEvents : unsigned long
{
    changeScrollValue = vtkCommand::UserEvent + 1,
    defaultCursor = changeScrollValue + 1,
    cursorMove = defaultCursor + 1,
    cursorFinishMovement = cursorMove + 1,
    cursorRotate = cursorFinishMovement + 1,
    imageChanged = cursorRotate + 1,
    qualityLow = imageChanged + 1,
    qualityHigh = qualityLow + 1,
};

namespace ProstateVision::core
{
class export Utils
{
    public:
        Utils() = default;
        ~Utils() = default;

        static void processTagFormat(const vtkDICOMTag& t_tag, std::string& t_value);

    private:
        [[nodiscard]] static std::string getDateFormat(const std::string& t_date);
        [[nodiscard]] static std::string getTimeFormat(const std::string& t_time);
    };
}

#endif // UTILS_H
