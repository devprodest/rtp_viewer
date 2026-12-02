#include "grid_view.h"

#include "analysis/frame_context.h"
#include "app/settings.h"
#include "log/logger.h"
#include "render/overlay.h"
#include "render/ui/ui_color_scheme.h"
#include "render/viewport.h"
#include "util/utils.h"

//------------------------------------------------------- Доступные шаги
//-------------------------------------------------

/// \brief Доступные шаги сетки в пикселях кадра. Единственное место, где
///        задаётся список. Cycle идёт по массиву, ini-значение валидируется
///        по массиву. Добавить/убрать шаг — правится только здесь.
static const int GRID_STEPS[] = {32, 64, 128};
#define GRID_STEPS_COUNT   ((int)(sizeof(GRID_STEPS) / sizeof(GRID_STEPS[ 0 ])))

/// Если шаг на экране меньше — линии не рисуем (каша при zoom-out).
#define GRID_MIN_SCREEN_PX 8

static bool g_enabled = false;
static int g_step     = 0; // индекс в GRID_STEPS[], не само значение

//------------------------------------------------------- Внутреннее ---------------------------------------------------

static bool step_is_valid(int step)
{
    for (int i = 0; i < GRID_STEPS_COUNT; i++)
    {
        if (GRID_STEPS[ i ] == step)
        {
            return true;
        }
    }
    return false;
}

static int step_to_index(int step)
{
    for (int i = 0; i < GRID_STEPS_COUNT; i++)
    {
        if (GRID_STEPS[ i ] == step)
        {
            return i;
        }
    }
    return 0;
}

//------------------------------------------------------- API ---------------------------------------------------------

void grid_view_init(void)
{
    bool on;
    if (settings_get_feature_bool("grid", "enabled", &on))
    {
        g_enabled = on;
    }

    int step = GRID_STEPS[ 0 ];
    int s    = 0;
    if (settings_get_feature_int("grid", "step", &s) && step_is_valid(s))
    {
        step = s;
    }

    g_step = step_to_index(step);
    log_info("grid: %s, step=%d", g_enabled ? "enabled" : "disabled", GRID_STEPS[ g_step ]);
}

void grid_view_toggle(void)
{
    g_enabled = !g_enabled;
    settings_set_feature_bool("grid", "enabled", g_enabled);
    log_info("Grid %s (step %d)", g_enabled ? "enabled" : "disabled", GRID_STEPS[ g_step ]);
}

void grid_view_cycle_step(void)
{
    g_step = (g_step + 1) % GRID_STEPS_COUNT;
    settings_set_feature_int("grid", "step", GRID_STEPS[ g_step ]);
    log_info("Grid step: %d", GRID_STEPS[ g_step ]);
}

bool grid_view_is_enabled(void)
{
    return g_enabled;
}

void grid_view_disable(void)
{
    if (!g_enabled)
    {
        return;
    }
    g_enabled = false;
    settings_set_feature_bool("grid", "enabled", false);
    log_info("Grid disabled");
}

void grid_view_draw(image_size_s win, float dpi_scale)
{
    (void)dpi_scale;

    if (!g_enabled)
    {
        return;
    }
    if (!frame_context_is_valid())
    {
        return;
    }
    if (win.x <= 0 || win.y <= 0)
    {
        return;
    }

    const image_size_s fsize = frame_context_size();
    if (fsize.x <= 0 || fsize.y <= 0)
    {
        return;
    }

    const point_s vp_point     = viewport_get_point();
    const image_size_s vp_size = viewport_get_size();
    if (vp_size.x <= 0 || vp_size.y <= 0)
    {
        return;
    }

    const int step_px = GRID_STEPS[ g_step ];

    // Шаг сетки в экранных пикселях (масштабируется с zoom).
    const int screen_step_x = (int)((int64_t)step_px * (int64_t)vp_size.x / (int64_t)fsize.x);
    const int screen_step_y = (int)((int64_t)step_px * (int64_t)vp_size.y / (int64_t)fsize.y);

    if (screen_step_x < GRID_MIN_SCREEN_PX || screen_step_y < GRID_MIN_SCREEN_PX)
    {
        return;
    }

    fcolor_rgba_s color = UI_COLOR_ACCENT_PRIMARY;
    color.a             = 0.4f;
    const int thickness = 1;

    const int clip_x0 = utils_max(vp_point.x, 0);
    const int clip_y0 = utils_max(vp_point.y, 0);
    const int clip_x1 = utils_min(vp_point.x + vp_size.x, win.x);
    const int clip_y1 = utils_min(vp_point.y + vp_size.y, win.y);
    if (clip_x0 >= clip_x1 || clip_y0 >= clip_y1)
    {
        return;
    }

    const int x_end = vp_point.x + vp_size.x;
    for (int sx = vp_point.x; sx <= x_end; sx += screen_step_x)
    {
        if (sx < clip_x0 || sx >= clip_x1)
        {
            continue;
        }
        overlay_rect_draw((rect_s) {sx, clip_y0, sx + thickness, clip_y1}, color);
    }

    const int y_end = vp_point.y + vp_size.y;
    for (int sy = vp_point.y; sy <= y_end; sy += screen_step_y)
    {
        if (sy < clip_y0 || sy >= clip_y1)
        {
            continue;
        }
        overlay_rect_draw((rect_s) {clip_x0, sy, clip_x1, sy + thickness}, color);
    }
}
