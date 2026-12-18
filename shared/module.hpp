#pragma once
#include <atomic>
#include "mapfeed.hpp"
#include <dsp/sink/handler_sink.h>
#include <gui/gui.h>
#include <signal_path/signal_path.h>
SDRPP_MOD_INFO{MODULE_ID, DESCRIPTION, "SDR++ Brown Modules", 1, 0, 0, 1};
struct Receiver : ModuleManager::Instance {
  string name, error;
  bool enabled = true, running = false;
  mutex lock;
  unique_ptr<Decoder> decoder = make_unique<Decoder>();
  double hz = 0, offset = 0;
  EventHandler<ImGui::WaterFall::FFTRedrawArgs> redraw;
#ifdef AUDIO
  using Sample = dsp::stereo_t;
  EventHandler<string> removal;
  int sr = 0, phase = 0, used = 0;
  float sum = 0;
#else
  using Sample = dsp::complex_t;
  dsp::channel::RxVFO *channel = nullptr;
  Sample prev = {};
#endif
  dsp::stream<Sample> *stream = nullptr;
  unique_ptr<dsp::sink::Handler<Sample>> sink;
  static void receive(Sample *buf, int n, void *ctx) {
    auto &r = *(Receiver *)ctx;
    lock_guard<mutex> guard(r.lock);
    for (int i = 0; i < n; i++) {
      auto z = buf[i];
#ifdef AUDIO
      r.sum += (z.l + z.r) * .5f;
      r.used++;
      r.phase += 12000;
      if (r.phase >= r.sr) {
        r.phase -= r.sr;
        r.decoder->feed(r.sum / r.used);
        r.used = 0;
        r.sum = 0;
      }
#elif defined(COMPLEX_INPUT)
      r.decoder->feed({z.re, z.im});
#elif defined(POWER)
      r.decoder->feed(z.re * z.re + z.im * z.im);
#elif defined(AMPLITUDE)
      r.decoder->feed(hypotf(z.re, z.im));
#else
      auto a = r.prev;
      r.prev = z;
      r.decoder->feed(
          atan2f(z.im * a.re - z.re * a.im, z.re * a.re + z.im * a.im));
#endif
    }
  }
  void tune() {
    if (!running)
      return;
    double o = sigpath::vfoManager.getOffset("Radio"),
           f = gui::waterfall.getCenterFrequency() + o;
#ifdef AUDIO
    if (int(sigpath::sinkManager.getStreamSampleRate("Radio")) != sr) {
      stop();
      error = "Audio rate changed. Restart decoder.";
      return;
    }
#else
    if (o != offset) {
      channel->setOffset(o);
      offset = o;
    }
#endif
#ifdef HD_PANEL
    if (hz != 0 && abs(hz-f)>1000) {
      lock_guard<mutex> guard(lock);
      decoder->retune();
    }
    decoder->route();
#endif
    hz = f;
  }
  void start() {
    error.clear();
    if (running || !enabled)
      return;
    if (!sigpath::vfoManager.vfoExists("Radio")) {
      error = "Enable the Radio VFO first.";
      return;
    }
    offset = sigpath::vfoManager.getOffset("Radio");
#ifdef AUDIO
    sr = sigpath::sinkManager.getStreamSampleRate("Radio");
    if (sr < 12000 || sr > 384000) {
      error = "Select a Radio output rate of 12 kHz or higher.";
      return;
    }
    phase = used = 0;
    sum = 0;
    stream = sigpath::sinkManager.bindStream("Radio");
#else
    if (sigpath::iqFrontEnd.getEffectiveSamplerate() < MIN_RATE) {
      error = "Increase source sample rate or reduce decimation.";
      return;
    }
    channel = sigpath::iqFrontEnd.addVFO(MODULE_ID, IQ_RATE, IQ_BW, offset);
    if (channel)
      stream = &channel->out;
    prev = {};
#endif
    if (!stream) {
      error = "Could not open receiver stream.";
      return;
    }
    hz = 0;
    decoder = make_unique<Decoder>();
    sink = make_unique<dsp::sink::Handler<Sample>>(stream, receive, this);
    sink->start();
    running = true;
    tune();
  }
  void stop() {
    if (!running)
      return;
    running = false;
    sink->stop();
    sink.reset();
#ifdef HD_PANEL
    decoder->silence();
#endif
#ifdef AUDIO
    sigpath::sinkManager.unbindStream("Radio", stream);
#else
    sigpath::iqFrontEnd.removeVFO(MODULE_ID);
    channel = nullptr;
#endif
    stream = nullptr;
#ifdef BATCH_CAPTURE
    decoder->block.clear();
#endif
  }
  void draw() {
    if (!enabled)
      return;
    ImGui::PushID(this);
    ImGui::TextWrapped("%s", DESCRIPTION);
    if (ImGui::Button(running ? "Stop" : "Start")) {
      if (running)
        stop();
      else
        start();
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset")) {
      lock_guard<mutex> guard(lock);
      decoder = make_unique<Decoder>();
    }
    if (!error.empty())
      ImGui::TextWrapped("%s", error.c_str());
    if (running)
      ImGui::TextColored({.3f, .9f, .8f, 1}, "Radio  %.5f MHz", hz / 1e6);
#ifdef HD_PANEL
    decoder->panel(running);
#else
    unique_lock<mutex> guard(lock, try_to_lock);
    if (guard.owns_lock()) {
      ImGui::TextWrapped("%s", decoder->status.c_str());
      decoder->ui();
      if (!decoder->lines.empty()) {
        ImGui::BeginChild("Log", {0, 175}, true);
        for (auto &s : decoder->lines)
          ImGui::TextWrapped("%s", s.c_str());
        ImGui::EndChild();
      }
    }
#endif
    ImGui::PopID();
  }
  Receiver(string n) : name(n) {
    gui::menu.registerEntry(
        n, [](void *p) { ((Receiver *)p)->draw(); }, this, this);
    redraw = {[](ImGui::WaterFall::FFTRedrawArgs, void *p) {
                ((Receiver *)p)->tune();
              },
              this};
    gui::waterfall.onFFTRedraw.bindHandler(&redraw);
#ifdef AUDIO
    removal = {[](string s, void *p) {
                 if (s == "Radio")
                   ((Receiver *)p)->stop();
               },
               this};
    sigpath::sinkManager.onStreamUnregister.bindHandler(&removal);
#endif
  }
#if defined(BROWN_MAP) && defined(MAP_LAYER)
  BrownFeed mapFeed = [this](auto &out) {
    unique_lock<mutex> g(lock,try_to_lock);
    if (!g) return;
    for (auto &[id,t] : decoder->targets) {
      if(!t.last) continue;
      string s=t.name;
      if(!t.destination.empty()) s+=" to "+t.destination;
      if(t.alt!=-1) s+=" "+to_string(t.alt)+" ft";
      if(t.speed>=0) s+=" "+to_string(int(t.speed))+" kt";
      if(t.course>=0) s+=" "+to_string(int(t.course))+" deg COG";
      out.push_back({MAP_LAYER,id,s,t.lat,t.lon,MAP_FREQ,t.last});
    }
  };
  void *getInterface(const char *key) override {
    return !strcmp(key,"RadioMap/1") ? &mapFeed : nullptr;
  }
#endif
#ifdef WSPR
  BrownFeed mapFeed = [this](auto &out) {
    unique_lock<mutex> g(lock,try_to_lock);
    if(!g)return;
    decoder->poll();
    for(auto &e:decoder->heard)out.push_back(e.second);
  };
  void *getInterface(const char *key) override {
    return !strcmp(key,"RadioMap/1") ? &mapFeed : nullptr;
  }
#endif
#ifdef HD_PANEL
  BroadcastLink broadcast{
    [this](){return running?decoder->report(hz):BroadcastReport{};},
    [this](int p){
      if(p<0||p>8)return;
      if(!running&&p)start();
      if(running){
        lock_guard<mutex> guard(decoder->state);
        decoder->select(max(1,p),p!=0);
      }
    }};
  void *getInterface(const char *key) override {
    return !strcmp(key,"Broadcast/1")?&broadcast:nullptr;
  }
#endif
  ~Receiver() {
    stop();
    gui::waterfall.onFFTRedraw.unbindHandler(&redraw);
    gui::menu.removeEntry(name);
#ifdef AUDIO
    sigpath::sinkManager.onStreamUnregister.unbindHandler(&removal);
#endif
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
  return new Receiver(n);
}
MOD_EXPORT void _DELETE_INSTANCE_(ModuleManager::Instance *p) { delete p; }
MOD_EXPORT void _END_() {}
