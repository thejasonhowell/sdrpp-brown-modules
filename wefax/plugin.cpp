#define Decoder wefax_rx_Decoder
#define Receiver wefax_rx_Receiver
#define MODULE_ID "wefax_rx"
#define DESCRIPTION                                                            \
  "Radiofax • Tune USB for 1500 Hz black and 2300 Hz white. Start during "   \
  "phasing or align manually."
#define AUDIO
#include "../shared/raster.hpp"
struct Decoder : Raster {
  Decoder() : Raster(960, 2400) {}
  int speed = 120, offset = 0, previous = -1, hits = 0;
  bool automatic = true, locked = false, invert = false;
  vector<float> line;
  void feed(float a) {
    if (row >= height)
      return;
    line.push_back(a);
    int length = 720000 / speed;
    if (line.size() < length)
      return;
    int data[960], white = 0;
    for (int i = 0; i < width; i++) {
      int j = clamp(int((i + .5) * length / width) - 4, 0, length - 8);
      double f = toneHz(line.data() + j, 8);
      int value = clamp(int((f - 1500) * 255 / 800), 0, 255);
      data[i] = invert ? 255 - value : value;
      if (data[i] > 180)
        white++;
    }
    line.clear();
    if (automatic && !locked && white >= 22 && white <= 80) {
      int best = 0, at = 0;
      for (int i = 0; i < width; i++) {
        int score = 0;
        for (int j = -24; j < 24; j++)
          score += data[(i + j + width) % width] > 180;
        if (score > best) {
          best = score;
          at = i;
        }
      }
      if (best > 29) {
        if (previous >= 0 && abs(remainder(double(at - previous), 960.)) < 12)
          hits++;
        else
          hits = 1;
        previous = at;
        if (hits >= 3) {
          offset = at;
          locked = true;
          row = 0;
          fill(pixels.begin(), pixels.end(), 18);
          event("Phasing detected");
        }
      }
    } else
      hits = 0;
    for (int i = 0; i < width; i++)
      for (int c = 0; c < 3; c++)
        pixel(i, c, data[(i + offset) % width]);
    row++;
    dirty = true;
    status = string(locked ? "Phased" : "Free running") + "   " +
             to_string(row) + " lines";
  }
  void shift(int next) {
    for (int i = 0; i < row; i++) {
      auto p = pixels.begin() + i * width * 3;
      rotate(p, p + ((next - offset + width) % width) * 3, p + width * 3);
    }
    offset = next;
    automatic = false;
    locked = false;
    dirty = true;
  }
  void ui();
};
#ifndef TEST
#include "../shared/module.hpp"
void Decoder::ui() {
  ImGui::RadioButton("120 LPM", &speed, 120);
  ImGui::SameLine();
  ImGui::RadioButton("60 LPM", &speed, 60);
  ImGui::Checkbox("Auto phase", &automatic);
  ImGui::SameLine();
  ImGui::Checkbox("Invert", &invert);
  int x = offset;
  if (ImGui::SliderInt("Align", &x, 0, 959))
    shift(x);
  show("WEFAX", max(240, row));
}
#endif
