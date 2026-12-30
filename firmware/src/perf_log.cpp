#include "perf_log.h"

#include <Arduino.h>
#include <esp_heap_caps.h>

#include <algorithm>

namespace perf {
namespace {

constexpr uint32_t kReportMs = 1000;
constexpr uint32_t kIdleGapMs = 300;
constexpr uint32_t kInternalHeap = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;

struct Window {
  uint32_t startedMs = 0;
  uint32_t frames = 0;
  uint32_t frameMs = 0;
  uint32_t worstMs = 0;
  uint32_t flushUs = 0;
  uint64_t pixels = 0;
};

Window window;
uint32_t lastFrameMs = 0;
uint32_t pendingFlushUs = 0;
decltype(lv_disp_drv_t::flush_cb) driverFlush = nullptr;

void timedFlush(lv_disp_drv_t* driver, const lv_area_t* area, lv_color_t* pixels) {
  const uint32_t started = micros();
  driverFlush(driver, area, pixels);
  pendingFlushUs += micros() - started;
}

void report(uint32_t spanMs) {
  Serial.printf("perf fps=%.1f frame=%lums worst=%lums flush=%lums px=%lu heap=%u block=%u\n",
                window.frames * 1000.0f / spanMs, (unsigned long)(window.frameMs / window.frames),
                (unsigned long)window.worstMs,
                (unsigned long)(window.flushUs / window.frames / 1000),
                (unsigned long)(window.pixels / window.frames),
                (unsigned)heap_caps_get_free_size(kInternalHeap),
                (unsigned)heap_caps_get_largest_free_block(kInternalHeap));
}

void onFrame(lv_disp_drv_t*, uint32_t elapsedMs, uint32_t pixels) {
  const uint32_t now = millis();
  if (now - lastFrameMs > kIdleGapMs) {
    window = {};
    window.startedMs = now - elapsedMs;
  }
  lastFrameMs = now;

  window.frames++;
  window.frameMs += elapsedMs;
  window.worstMs = std::max(window.worstMs, elapsedMs);
  window.flushUs += pendingFlushUs;
  window.pixels += pixels;
  pendingFlushUs = 0;

  const uint32_t spanMs = now - window.startedMs;
  if (spanMs < kReportMs) return;
  report(spanMs);
  window = {};
  window.startedMs = now;
}

}  // namespace

void attach(lv_disp_drv_t& driver) {
  if (!kEnabled) return;
  driverFlush = driver.flush_cb;
  driver.flush_cb = timedFlush;
  driver.monitor_cb = onFrame;
}

}  // namespace perf
