#include "activity.hpp"
#include "../shared/mapfeed.hpp"
#include <dlfcn.h>
#include <dsp/sink/handler_sink.h>
#include <gui/gui.h>
#include <signal_path/signal_path.h>
#ifndef SIGNAL_MODULE_ID
#define SIGNAL_MODULE_ID "signal_decoder"
#endif
SDRPP_MOD_INFO{SIGNAL_MODULE_ID,
               "Local FM and digital signaling monitor",
               "SDR++ Brown Modules",
               1,
               1,
               0,
               1};
using namespace signaldecoder;
class Monitor : public ModuleManager::Instance {
  friend int main();
  string name;
  bool enabled = true;
  dsp::channel::RxVFO *channel = nullptr;
  unique_ptr<dsp::sink::Handler<dsp::complex_t>> sink;
  EventHandler<ImGui::WaterFall::FFTRedrawArgs> redraw;
  mutex m;
  Detector d;
  static string folder() {
    Dl_info info{};
    if (!dladdr((void *)&folder, &info))
      return "";
    return filesystem::absolute(info.dli_fname).parent_path().string();
  }
  Activity activity{folder()};
  char query[96] = {};
  bool confirm = false;
  void drain() {
    deque<Hit> pending;
    {
      lock_guard<mutex> lock(m);
      pending.swap(d.hits);
    }
    for (auto h : pending)
      activity.accept(h, frequency);
  }
  void panel() {
    if (!activity.latest.empty())
      ImGui::TextWrapped("%s", activity.latest.c_str());
    else {
      auto site = route(frequency);
      if (!site.empty() && channel)
        ImGui::TextColored({.4f, .9f, .8f, 1}, "%s", site.c_str());
      ImGui::TextDisabled("DMR  Waiting for header or end");
    }
    if (!activity.warning.empty())
      ImGui::TextWrapped("%s", activity.warning.c_str());
    if (ImGui::TreeNode("DMR history")) {
      if (ImGui::Checkbox("Save DMR events locally", &activity.record))
        activity.toggle();
      ImGui::TextDisabled("Last 10,000 events / 100 matches");
      ImGui::SetNextItemWidth(-1);
      if (ImGui::InputTextWithHint("##search", "Call, ID, TG, site, date...",
                                   query, sizeof query))
        activity.dirty = true;
      if (ImGui::Button(confirm ? "Confirm erase" : "Erase history")) {
        if (confirm) {
          activity.erase();
          confirm = false;
        } else
          confirm = true;
      }
      if (confirm) {
        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
          confirm = false;
      }
      if (activity.dirty)
        activity.search(query);
      ImGui::BeginChild("##events", ImVec2(0, 260), true);
      for (auto &line : activity.results) {
        ImGui::TextWrapped("%s", line.c_str());
        ImGui::Separator();
      }
      ImGui::EndChild();
      ImGui::TreePop();
    }
  }

