#ifndef slic3r_GUI_Transition_hpp_
#define slic3r_GUI_Transition_hpp_

#include <wx/colour.h>

#include <chrono>
#include <functional>

class wxWindow;

// Short, purely visual transitions. They run on GTK's frame clock and never delay
// the action itself. On other platforms everything switches at once, as before.
namespace Transition {

constexpr int PageMs   = 150;
constexpr int WidgetMs = 120;

// False when animations are off in the desktop settings or in Preferences.
bool enabled();
// false turns off every animation, web pages included (prefers-reduced-motion);
// true goes back to the desktop's setting.
void allow(bool allowed);

double ease_out(double t);

// Calls step(t) once per frame with t going from 0 to 1. Starting another animation
// with the same key (a string literal) on the same window replaces the running one.
// Calls step(1) at once when animations are disabled.
void animate(wxWindow *window, const char *key, int ms, std::function<void(double)> step);

// Call right before showing a page.
void fade_in(wxWindow *window);

// A colour which blends towards its new value when a widget is repainted with another one.
class Colour
{
public:
    wxColour operator()(wxWindow *window, const wxColour &target);

private:
    wxColour current() const;

    wxColour                              m_from, m_to;
    std::chrono::steady_clock::time_point m_start;
};

} // namespace Transition

#endif // !slic3r_GUI_Transition_hpp_
