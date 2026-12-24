#include "Transition.hpp"

#include <wx/window.h>

#include <algorithm>

#ifdef __WXGTK__
#include <gtk/gtk.h>
#endif

namespace Transition {

double ease_out(double t) { return 1. - (1. - t) * (1. - t) * (1. - t); }

#ifdef __WXGTK__

static const char *const EnableAnimations = "gtk-enable-animations";

bool enabled()
{
    gboolean on = FALSE;
    if (GtkSettings *settings = gtk_settings_get_default())
        g_object_get(settings, EnableAnimations, &on, nullptr);
    return on;
}

void allow(bool allowed)
{
    GtkSettings *settings = gtk_settings_get_default();
    if (settings == nullptr)
        return;
    if (allowed)
        gtk_settings_reset_property(settings, EnableAnimations);
    else
        g_object_set(settings, EnableAnimations, FALSE, nullptr);
}

namespace {

struct Animation
{
    const char *                key;
    gint64                      duration; // us
    gint64                      start{0};
    std::function<void(double)> step;
};

gboolean on_tick(GtkWidget *widget, GdkFrameClock *clock, gpointer data)
{
    auto *       animation = static_cast<Animation *>(data);
    const gint64 now       = gdk_frame_clock_get_frame_time(clock);
    // Count from the first frame: building the page may have taken a while.
    if (animation->start == 0)
        animation->start = now;
    const double t = std::min(1., double(now - animation->start) / double(animation->duration));
    animation->step(t);
    if (t < 1.)
        return G_SOURCE_CONTINUE;
    g_object_set_data(G_OBJECT(widget), animation->key, nullptr);
    return G_SOURCE_REMOVE;
}

} // namespace

void animate(wxWindow *window, const char *key, int ms, std::function<void(double)> step)
{
    GtkWidget *widget = window != nullptr ? window->GetHandle() : nullptr;
    if (widget == nullptr)
        return;
    if (const guint running = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(widget), key))) {
        gtk_widget_remove_tick_callback(widget, running);
        g_object_set_data(G_OBJECT(widget), key, nullptr);
    }
    if (!enabled()) {
        step(1.);
        return;
    }
    auto *      animation = new Animation{key, gint64(ms) * 1000, 0, std::move(step)};
    const guint id        = gtk_widget_add_tick_callback(widget, on_tick, animation,
                                                  [](gpointer data) { delete static_cast<Animation *>(data); });
    g_object_set_data(G_OBJECT(widget), key, GUINT_TO_POINTER(id));
}

void fade_in(wxWindow *window)
{
    GtkWidget *widget = window != nullptr ? window->GetHandle() : nullptr;
    if (widget == nullptr)
        return;
    if (enabled())
        gtk_widget_set_opacity(widget, 0.);
    animate(window, "bbl-fade-in", PageMs, [widget](double t) { gtk_widget_set_opacity(widget, ease_out(t)); });
}

#else

bool enabled() { return false; }
void allow(bool) {}
void animate(wxWindow *, const char *, int, std::function<void(double)> step) { step(1.); }
void fade_in(wxWindow *) {}

#endif

wxColour Colour::operator()(wxWindow *window, const wxColour &target)
{
    if (target == m_to)
        return current();
    // Nothing to blend from on the first paint.
    const bool blend = m_to.IsOk() && target.IsOk() && enabled();
    m_from           = blend ? current() : target;
    m_to             = target;
    if (blend) {
        m_start = std::chrono::steady_clock::now();
        animate(window, "bbl-repaint", WidgetMs, [window](double) { window->Refresh(); });
    }
    return m_from;
}

wxColour Colour::current() const
{
    if (m_from == m_to)
        return m_to;
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_start).count();
    if (ms >= WidgetMs)
        return m_to;
    const double t   = ease_out(ms / WidgetMs);
    auto         mix = [t](unsigned char a, unsigned char b) { return static_cast<unsigned char>(a + (b - a) * t + .5); };
    return wxColour(mix(m_from.Red(), m_to.Red()), mix(m_from.Green(), m_to.Green()),
                    mix(m_from.Blue(), m_to.Blue()), mix(m_from.Alpha(), m_to.Alpha()));
}

} // namespace Transition
