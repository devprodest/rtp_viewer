#pragma once

#include <stdbool.h>

#include "util/types.h"

/// \brief Читает feature.grid.enabled и feature.grid.step из настроек.
void grid_view_init(void);

void grid_view_toggle(void);
void grid_view_cycle_step(void); // 32 → 64 → 128 → 32

bool grid_view_is_enabled(void);
void grid_view_disable(void);

/// \brief Рисует сетку. Вызывать внутри overlay_begin/overlay_end.
void grid_view_draw(image_size_s win, float dpi_scale);
