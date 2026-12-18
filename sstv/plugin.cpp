#define MODULE_ID "sstv_rx"
#define DESCRIPTION                                                            \
  "Analog SSTV • Martin M1 • Use USB or FM audio. Start before the first " \
  "line sync."
#define AUDIO
#include "../shared/raster.hpp"
struct Decoder : Raster {
  Decoder() : Raster(320, 256) {}
  vector<float> buf;
  int wait = 0;
  void feed(float v) {
    if (row >= 256)
      return;
    buf.push_back(v);
    if (buf.size() < 5380)
      return;
    int pos = -1;
    for (int i = 0; i <= int(buf.size()) - 5360; i += 2) {
      if (energy(buf.data() + i, 54, 1200) > 1e-9 &&
          energy(buf.data() + i, 54, 1200) >
              4 * energy(buf.data() + i, 54, 1500) &&
          energy(buf.data() + i + 61, 40, 1200) <
              .55 * energy(buf.data() + i, 54, 1200)) {
        pos = i;
        break;
      }
    }
    if (pos < 0) {
      buf.erase(buf.begin(), buf.begin() + size_t(20));
      wait++;
      return;
    }
    for (int j = 0; j < 3; j++)
      for (int x = 0; x < 320; x++) {
        double center = 12 * (4.862 + .572 + j * 147.004 + (x + .5) * .4576);
        int index = pos + int(round(center)) - 3;
        double hz = toneHz(&buf[index], 6);
        pixel(x, (j + 1) % 3, int(round((hz - 1500) * 255 / 800)));
      }
    ++row;
    dirty = true;
    status = "Martin M1    " + to_string(row) + " / 256 lines";
    buf.erase(buf.begin(), buf.begin() + pos + 5342);
  }
  void ui();
};
#ifndef TEST
#include "../shared/module.hpp"
void Decoder::ui() { show("Martin-M1", 256); }
#endif
