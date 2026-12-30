#pragma once

#include <lvgl.h>

// One serial line per second of redraw. The console shares GPIO43 with the LED
// ring, so a build that logs must leave the ring off.
namespace perf {

#ifdef UI_PERF_LOG
constexpr bool kEnabled = true;
#else
constexpr bool kEnabled = false;
#endif

// Wraps the flush callback, so call it after the driver has one.
void attach(lv_disp_drv_t& driver);

}  // namespace perf
