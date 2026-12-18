#define Decoder cw_reader_Decoder
#define Receiver cw_reader_Receiver
#define MODULE_ID "cw_reader"
#define DESCRIPTION                                                            \
  "CW audio • Tune the tone to the selected pitch. Use a narrow filter."
#define AUDIO
#include "../shared/common.hpp"
struct Decoder : Output {
  int pitch = 700, wpm = 18;
  bool automatic = true, key = false;
  float x[60];
  int pos = 0, ticks = 0;
  double peak = .00001, unit = 13;
  string symbols, text;
  void letter() {
    if (symbols.empty())
      return;
    static const string table =
        " ETIANMSURWDKGOHVF?L?PJBXCYZQ??54?3???2???????16???????7???8?90";
    int n = 1;
    for (char c : symbols)
      n = 2 * n + (c == '-');
    text += n <= int(table.size()) ? table[n - 1] : '?';
    symbols.clear();
  }
  void feed(float v) {
    x[pos++] = v;
    if (pos < 60)
      return;
    pos = 0;
    double p = energy(x, 60, pitch), total = 0;
    for (auto a : x)
      total += a * a;
    peak = max(p, peak * .993);
    bool down = p > max(1e-9, peak * .1) && p > total / 60 * .9;
    if (!automatic)
      unit = 240. / wpm;
    if (down != key) {
      if (key && ticks >= 3) {
        bool dash = ticks >= unit * 2;
        symbols += dash ? '-' : '.';
        if (symbols.size() > 6)
          symbols.clear();
        if (automatic)
          unit = clamp(.8 * unit + .2 * ticks / (dash ? 3. : 1.), 5., 48.);
      }
      key = down;
      ticks = 0;
    }
    ++ticks;
    if (!key && ticks >= unit * 2)
      letter();
    if (!key && ticks >= unit * 5 && !text.empty() && text.back() != ' ')
      text += " ";
    if (text.size() > 600) {
      event(text.substr(0, 250));
      text.erase(0, 250);
    }
    status = to_string(int(round(240 / unit))) + " WPM   " + symbols;
  }
  void ui();
};
#ifndef TEST
#include "../shared/module.hpp"
void Decoder::ui() {
  ImGui::SliderInt("Pitch", &pitch, 300, 1200, "%d Hz");
  ImGui::Checkbox("Track speed", &automatic);
  ImGui::SliderInt("Initial WPM", &wpm, 5, 48);
  if (ImGui::Button("Set speed"))
    unit = 240. / wpm;
  ImGui::TextWrapped("%s", text.c_str());
}
#endif
