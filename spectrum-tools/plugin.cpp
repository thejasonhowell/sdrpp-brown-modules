#include "peaks.hpp"
#include <gui/gui.h>
#include <signal_path/signal_path.h>
using namespace std;
SDRPP_MOD_INFO{"spectrum_tools",
               "Peak detection, band guides and waterfall times",
               "SDR++ Brown Modules",
               1,
               0,
               0,
               1};
struct Guide {
  double a, b;
  const char *text;
  int group;
};
const Guide guides[] = {{2.4975, 2.5025, "WWV", 2},
                        {4.9975, 5.0025, "WWV", 2},
                        {7, 7.07, "40m CW", 0},
                        {7.07, 7.1, "Data", 1},
                        {7.125, 7.3, "40m phone", 0},
                        {9.9975, 10.0025, "WWV", 2},
                        {14, 14.07, "20m CW", 0},
                        {14.07, 14.1, "Digital", 1},
                        {14.15, 14.35, "20m phone", 0},
                        {14.9975, 15.0025, "WWV", 2},
                        {19.9975, 20.0025, "WWV", 2},
                        {28, 28.07, "10m CW", 0},
                        {28.07, 28.15, "Digital", 1},
                        {28.3, 29.3, "Phone", 0},
                        {50, 50.1, "CW", 0},
                        {50.1, 50.3, "Weak signal", 1},
                        {50.3, 50.6, "Digital", 1},
                        {88, 108, "Broadcast FM", 2},
                        {108, 118, "Air navigation", 3},
                        {118, 136.975, "Air voice / data", 3},
                        {144, 144.1, "CW", 0},
                        {144.1, 144.275, "Weak signal", 1},
                        {144.38, 144.4, "APRS", 1},
                        {144.6, 145.2, "Repeater inputs", 0},
                        {145.2, 145.5, "Repeater outputs", 0},
                        {145.8, 146, "Satellite", 3},
                        {146.01, 146.4, "Repeater inputs", 0},
                        {146.4, 146.6, "Simplex", 1},
                        {146.61, 146.97, "Repeater outputs", 0},
                        {147, 147.39, "Repeater outputs", 0},
                        {147.42, 147.57, "Simplex", 1},
                        {147.6, 147.99, "Repeater inputs", 0},
                        {156, 157.45, "Marine VHF", 2},
                        {161.9625, 161.9875, "AIS 1", 3},
                        {162.0125, 162.0375, "AIS 2", 3},
                        {162.3875, 162.5625, "NOAA weather", 2},
                        {432, 432.3, "Weak signal", 1},
                        {435, 438, "Satellite", 3},
                        {442, 445, "Local repeater outputs", 0},
                        {445, 447, "Simplex / shared", 1},
                        {447, 450, "Local repeater inputs", 0},
                        {977, 979, "UAT", 3},
                        {1089, 1091, "ADS-B", 3}};
