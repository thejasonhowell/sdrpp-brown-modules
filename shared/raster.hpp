#pragma once
#include "common.hpp"
#ifndef TEST
#include <OpenGL/gl3.h>
#include <gui/gui.h>
#include <core.h>
#endif
struct Raster : Output {
  int width, height, row = 0;
  vector<unsigned char> pixels;
  bool dirty = true;
  string saved;
  Raster(int w, int h) : width(w), height(h), pixels(w * h * 3, 18) {}
  void pixel(int x, int c, int v) {
    if (row < height && x >= 0 && x < width)
      pixels[(row * width + x) * 3 + c] = clamp(v, 0, 255);
  }
  void save(const string &path) {
    ofstream file(path, ios::binary);
    int h = max(1, row), size = width * h * 3;
    auto write = [&](int v, int n) {
      while (n--) {
        file.put(v & 255);
        v >>= 8;
      }
    };
    file << "BM";
    write(54 + size, 4);
    write(0, 4);
    write(54, 4);
    write(40, 4);
    write(width, 4);
    write(h, 4);
    write(1, 2);
    write(24, 2);
    write(0, 4);
    write(size, 4);
    for (int i = 0; i < 4; i++)
      write(0, 4);
    for (int y = h - 1; y >= 0; y--)
      for (int x = 0; x < width; x++)
        for (int c = 2; c >= 0; c--)
          file.put(pixels[(y * width + x) * 3 + c]);
    file.close();
    saved = file ? path : "Save failed";
  }
#ifndef TEST
  GLuint texture = 0;
  ~Raster() {
    if (texture)
      glDeleteTextures(1, &texture);
  }
  void show(const string &kind, int view) {
    if (row && ImGui::Button("Save BMP")) {
      auto path =
#ifdef SDRPP_STANDARD
          filesystem::path(core::args["root"].s()) /
#else
          filesystem::path(core::getRoot()) /
#endif
          (kind + "-" +
           to_string(chrono::system_clock::now().time_since_epoch().count()) +
           ".bmp");
      save(path.string());
    }
    if (saved.size())
      ImGui::TextWrapped("%s", saved.c_str());
    if (!texture)
      glGenTextures(1, &texture);
    if (dirty) {
      GLint prev;
      glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev);
      glBindTexture(GL_TEXTURE_2D, texture);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB,
                   GL_UNSIGNED_BYTE, pixels.data());
      glBindTexture(GL_TEXTURE_2D, prev);
      dirty = false;
    }
    float w = max(10.f, ImGui::GetContentRegionAvail().x);
    ImGui::Image((ImTextureID)(intptr_t)texture, {w, w * view / width}, {0, 0},
                 {1, float(view) / height});
  }
#endif
};
// Estimate a single sinusoid from adjacent samples using a least-squares
// recurrence.
inline double toneHz(const float *x, int n) {
  double a = 0, b = 0;
  for (int j = 1; j < n - 1; j++) {
    a += x[j] * (x[j + 1] + x[j - 1]);
    b += 2 * x[j] * x[j];
  }
  return b < 1e-10 ? 0 : acos(clamp(a / b, -1., 1.)) * 12000 / (2 * M_PI);
}
