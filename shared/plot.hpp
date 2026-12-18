#pragma once
#include "common.hpp"
#ifndef TEST
#include <gui/gui.h>
#endif
struct Target {
  string name, destination;
  double lat = 999, lon = 999;
  int alt = -1;
  double speed = -1, course = -1;
  time_t last = 0;
  deque<pair<double, double>> trail;
  void position(double a, double o) {
    if (abs(a) > 90 || abs(o) > 180)
      return;
    lat = a;
    lon = o;
    last = time(nullptr);
    trail.emplace_back(lat, lon);
    if (trail.size() > 32)
      trail.pop_front();
  }
};
struct Plot : Output {
  map<string, Target> targets;
  float center[2] = {40.693, -89.59};
  int range = 75;
  void report(string id) {
    auto &t = targets[id];
    char b[100];
    string msg = id + " " + t.name;
    if (t.lat != 999) {
      snprintf(b, 100, "  %.4f, %.4f", t.lat, t.lon);
      msg += b;
    }
    if (t.alt != -1)
      msg += "  " + to_string(t.alt) + " ft";
    if (t.speed >= 0) {
      snprintf(b, 100, "  %.1f kt", t.speed);
      msg += b;
    }
    if (t.course >= 0)
      msg += "  " + to_string(int(t.course)) + " deg";
    status = to_string(targets.size()) + " stations heard";
    if (lines.empty() || lines.front().substr(10) != msg)
      event(msg);
    if (targets.size() > 512)
      targets.erase(targets.begin());
  }
#ifndef TEST
  void ui() {
    ImGui::InputFloat2("Lat/lon", center, "%.4f");
    ImGui::SliderInt("Range NM", &range, 2, 300);
    auto d = ImGui::GetWindowDrawList();
    auto p = ImGui::GetCursorScreenPos();
    float w = max(20.f, ImGui::GetContentRegionAvail().x), r = w / 2;
    ImVec2 m{p.x + r, p.y + r}, end{p.x + w, p.y + w};
    ImGui::InvisibleButton("##scope", {w, w});
    d->PushClipRect(p, end, true);
    d->AddRectFilled(p, end, IM_COL32(6, 22, 36, 255));
    auto grid = IM_COL32(45, 85, 108, 255);
    for (int i = 1; i <= 4; i++)
      d->AddCircle(m, r * i / 4, grid, 64);
    d->AddLine({m.x, p.y}, {m.x, end.y}, grid);
    d->AddLine({p.x, m.y}, {end.x, m.y}, grid);
    d->AddText({m.x + 4, p.y + 2}, IM_COL32_WHITE, "N");
    auto coord = [&](double lat, double lon) {
      return ImVec2(m.x + remainder(lon - center[1], 360.) *
                              cos(center[0] * M_PI / 180) * 60 * r / range,
                    m.y - (lat - center[0]) * 60 * r / range);
    };
    for (auto &kv : targets) {
      auto &t = kv.second;
      if (t.lat == 999)
        continue;
      auto pos = coord(t.lat, t.lon);
      ImVec2 prev;
      bool first = true;
      for (auto q : t.trail) {
        auto v = coord(q.first, q.second);
        if (!first)
          d->AddLine(prev, v, IM_COL32(46, 154, 180, 190));
        first = false;
        prev = v;
      }
      auto col = time(nullptr) - t.last < 120 ? IM_COL32(112, 251, 193, 255)
                                              : IM_COL32(158, 170, 190, 255);
      d->AddCircleFilled(pos, 3, col);
      d->AddText({pos.x + 5, pos.y - 8}, col,
                 t.name.empty() ? kv.first.c_str() : t.name.c_str());
      if (ImGui::IsItemHovered() && hypot(pos.x - ImGui::GetMousePos().x,
                                          pos.y - ImGui::GetMousePos().y) < 9)
        ImGui::SetTooltip("%s  %.5f %.5f", kv.first.c_str(), t.lat, t.lon);
    }
    d->PopClipRect();
    ImGui::TextDisabled("North up / gray after 2 min");
  }
#endif
};
