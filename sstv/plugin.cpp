#define Decoder sstv_rx_Decoder
#define Receiver sstv_rx_Receiver
#define MODULE_ID "sstv_rx"
#define DESCRIPTION                                                            \
  "Analog SSTV • Martin M1 • Use USB or FM audio. Start before the first "     \
  "line sync."
#define AUDIO
#include "../shared/raster.hpp"
struct Decoder : Raster {
  Decoder() : Raster(320, 256) {}
  vector<float> buf;

  void feed(float v) {
    if (row >= 256)
      return;
    buf.push_back(v);
    if (buf.size() < 5380)
      return;
    int pos = -1;
    for (int i = 0; i <= int(buf.size()) - 5360; i += 2) {
      // Compare coherent sync power against all audio in this window.
      double total = 0;
      for (int j = 0; j < 54; j++)
        total += buf[i + j] * buf[i + j];
      double sync = energy(buf.data() + i, 54, 1200);
      if (sync < 1e-9 || sync < 1.55 * total / 54)
        continue;
      if (sync > 4 * energy(buf.data() + i, 54, 1500) &&
          energy(buf.data() + i + 61, 40, 1200) < .55 * sync) {
        pos = i;
        break;
      }
    }
    if (pos < 0) {
      buf.erase(buf.begin(), buf.begin() + size_t(20));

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