  dsp::complex_t previous = {};
  double offset = 0, frequency = 0;
  int radius = 50;
  bool local = false;
  static void audio(dsp::complex_t *p, int count, void *ctx) {
    auto &a = *static_cast<Monitor *>(ctx);
    lock_guard<mutex> lock(a.m);
    for (int i = 0; i < count; i++) {
      auto z = p[i], q = a.previous;
      a.previous = z;
      double x = atan2(z.im * q.re - z.re * q.im, z.re * q.re + z.im * q.im) *
                 24000 / (2 * M_PI);
      a.d.feed(isfinite(x) ? x : 0);
    }
  }
  void reset(bool retain) {
    drain();
    activity.reset();
    lock_guard<mutex> lock(m);
    Detector fresh;
    if (retain) {
      fresh.points.swap(d.points);
      fresh.log.swap(d.log);
    }
    d = move(fresh);
    previous = {};
  }
  void track() {
    if (!channel)
      return;
    double o = sigpath::vfoManager.getOffset("Radio"),
           f = gui::waterfall.getCenterFrequency() + o;
    drain();
    if (o != offset) {
      offset = o;
      channel->setOffset(o);
    }
    if (abs(f - frequency) > 1) {
      reset(true);
      frequency = f;
    }
  }
  void start() {
    if (channel || !enabled)
      return;
    offset = sigpath::vfoManager.getOffset("Radio");
    frequency = gui::waterfall.getCenterFrequency() + offset;
    channel =
        sigpath::iqFrontEnd.addVFO("SignalDecodeIQ", 24000, 15000, offset);
    if (!channel)
      return;
    reset(true);
    sink = make_unique<dsp::sink::Handler<dsp::complex_t>>(&channel->out, audio,
                                                           this);
    sink->start();
  }
  void stop() {
    if (!channel)
      return;
    sink->stop();
    drain();
    sink.reset();
    sigpath::iqFrontEnd.removeVFO("SignalDecodeIQ");
    channel = nullptr;
  }
  void plot() {
    ImGui::SliderInt("Miles##aprs", &radius, 10, 250);
    auto dl = ImGui::GetWindowDrawList();
    auto pos = ImGui::GetCursorScreenPos();
    float size = ImGui::GetContentRegionAvail().x;
    if (size < 40)
      return;
    ImGui::InvisibleButton("##plot", ImVec2(size, size));
    bool hover = ImGui::IsItemHovered();
    auto mouse = ImGui::GetMousePos();
    string tip;
    ImVec2 mid(pos.x + size / 2, pos.y + size / 2),
        end(pos.x + size, pos.y + size);
    dl->PushClipRect(pos, end, true);
    dl->AddRectFilled(pos, end, IM_COL32(9, 23, 38, 255));
    auto grid = IM_COL32(47, 76, 93, 255);
    for (int i = 1; i <= 4; i++) {
      dl->AddCircle(mid, i * size / 8, grid, 64);
    }
    dl->AddLine({pos.x, mid.y}, {end.x, mid.y}, grid);
    dl->AddLine({mid.x, pos.y}, {mid.x, end.y}, grid);
    auto point = [&](string id, Location a, bool station) {
      float x = mid.x + (a.lon + 89.59) * 52.35 * size / (2 * radius),
            y = mid.y - (a.lat - 40.693) * 69.1 * size / (2 * radius);
      auto color =
          station ? IM_COL32(102, 255, 187, 255) : IM_COL32(147, 171, 193, 255);
      dl->AddCircleFilled({x, y}, station ? 4 : 2, color);
      dl->AddText({x + 4, y - (station ? 17 : 0)}, color, id.c_str());
      if (hover && hypot(mouse.x - x, mouse.y - y) < 10)
        tip = id + " " + to_string(a.lat) + ", " + to_string(a.lon);
    };
    point("Peoria", {40.693, -89.59}, false);
    point("Pekin", {40.57, -89.65}, false);
    point("Bloomington", {40.48, -88.99}, false);
    point("Canton", {40.56, -90.04}, false);
    point("Chillicothe", {40.92, -89.49}, false);
    for (auto &entry : d.points)
      point(entry.first, entry.second, true);
    dl->AddText({pos.x + 5, pos.y + 4}, IM_COL32_WHITE, "N ^");
    dl->PopClipRect();
    if (!tip.empty())
      ImGui::SetTooltip("%s", tip.c_str());
    ImGui::Text("%zu stations  |  Peoria center", d.points.size());
    for (auto &e : d.points)
      ImGui::Text("%s  %.4f %.4f", e.first.c_str(), e.second.lat, e.second.lon);
  }
  void draw() {
    if (!enabled)
      return;
    if (ImGui::Button(channel ? "Stop decoding" : "Start decoding")) {
      if (channel)
        stop();
      else
        start();
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear"))
      reset(false);
    if (channel) {
      track();
      ImGui::TextColored({.3f, .9f, .8f, 1}, "Radio   %.5f MHz",
                         frequency / 1e6);
    } else
      ImGui::TextWrapped(
          "Tune Radio to a narrow FM or DMR channel, then start decoding.");
    panel();
    lock_guard<mutex> lock(m);
    ImGui::Text("CTCSS  %s    DCS  %s", d.tone.empty() ? "--" : d.tone.c_str(),
                d.dcs.empty() ? "--" : d.dcs.c_str());
    ImGui::TextWrapped("DTMF  %s", d.digits.empty() ? "--" : d.digits.c_str());
    ImGui::TextWrapped("%s", d.mdc.empty() ? "MDC1200  --" : d.mdc.c_str());
    bool match = false;
    for (int i = 12; i + 6 <= int(d.same.size()) && d.same[i - 1] == '-';
         i += 7) {
      string c = d.same.substr(i + 1, 5);
      if (c == "17143" || c == "17179" || c == "17203" || c == "17000" ||
          c == "00000")
        match = true;
    }
    if (!d.same.empty() && (!local || match))
      ImGui::TextColored({1, .75f, .3f, 1}, "Last SAME: %s",
                         d.same.substr(9, 3).c_str());
    if (ImGui::TreeNode("NOAA SAME  /  162.475")) {
      ImGui::Checkbox("Peoria, Tazewell, Woodford only", &local);
      if (!d.same.empty() && (!local || match)) {
        ImGui::TextColored({1, .75f, .3f, 1}, "Last event: %s",
                           d.same.substr(9, 3).c_str());
        ImGui::TextWrapped("%s", d.same.c_str());
      } else
        ImGui::TextWrapped("Waiting for two matching headers.");
      ImGui::TextWrapped(
          "Experimental. Use an official alert source for warnings.");
      ImGui::TreePop();
    }
    if (ImGui::TreeNode("APRS map  /  144.390")) {
      ImGui::TextWrapped("%s", d.packet.empty() ? "Waiting for AX.25 packets"
                                                : d.packet.c_str());
      plot();
      ImGui::TreePop();
    }
    if (ImGui::TreeNode("Recent activity")) {
      for (auto &s : d.log)
        if (!local || s.find("SAME ") == string::npos)
          ImGui::TextWrapped("%s", s.c_str());
      ImGui::TreePop();
    }
  }

public:
#ifdef BROWN_MAP
  BrownFeed mapFeed = [this](auto &out) {
    unique_lock<mutex> g(m, try_to_lock);
    if (!g) return;
    for (auto &[id,p] : d.points)
      out.push_back({"APRS", id, p.info, p.lat,p.lon,144.39,p.seen});
  };
  void *getInterface(const char *key) override {
    return !strcmp(key,"RadioMap/1") ? &mapFeed : nullptr;
  }
#endif
  Monitor(string n) : name(n == "Peoria Decoder" ? "Signal Decoder" : n) {
    if (name != n) {
      for (auto &entry : gui::menu.order)
        if (entry.name == n) entry.name = name;
    }
    gui::menu.registerEntry(
        name, [](void *p) { static_cast<Monitor *>(p)->draw(); }, this, this);
    redraw.ctx = this;
    redraw.handler = [](ImGui::WaterFall::FFTRedrawArgs, void *p) {
      static_cast<Monitor *>(p)->track();
    };
    gui::waterfall.onFFTRedraw.bindHandler(&redraw);
  }
  ~Monitor() {
    gui::waterfall.onFFTRedraw.unbindHandler(&redraw);
    stop();
    gui::menu.removeEntry(name);
  }
  void postInit() override {}
  bool isEnabled() override { return enabled; }
  void enable() override { enabled = true; }
  void disable() override {
    stop();
    enabled = false;
  }
};
MOD_EXPORT void _INIT_() {}
MOD_EXPORT ModuleManager::Instance *_CREATE_INSTANCE_(string n) {
  return new Monitor(n);
}
MOD_EXPORT void _DELETE_INSTANCE_(ModuleManager::Instance *p) { delete p; }
MOD_EXPORT void _END_() {}