using W = ImGui::WaterFall;
struct Panel : ModuleManager::Instance {
  string name;
  bool on = true, peaks = true, clock = true, utc = false, bands = true;
  int gap = 5, threshold = 13, maxPeaks = 6;
  vector<Peak> items;
  EventHandler<W::FFTRedrawArgs> fft;
  EventHandler<W::WaterfallDrawArgs> wf;
  Panel(string n) : name(n) {
    gui::menu.registerEntry(
        n, [](void *p) { static_cast<Panel *>(p)->menu(); }, this, this);
    fft = {
        [](W::FFTRedrawArgs a, void *p) { static_cast<Panel *>(p)->plot(a); },
        this};
    wf = {[](W::WaterfallDrawArgs a, void *p) {
            static_cast<Panel *>(p)->times(a);
          },
          this};
    gui::waterfall.onFFTRedraw.bindHandler(&fft);
    gui::waterfall.afterWaterfallDraw.bindHandler(&wf);
  }
  ~Panel() {
    gui::waterfall.onFFTRedraw.unbindHandler(&fft);
    gui::waterfall.afterWaterfallDraw.unbindHandler(&wf);
    gui::menu.removeEntry(name);
  }
  void postInit() override {}
  void enable() override { on = true; }
  void disable() override { on = false; }
  bool isEnabled() override { return on; }
  void menu() {
    if (!on)
      return;
    ImGui::Checkbox("Automatic peaks", &peaks);
    if (peaks) {
      ImGui::SliderInt("Threshold", &threshold, 5, 40, "%d dB");
      ImGui::SliderInt("Max peaks", &maxPeaks, 1, 12);
      for (auto &x : items)
        ImGui::Text("%.5f MHz  %.0f dB  ~%.1f kHz", x.hz / 1e6, x.db,
                    x.width / 1000);
    }
    ImGui::Checkbox("US band guide", &bands);
    ImGui::Checkbox("Waterfall times", &clock);
    if (clock) {
      ImGui::Checkbox("UTC", &utc);
      ImGui::SliderInt("Interval", &gap, 1, 60, "%d s");
    }
  }
  void plot(W::FFTRedrawArgs a) {
    if (!on || a.highFreq <= a.lowFreq)
      return;
    auto dl = a.window->DrawList;
    dl->PushClipRect(a.min, a.max, true);
    if (bands) {
      ImU32 colors[] = {IM_COL32(37, 119, 146, 210), IM_COL32(27, 123, 90, 220),
                        IM_COL32(147, 89, 27, 220), IM_COL32(97, 76, 168, 210)};
      for (auto g : guides) {
        float l = max(0., (g.a * 1e6 - a.lowFreq) * a.freqToPixelRatio) +
                  a.min.x,
              r = min(double(a.max.x),
                      a.min.x + (g.b * 1e6 - a.lowFreq) * a.freqToPixelRatio);
        if (r - l < 1)
          continue;
        float y = a.max.y - ImGui::GetTextLineHeight() - 4;
        dl->AddRectFilled({l, y}, {r - 1, a.max.y}, colors[g.group]);
        if (r - l > ImGui::CalcTextSize(g.text).x + 6)
          dl->AddText({l + 3, y + 1}, IM_COL32_WHITE, g.text);
      }
    }
    if (peaks) {
      int n = 0;
      auto f = gui::waterfall.acquireLatestFFT(n);
      if (f) {
        vector<float> copy(f, f + n);
        gui::waterfall.releaseLatestFFT();
        items = detect(move(copy), a.lowFreq, a.pixelToFreqRatio, threshold,
                       maxPeaks);
      }
      auto hi = gui::waterfall.getFFTMax(), lo = gui::waterfall.getFFTMin();
      vector<pair<float, float>> used;
      for (auto &x : items) {
        float px = a.min.x + (x.hz - a.lowFreq) * a.freqToPixelRatio;
        float y =
            a.min.y + (hi - x.db) * (a.max.y - a.min.y) / max(1.f, hi - lo);
        char text[60];
        snprintf(text, sizeof text, "%.5f  %.0f dB", x.hz / 1e6, x.db);
        float w = ImGui::CalcTextSize(text).x + 8,
              h = ImGui::GetTextLineHeight() + 4,
              left = max(a.min.x, min(px - w / 2, a.max.x - w));
        float top = max(a.min.y + 22, y - h - 9);
        dl->AddCircleFilled({px, y}, 3, IM_COL32(255, 207, 89, 255));
        bool overlap = false;
        for (auto u : used)
          if (abs(u.first - left) < w && abs(u.second - top) < h)
            overlap = true;
        if (!overlap) {
          dl->AddRectFilled({left, top}, {left + w, top + h},
                            IM_COL32(10, 19, 32, 230), 3);
          dl->AddText({left + 4, top + 2}, IM_COL32(255, 215, 125, 255), text);
          used.emplace_back(left, top);
        }
      }
    }
    dl->PopClipRect();
  }
  long long now = 0;
  void times(W::WaterfallDrawArgs a) {
    if (!on || !clock)
      return;
    auto &iq = sigpath::iqFrontEnd;
    if (gui::mainWindow.isPlaying())
      now = iq.getCurrentStreamTime();
    double rate = iq.getFFTRate();
    if (!now || !(rate >= 1))
      return;
    auto dl = a.window->DrawList;
    dl->PushClipRect(a.wfMin, a.wfMax, true);
    float last = -1000;
    for (long long t = now / 1000 / gap * gap; t > 0; t -= gap) {
      float y = a.wfMin.y + (now - 1000 * t) * rate / 1000;
      if (y > a.wfMax.y)
        break;
      if (y - last < 19)
        continue;
      last = y;
      time_t v = t;
      tm z;
      if (utc)
        gmtime_r(&v, &z);
      else
        localtime_r(&v, &z);
      char b[24];
      strftime(b, 24, utc ? "%H:%M:%SZ" : "%H:%M:%S", &z);
      dl->AddLine({a.wfMin.x, y}, {a.wfMax.x, y}, IM_COL32(245, 250, 255, 76));
      dl->AddRectFilled({a.wfMin.x, y},
                        {a.wfMin.x + ImGui::CalcTextSize(b).x + 9,
                         y + ImGui::GetTextLineHeight() + 2},
                        IM_COL32(4, 15, 30, 200));
      dl->AddText({a.wfMin.x + 4, y + 1}, IM_COL32_WHITE, b);
    }
    dl->PopClipRect();
  }
};
MOD_EXPORT void _INIT_() {}
MOD_EXPORT ModuleManager::Instance *_CREATE_INSTANCE_(string n) {
  return new Panel(n);
}
MOD_EXPORT void _DELETE_INSTANCE_(ModuleManager::Instance *p) { delete p; }
MOD_EXPORT void _END_() {}
