#include "plugin.cpp"
#include <gui/brown/small_waterfall.h>
#include <OpenGL/OpenGL.h>
#include <unistd.h>
int main() {
  alarm(18);
  // Brown deletes global waterfall textures at exit, so keep GL current.
  CGLPixelFormatAttribute attrs[] = {kCGLPFAAllowOfflineRenderers,
                                     (CGLPixelFormatAttribute)0};
  CGLPixelFormatObj pf;
  GLint count;
  CGLContextObj ctx;
  assert(!CGLChoosePixelFormat(attrs, &pf, &count) && count);
  assert(!CGLCreateContext(pf, nullptr, &ctx));
  CGLReleasePixelFormat(pf);
  assert(!CGLSetCurrentContext(ctx));
  gui::waterfall.init();
  gui::mainWindow.audioWaterfall->init();
  void *lib = dlopen("./signal_decoder.dylib", RTLD_NOW | RTLD_LOCAL);
  if (!lib)
    fprintf(stderr, "%s", dlerror());
  assert(lib && dlsym(lib, "_CREATE_INSTANCE_"));
  static float bins[2048];
  auto &iq = sigpath::iqFrontEnd;
  auto in = new dsp::stream<dsp::complex_t>;
  iq.init(
      in, 240000, false, 1, false, 1024, 20, IQFrontEnd::BLACKMAN,
      [](void *) -> float * { return bins; }, [](void *) {}, nullptr);
  iq.start();
  {
    Monitor a("Test Decoder");
    a.start();
    double phase = 0;
    for (int i = 0; i < 90; i++) {
      for (int j = 0; j < 2400; j++) {
        phase +=
            2 * M_PI * 500 * sin(2 * M_PI * (2400 * i + j) / 2400) / 240000;
        in->writeBuf[j] = {(float)cos(phase), (float)sin(phase)};
      }
      in->swap(2400);
    }
    usleep(120000);
    {
      lock_guard<mutex> lock(a.m);
      fprintf(stderr, "samples %lld CTCSS %s\n", a.d.n, a.d.tone.c_str());
      assert(a.d.tone == "100.0 Hz");
    }
    ImGui::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {1024, 800};
    unsigned char *pixels;
    int w, h;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
    ImGui::NewFrame();
    ImGui::Begin("test");
    a.draw();
    a.plot();
    ImGui::End();
    ImGui::Render();
    ImGui::DestroyContext();
    a.stop();
    a.start();
    a.stop();
  }
  iq.stop();
  fprintf(stderr, "Host integration OK\n");
  // The standalone core starts background workers normally owned by the application.
  // Plugin and IQ teardown completed above. Avoid global core finalization here.
  _Exit(0);
}
