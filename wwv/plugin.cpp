#define Decoder wwv_rx_Decoder
#define Receiver wwv_rx_Receiver
#define MODULE_ID "wwv_rx"
#define DESCRIPTION                                                            \
  "WWV / WWVH • Center on an AM time station. Allow two minutes for a full " \
  "100 Hz code frame."
#define AMPLITUDE
#define IQ_RATE 12000
#define IQ_BW 8000
#define MIN_RATE 12000
#include "../shared/common.hpp"
struct Decoder : Output {
  float buf[240];
  int n = 0;
  double dc = 0, peak = 0;
  long long ticks = 0, rise = 0, prev = 0;
  bool high = false;
  array<int, 60> frame{};
  int idx = -1, previous = -1;
  string last;
  int digit(int i, int size) {
    int v = 0;
    for (int j = 0; j < size; j++)
      v += frame[i + j] << j;
    return v;
  }
  void decode() {
    for (int j : {4, 10, 20, 30, 35, 51})
      if (digit(j, 4) > 9)
        return;
    int minute = digit(10, 4) + 10 * digit(15, 3),
        hour = digit(20, 4) + 10 * digit(25, 2);
    int day = digit(30, 4) + 10 * digit(35, 4) + 100 * digit(40, 2),
        year = 2000 + digit(4, 4) + 10 * digit(51, 4);
    if (minute >= 60 || hour >= 24 || day < 1 || day > 365 + (year % 4 == 0))
      return;
    char s[72];
    snprintf(s, sizeof s, "%04d  Day %03d    %02d:%02d UTC", year, day, hour,
             minute);
    last = s;
    event(last);
  }
  void pulse(int len) {
    int symbol = abs(len - 8.5) <= 3    ? 0
                 : abs(len - 23.5) <= 3 ? 1
                 : abs(len - 38.5) <= 3 ? 2
                                        : -1;
    long long elapsed = rise - prev;
    prev = rise;
    if (previous == 2 && abs(elapsed - 100) <= 3)
      idx = 1;
    else if (idx >= 0 && abs(elapsed - 50) <= 3)
      idx++;
    else
      idx = -1;
    previous = symbol;
    if (idx < 1 || idx > 59 || symbol < 0 ||
        ((idx % 10 == 9) != (symbol == 2))) {
      idx = -1;
      status = "Searching for minute marker";
      return;
    }
    frame[idx] = symbol;
    status = "Frame second " + to_string(idx) + " / 59";
    if (idx == 59) {
      decode();
      idx = -1;
    }
  }
  void feed(float v) {
    dc += .001 * (v - dc);
    buf[n++] = v - dc;
    if (n < 240)
      return;
    n = 0;
    ticks++;
    double level = energy(buf, 240, 100);
    peak = max(level, .995 * peak);
    bool up = level > max(1e-14, peak * (high ? .14 : .30));
    if (up && !high)
      rise = ticks;
    if (!up && high)
      pulse(int(ticks - rise));
    high = up;
  }
  void ui();
};
#ifndef TEST
#include "../shared/module.hpp"
void Decoder::ui() {
  ImGui::Text("100 Hz  %s", high ? "ON" : "--");
  if (!last.empty())
    ImGui::TextWrapped("Last frame: %s", last.c_str());
  ImGui::TextWrapped(
      "UTC of the received minute. No system clock adjustments.");
}
#endif
