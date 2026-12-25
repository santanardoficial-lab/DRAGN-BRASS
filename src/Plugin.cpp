#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "BinaryData.h"
using namespace juce;
static String U(const char* s) { return String::fromUTF8(s); }

// Base de cada categoría: unison, ratio osc2, mezcla2, FM, ruido, A, D, S, R, reso, env filtro, glide, acorde, caída de tono
struct Cat { const char* name; int uni; float ratio, mix, fm, noise, a, d, s, r, reso, env, glide; int chord; float drop; };
static const Cat cats[] = {
 {"808",1,2,.05f,0,0,.001f,1.2f,.4f,.3f,.1f,.1f,0,0,24},
 {"Acordes",3,2,.2f,0,0,.02f,.8f,.6f,.6f,.2f,.2f,0,1,0},
 {"Bajo",1,.5f,.4f,0,0,.005f,.3f,.6f,.15f,.25f,.35f,0,0,0},
 {"Bells",1,3.5f,.1f,2.5f,0,.001f,2,0,1.8f,.05f,0,0,0,0},
 {"Brass",3,1.005f,.4f,0,0,.06f,.3f,.8f,.25f,.2f,.45f,0,0,0},
 {"Coros",5,2,.25f,0,.04f,.35f,.5f,.85f,1.2f,.45f,.05f,0,0,0},
 {"Cuerdas",5,2,.15f,0,.01f,.25f,.5f,.85f,.6f,.1f,.1f,0,0,0},
 {"Flautas",1,2,.12f,0,.08f,.08f,.2f,.85f,.2f,.1f,.05f,0,0,0},
 {"Guitarras",1,2,.3f,.6f,0,.002f,1.4f,0,.3f,.15f,.3f,0,0,0},
 {"Harps",1,2,.25f,.3f,0,.001f,1.8f,0,1.2f,.05f,.15f,0,0,0},
 {"Hits",5,.5f,.5f,.8f,.3f,.001f,.9f,0,.8f,.2f,.5f,0,1,12},
 {"Keys",1,2,.3f,1,0,.002f,1.6f,.15f,.35f,.05f,.2f,0,0,0},
 {"Leads",3,2,.3f,0,0,.01f,.3f,.75f,.25f,.3f,.25f,.05f,0,0},
 {"Organos",1,2,.6f,0,0,.005f,.1f,1,.08f,.05f,0,0,0,0},
 {"Pad",5,1.5f,.2f,0,.01f,.8f,1,.8f,2,.15f,.15f,0,0,0}};

// Preset: categoría, nombre, onda (0 seno,1 sierra,2 cuadrada,3 triángulo), corte Hz, x ataque, x liberación, desafinado, drive, color
struct Pre { int cat; const char* name; int wave; float cut, am, rm, det, drive, col; };
static const Pre pres[] = {
#define P(c,n,w,f,a,r,d,v,k) {c,n,w,f,a,r,d,v,k},
P(0,"808 Deep",0,600,1,2,0,.1f,0)P(0,"808 Trap",0,1800,1,1,0,.35f,.3f)P(0,"808 Distorsionado",0,3500,1,1,0,.9f,.5f)P(0,"808 Sub Bass",0,250,4,1,0,0,0)P(0,"808 Punch",3,1400,1,.5f,0,.4f,1)P(0,"808 Dark",3,350,1,1.5f,0,.3f,.1f)P(0,"808 Glide",0,1200,1,1.2f,0,.25f,.2f)P(0,"808 Hard",2,900,1,.8f,0,.7f,.4f)P(0,"808 Clean",0,5000,2,1,0,0,.6f)P(0,"808 Dragon",1,700,1,2,.004f,.8f,.8f)
P(1,"Acorde Brillante",1,9000,1,1,.008f,0,0)P(1,"Acorde Épico",1,4500,3,2,.015f,.2f,.5f)P(1,"Acorde Oscuro",2,900,4,2,.008f,.1f,1)P(1,"Acorde Atmosférico",3,2500,25,4,.012f,0,.7f)P(1,"Acorde Digital",2,7000,.3f,.5f,.003f,0,1.5f)P(1,"Acorde Cinemático",1,2200,15,3,.02f,.1f,.3f)P(1,"Acorde Mágico",0,8000,1,3,.006f,0,2)P(1,"Acorde Dorado",3,5000,2,1.5f,.01f,.15f,1.2f)
P(2,"Bajo Profundo",3,500,1,1,0,.1f,0)P(2,"Bajo Sub",0,300,2,1,0,0,.1f)P(2,"Bajo Synth",1,1500,1,1,.006f,.2f,.7f)P(2,"Bajo Eléctrico",3,2200,.4f,1,0,.15f,.4f)P(2,"Bajo Oscuro",2,450,1,2,0,.2f,.8f)P(2,"Bajo Trap",0,900,1,2.5f,0,.5f,.5f)P(2,"Bajo Funk",2,1100,.4f,.5f,0,.3f,1.2f)P(2,"Bajo Electrónico",1,2800,1,1,.012f,.45f,1)
P(3,"Campanas Doradas",0,9000,1,1.3f,0,0,1)P(3,"Crystal Bells",0,16000,1,1,.002f,0,2)P(3,"Magic Bells",3,11000,1,1.5f,.004f,0,1.4f)P(3,"Bell Atmosphere",0,6000,80,2.5f,.008f,0,.8f)P(3,"Bell Dreams",0,4000,20,2,.006f,0,.6f)P(3,"Bell Digital",2,10000,1,.6f,0,0,.5f)P(3,"Bell Bright",0,18000,1,.7f,0,.05f,2.6f)P(3,"Bell Dragon",3,5000,1,1.2f,.01f,.4f,1.8f)
P(4,"Brass Clásico",1,2600,1,1,.005f,.05f,0)P(4,"Brass Épico",1,4000,1.5f,2,.012f,.2f,.5f)P(4,"Brass Pesado",1,1500,1,1.5f,.01f,.5f,1)P(4,"Brass Sinfónico",1,3000,2.5f,2.5f,.009f,.05f,.3f)P(4,"Brass Suave",3,1800,3,2,.005f,0,.2f)P(4,"Fanfarria",1,5500,.5f,1,.006f,.15f,1.5f)P(4,"Metal Brass",2,6000,.4f,1,.008f,.45f,1.8f)P(4,"Orquesta Brass",1,3300,2,2.2f,.018f,.1f,.8f)P(4,"Trompetas",2,4800,.6f,.8f,.003f,.1f,.4f)P(4,"Trombones",1,1600,1.3f,1,.004f,.15f,.6f)P(4,"Trompas",3,1200,2,1.6f,.005f,.2f,.9f)P(4,"Trompetas Doradas",1,6500,.8f,1.4f,.004f,.08f,1.2f)P(4,"Tuba",1,600,1.5f,1,.002f,.2f,.1f)
P(5,"Coro Angelical",3,3500,1,1.5f,.01f,0,0)P(5,"Coro Épico",1,2400,.6f,1.2f,.015f,.15f,.5f)P(5,"Coro Oscuro",1,800,1.5f,1.5f,.01f,0,.2f)P(5,"Coro Cinemático",1,1700,2,2,.018f,.05f,.8f)P(5,"Coro Atmosférico",3,1300,3,3,.014f,0,1.2f)P(5,"Coro Celestial",0,7000,2,2.5f,.012f,0,1.8f)
P(6,"Violines",1,6000,1,1,.008f,0,.4f)P(6,"Viola",1,3500,1.2f,1,.007f,0,.3f)P(6,"Violonchelo",1,1800,1,1,.005f,.05f,.2f)P(6,"Contrabajo",1,700,1,1,.003f,.1f,0)P(6,"Cuerdas Épicas",1,4500,.6f,1.8f,.018f,.2f,1)P(6,"Cuerdas Cinemáticas",1,2800,3,3,.015f,.05f,.8f)P(6,"String Ensemble",1,5000,1.5f,1.5f,.022f,0,.6f)P(6,"Solo Violin",1,4200,.5f,.6f,0,.08f,.1f)
P(7,"Flauta Clásica",0,4000,1,1,0,0,.2f)P(7,"Flauta Épica",3,5500,.8f,3,.004f,.05f,.8f)P(7,"Flauta Suave",0,1800,2.5f,2,0,0,0)P(7,"Flauta Digital",2,3000,.3f,1,0,0,.5f)P(7,"Flauta Mágica",0,9000,1,6,.006f,0,1.5f)P(7,"Pan Flute",3,2500,.5f,1,0,0,2)
P(8,"Guitarra Acústica",1,3500,1,1,0,0,.3f)P(8,"Guitarra Eléctrica",1,4500,1,1.2f,.002f,.3f,.7f)P(8,"Guitarra Clean",3,6000,1,1,0,0,.5f)P(8,"Guitarra Distorsionada",2,3200,1,2,.004f,.9f,.2f)P(8,"Guitarra Nylon",3,2000,1,.8f,0,0,.1f)P(8,"Guitar Pluck",2,2600,.5f,.3f,0,.1f,1)P(8,"Guitar Lead",1,5000,6,2,.006f,.65f,.4f)
P(9,"Harpa Celestial",0,9000,1,2,.004f,0,.5f)P(9,"Harpa Mágica",3,11000,1,2.5f,.008f,0,1.6f)P(9,"Harpa Clásica",3,4000,1,1,0,0,.1f)P(9,"Harpa Brillante",1,8000,1,1,0,0,.8f)P(9,"Harpa Cinemática",1,2500,4,3,.01f,.1f,.3f)
P(10,"Epic Hit",1,6000,1,1.5f,.02f,.3f,0)P(10,"Dark Hit",2,800,1,2,.015f,.4f,.3f)P(10,"Impact Hit",0,2500,1,.6f,.01f,.8f,2)P(10,"Dragon Hit",1,3500,1,2.5f,.035f,.85f,1.5f)P(10,"Cinematic Hit",3,4000,20,3,.018f,.2f,.8f)P(10,"Power Hit",2,9000,1,1,.012f,.6f,1)
P(11,"Piano Clásico",3,4000,1,1,.001f,0,0)P(11,"Piano Eléctrico",0,5000,1,1.5f,0,.05f,.8f)P(11,"Piano Brillante",1,7000,1,1,.001f,0,.6f)P(11,"Piano Oscuro",3,1200,1,1.5f,.001f,0,.1f)P(11,"Electric Keys",2,3000,1,1,.003f,.2f,.5f)P(11,"Vintage Keys",0,2200,2,1,.006f,.3f,1.4f)P(11,"Soft Piano",0,1800,5,2,0,0,.2f)P(11,"Grand Piano",1,3000,1,2.5f,.0015f,0,.3f)
P(12,"Lead Brillante",1,10000,1,1,.007f,0,0)P(12,"Lead Épico",1,5000,3,3,.012f,.25f,.5f)P(12,"Lead Trap",0,4000,1,1.5f,.003f,.2f,1.5f)P(12,"Lead Digital",2,8000,.3f,.5f,0,.1f,1)P(12,"Lead Supersaw",1,12000,1,1.5f,.03f,.1f,.2f)P(12,"Lead Dragon",2,3000,1,1,.015f,.75f,.8f)P(12,"Lead Future",3,7000,8,4,.02f,.3f,2)P(12,"Lead Classic",2,2500,1,1,.002f,.05f,.1f)
P(13,"Órgano Clásico",0,8000,1,1,0,0,0)P(13,"Órgano Gospel",0,9000,1,1,.004f,.25f,1)P(13,"Órgano Vintage",3,3500,1,2,.006f,.15f,.5f)P(13,"Órgano Digital",2,6000,1,1,0,0,.3f)P(13,"Church Organ",1,4000,20,10,.005f,0,2)
P(14,"Pad Atmosférico",3,3000,1,1.5f,.014f,0,.4f)P(14,"Pad Celestial",0,9000,1.3f,2,.012f,0,2)P(14,"Pad Oscuro",1,700,1,1.5f,.012f,.1f,0)P(14,"Pad Cinemático",1,2000,2,2,.02f,.15f,.6f)P(14,"Pad Suave",0,2500,1,1,.006f,0,.2f)P(14,"Pad Espacial",2,4000,2.5f,3,.025f,0,1.2f)P(14,"Pad Dragon",1,1500,.5f,1,.03f,.6f,.8f)P(14,"Pad Dream",3,5000,1.5f,2.5f,.018f,0,1.5f)
};
static constexpr int numPres = (int) (sizeof(pres) / sizeof(Pre));

enum { CUT, RES, AMT, ATK, DEC, SUS, REL, PAN, LVL, SEND, CHO, REV, DLY, EQ, VOL, DIST, PHA, FLA, ECHO,
       DTIME, DFB, DMIX, DSYNC, DR, DL, CRATE, CDEP, CMIX, CSYNC, CTONE, CSTER, FTYPE, NP };
static const char* pnames[NP] = {"Corte","Resonancia","Cantidad","Ataque","Decay","Sostener","Liberacion","Pan","Nivel","Envio","Coro","Reverb","Delay","Ecualizador","Volumen",
 "Distorsion","Phaser","Flanger","Echo","Tiempo","Realimentacion","Mezcla Delay","Sinc Delay","Derecha","Izquierda","Velocidad","Profundidad","Mezcla Coro","Sinc Coro","Tono","Estereo","Tipo Filtro"};
static const float defs[NP] = {.8f,.2f,.2f,.1f,.4f,.8f,.3f,.5f,.7f,0,0,.15f,0,.5f,.7f,0,0,0,0,.4f,.35f,.3f,0,1,1,.3f,.4f,.5f,0,.3f,.5f,0};

struct Shared { AudioParameterFloat* p[NP]; std::atomic<int> preset{0}; std::atomic<float> mod{0}; float lastHz = 0; float v(int i) const { return p[i]->get(); } };
struct Sound : SynthesiserSound { bool appliesToNote(int) override { return true; } bool appliesToChannel(int) override { return true; } };

struct Voice : SynthesiserVoice {
  Shared& s; ADSR env; dsp::StateVariableTPTFilter<float> filt; Random rng;
  Pre pr = pres[0]; Cat c = cats[0];
  float ph[4][5] = {}, ph2[4] = {}, hz = 440, target = 440, vel = 0, bend = 1, wheel = 0, t = 0;
  Voice(Shared& sh) : s(sh) {}
  bool canPlaySound(SynthesiserSound*) override { return true; }
  void startNote(int n, float v, SynthesiserSound*, int w) override {
    pr = pres[s.preset.load()]; c = cats[pr.cat]; vel = v; t = 0; pitchWheelMoved(w);
    target = (float) MidiMessage::getMidiNoteInHertz(n);
    hz = (c.glide > 0 || String(pr.name) == "808 Glide") && s.lastHz > 0 ? s.lastHz : target; s.lastHz = target;
    for (auto& a : ph) for (auto& x : a) x = rng.nextFloat() * (c.uni > 1 ? 1.0f : 0.0f);
    for (auto& x : ph2) x = 0;
    filt.prepare({getSampleRate(), 512, 1}); filt.reset(); env.setSampleRate(getSampleRate()); env.reset(); update(); env.noteOn();
  }
  void update() {
    auto cube = [](float x) { return x * x * x; };
    env.setParameters({cube(s.v(ATK)) * 4 + .001f, cube(s.v(DEC)) * 5 + .005f, s.v(SUS), cube(s.v(REL)) * 6 + .005f});
  }
  void stopNote(float, bool tail) override { if (tail) env.noteOff(); else { env.reset(); clearCurrentNote(); } }
  void pitchWheelMoved(int w) override { bend = std::pow(2.0f, (w - 8192) / 8192.0f * 2 / 12); }
  void controllerMoved(int cc, int v) override { if (cc == 1) wheel = v / 127.0f; }
  static float osc(int w, float p) {
    switch (w) { case 1: return 2 * p - 1; case 2: return p < .5f ? .7f : -.7f; case 3: return 4 * std::abs(p - .5f) - 1; default: return std::sin(MathConstants<float>::twoPi * p); }
  }
  using SynthesiserVoice::renderNextBlock;
  void renderNextBlock(AudioBuffer<float>& out, int start, int num) override {
    if (!isVoiceActive()) return;
    update();
    const float sr = (float) getSampleRate();
    const float glide = String(pr.name) == "808 Glide" ? .12f : c.glide;
    const float gc = glide > 0 ? 1 - std::exp(-1 / (glide * sr)) : 1;
    filt.setType((dsp::StateVariableTPTFilterType) jlimit(0, 2, roundToInt(s.v(FTYPE) * 2)));
    filt.setResonance(.6f + s.v(RES) * 8);
    const int notes = c.chord ? 4 : 1;
    const float iv[4] = {1, (pr.col < 1 ? 1.1892f : 1.2599f), 1.4983f, 2};
    float e = 0;
    for (int i = 0; i < num; ++i) {
      e = env.getNextSample(); hz += (target - hz) * gc; t += 1 / sr;
      const float vib = 1 + (wheel + s.mod.load()) * .03f * std::sin(t * 34);
      const float drop = c.drop > 0 ? std::pow(2.0f, c.drop * std::exp(-t * 35) / 12) : 1;
      const float f = hz * bend * vib * drop;
      float x = 0;
      for (int k = 0; k < notes; ++k) {
        ph2[k] += f * iv[k] * c.ratio * (1 + pr.col * .002f) / sr; ph2[k] -= std::floor(ph2[k]);
        const float second = std::sin(MathConstants<float>::twoPi * ph2[k]);
        const float fm = second * c.fm * (.3f + pr.col * .4f) * std::exp(-t * 2) * .16f;
        for (int u = 0; u < c.uni; ++u) {
          auto& p = ph[k][u];
          p += f * iv[k] * (1 + (u - (c.uni - 1) * .5f) * pr.det) / sr; p -= std::floor(p);
          float q = p + fm; q -= std::floor(q);
          x += osc(pr.wave, q) / c.uni;
        }
        x += second * c.mix;
      }
      x = x / std::sqrt((float) notes) + (rng.nextFloat() * 2 - 1) * c.noise * (c.drop > 0 ? std::exp(-t * 12) : 1.0f);
      if (i % 16 == 0) filt.setCutoffFrequency(jlimit(20.0f, sr * .45f, 40 * std::pow(450.0f, s.v(CUT)) * std::pow(2.0f, s.v(AMT) * 5 * (e - .5f))));
      x = filt.processSample(0, x);
      if (pr.drive > 0) x = std::tanh(x * (1 + pr.drive * 8)) / (1 + pr.drive * .6f);
      x *= e * vel * .25f;
      for (int ch = 0; ch < out.getNumChannels(); ++ch) out.addSample(ch, start + i, x);
      if (!env.isActive()) { clearCurrentNote(); break; }
    }
  }
};

struct Retardo {
  std::vector<float> b; int w = 0;
  void prepare(int n) { b.assign((size_t) n, 0); w = 0; }
  float read(float d) const { float r = w - d; const int n = (int) b.size(); while (r < 0) r += n; int i = (int) r; float fr = r - i; return b[(size_t) (i % n)] * (1 - fr) + b[(size_t) ((i + 1) % n)] * fr; }
  void push(float x) { b[(size_t) w] = x; w = (w + 1) % (int) b.size(); }
};

struct Proc : AudioProcessor {
  Shared s; Synthesiser synth; MidiKeyboardState keys;
  dsp::Phaser<float> phaser; Reverb reverb; Retardo dl[2], ec[2], mod[2]; float lp[2] = {}, lfo = 0, lfo2 = 0; double sr = 44100;
  Shared s; Synthesiser synth; MidiKeyboardState keys;
   dsp::Phaser<float> phaser; Reverb reverb; Retardo dl[2], ec[2], mod[2]; float lp[2] = {}, lfo = 0, lfo2 = 0; double sr = 44100;  Shared Shared s; Synthesiser synth; MidiKeyboardState keys; s; Synthesiser synth; MidiKeyboardState keys;
  Proc() : AudioProcessor(BusesProperties().withOutput("Salida", AudioChannelSet::stereo(), true)) {
    for (int i = 0; i < NP; ++i) addParameter(s.p[i] = new AudioParameterFloat(ParameterID{"p" + String(i), 1}, pnames[i], 0.0f, 1.0f, defs[i]));
    for (int i = 0; i < 16; ++i) synth.addVoice(new Voice(s));
    synth.addSound(new Sound());
    load(0);
  }
  void set(int i, float v) { s.p[i]->setValueNotifyingHost(jlimit(0.0f, 1.0f, v)); }
  void load(int n) {
    n = (n + numPres) % numPres; s.preset = n; const auto& p = pres[n]; const auto& c = cats[p.cat];
    set(CUT, std::log(p.cut / 40) / std::log(450.0f));
    set(ATK, std::cbrt(jmin(1.0f, c.a * p.am / 4))); set(DEC, std::cbrt(c.d / 5)); set(SUS, c.s); set(REL, std::cbrt(jmin(1.0f, c.r * p.rm / 6)));
    set(RES, c.reso); set(AMT, c.env); set(FTYPE, 0);
  }
  void prepareToPlay(double rate, int block) override {
    sr = rate; synth.setCurrentPlaybackSampleRate(rate); keys.reset();
    phaser.prepare({rate, (uint32) block, 2}); reverb.setSampleRate(rate); reverb.reset();
    for (int c = 0; c < 2; ++c) { dl[c].prepare((int) (rate * 4)); ec[c].prepare((int) rate); mod[c].prepare((int) (rate * .1)); lp[c] = 0; }
  }
  void releaseResources() override {}
  void processBlock(AudioBuffer<float>& buf, MidiBuffer& midi) override {
    ScopedNoDenormals nd; buf.clear(); const int n = buf.getNumSamples();
    keys.processNextMidiBuffer(midi, 0, n, true);
    synth.renderNextBlock(buf, midi, 0, n);
    if (buf.getNumChannels() < 2) return;
    double bpm = 120;
    if (auto* h = getPlayHead()) if (auto pos = h->getPosition()) if (auto b = pos->getBpm()) bpm = *b;
    buf.applyGain(s.v(LVL) * 1.4f);
    if (s.v(PHA) > .001f) { phaser.setMix(s.v(PHA) * .7f); phaser.setRate(.5f); phaser.setDepth(.8f); phaser.setFeedback(.5f); phaser.setCentreFrequency(900);
      dsp::AudioBlock<float> bl(buf); dsp::ProcessContextReplacing<float> ctx(bl); phaser.process(ctx); }
    const float drive = s.v(DIST), fl = s.v(FLA), cm = jmin(1.0f, s.v(CMIX) * s.v(CHO) * 2), echo = s.v(ECHO);
    const float dmix = jmin(1.0f, s.v(DMIX) * s.v(DLY) * 2);
    const float time = s.v(DSYNC) > .5f ? (float) (60 / bpm) * (s.v(DTIME) < .33f ? .25f : s.v(DTIME) < .66f ? .5f : 1.0f) : .02f + s.v(DTIME) * 1.5f;
    const float rate = s.v(CSYNC) > .5f ? (float) (bpm / 120) : .05f + s.v(CRATE) * 5;
    const float eq = (s.v(EQ) - .5f) * 2;
    for (int i = 0; i < n; ++i) {
      lfo += rate / (float) sr; lfo -= std::floor(lfo); lfo2 += .25f / (float) sr; lfo2 -= std::floor(lfo2);
      for (int c = 0; c < 2; ++c) {
        float x = buf.getSample(c, i);
        if (drive > 0) x += drive * (std::tanh(x * (1 + drive * 20)) * .5f - x);
        lp[c] += .2f * (x - lp[c]); x = eq > 0 ? x + (x - lp[c]) * eq * 2 : x + (lp[c] - x) * -eq;
        const float m = std::sin(MathConstants<float>::twoPi * (lfo + c * s.v(CSTER) * .5f));
        const float m2 = std::sin(MathConstants<float>::twoPi * lfo2);
        const float cho = mod[c].read((float) sr * (.008f + s.v(CTONE) * .02f + m * s.v(CDEP) * .006f));
        const float fla = mod[c].read((float) sr * (.003f + m2 * .002f));
        mod[c].push(x + fla * fl * .6f);
        x += cho * cm + fla * fl;
        const float e = ec[c].read((float) sr * .18f); ec[c].push(x + e * .4f); x += e * echo * .7f;
        const float side = s.v(c == 0 ? DL : DR);
        const float d = dl[c].read((float) sr * jmin(3.9f, time)); dl[c].push(x * side + d * s.v(DFB) * .9f); x += d * dmix;
        buf.setSample(c, i, x);
      }
    }
    Reverb::Parameters rp; const float wet = jmin(1.0f, s.v(REV) + s.v(SEND) * .5f);
    rp.roomSize = .5f + s.v(SEND) * .45f; rp.wetLevel = wet * .35f; rp.dryLevel = .7f; reverb.setParameters(rp);
    reverb.processStereo(buf.getWritePointer(0), buf.getWritePointer(1), n);
    const float g = s.v(VOL) * 1.3f, pan = s.v(PAN);
    buf.applyGain(0, 0, n, g * jmin(1.0f, 2 - 2 * pan)); buf.applyGain(1, 0, n, g * jmin(1.0f, 2 * pan));
  }
  const String getName() const override { return "DRAGON BRAX"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 6; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const String getProgramName(int) override { return {}; }
  void changeProgramName(int, const String&) override {}
  String state() { XmlElement x("DRAGONBRAX"); x.setAttribute("preset", U(pres[s.preset.load()].name)); for (int i = 0; i < NP; ++i) x.setAttribute("p" + String(i), s.v(i)); return x.toString(); }
  void restore(const String& t) {
    auto x = parseXML(t); if (x == nullptr || !x->hasTagName("DRAGONBRAX")) return;
    for (int i = 0; i < numPres; ++i) if (U(pres[i].name) == x->getStringAttribute("preset")) s.preset = i;
    for (int i = 0; i < NP; ++i) set(i, (float) x->getDoubleAttribute("p" + String(i), defs[i]));
  }
  void getStateInformation(MemoryBlock& m) override { auto t = state(); m.replaceAll(t.toRawUTF8(), t.getNumBytesAsUTF8()); }
  void setStateInformation(const void* d, int size) override { restore(String::fromUTF8((const char*) d, size)); }
  bool hasEditor() const override { return true; }
  AudioProcessorEditor* createEditor() override;
};

struct Look : LookAndFeel_V4 {
  void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) override {
    auto r = Rectangle<int>(x, y, w, h).toFloat().reduced(w * .2f); g.setColour(Colours::white); g.fillEllipse(r);
    Path p; p.addRectangle(-2.5f, -r.getWidth() * .5f, 5.0f, r.getWidth() * .35f); g.setColour(Colour(0xff8a5a00));
    g.fillPath(p, AffineTransform::rotation(a0 + pos * (a1 - a0)).translated(r.getCentre()));
  }
  void drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down) override {
    if (over || down) { g.setColour(Colours::gold.withAlpha(down ? .5f : .25f)); g.fillRoundedRectangle(b.getLocalBounds().toFloat(), 10); }
  }
};

struct List : ListBoxModel {
  StringArray items; int selected = 0; std::function<void(int)> click;
  int getNumRows() override { return items.size(); }
  void paintListBoxItem(int i, Graphics& g, int w, int h, bool) override {
    if (i == selected) g.fillAll(Colours::yellow);
    g.setColour(i == selected ? Colours::black : Colours::white); g.setFont(18.0f); g.drawText(U8ITEM(i), 14, 0, w - 14, h, Justification::centredLeft);
  }
  String U8ITEM(int i) const { return items[i]; }
  void listBoxItemClicked(int i, const MouseEvent&) override { click(i); }
};

struct Editor : AudioProcessorEditor, Timer {
  Proc& pr; Look look; Image bg; Component root; 
  struct Back : Component { Image* i; void paint(Graphics& g) override { g.drawImage(*i, getLocalBounds().toFloat()); } } back;
  OwnedArray<Slider> sl; OwnedArray<SliderParameterAttachment> att; OwnedArray<TextButton> bt;
  List cl, pl; ListBox cbox{"c", &cl}, pbox{"p", &pl}; MidiKeyboardComponent kb; Slider bendW, modW; std::unique_ptr<FileChooser> fc;
  int cat = -1, shown = -1; std::vector<int> map;
  Editor(Proc& p) : AudioProcessorEditor(p), pr(p), kb(p.keys, MidiKeyboardComponent::horizontalKeyboard) {
    setLookAndFeel(&look); bg = ImageCache::getFromMemory(BinaryData::fondo_png, BinaryData::fondo_pngSize);
    addAndMakeVisible(root); back.i = &bg; root.addAndMakeVisible(back); back.setBounds(0, 0, 1561, 1008);
    const int xy[FTYPE][3] = {{326,231,30},{177,322,28},{326,322,28},{180,408,26},{328,408,26},{183,490,26},{329,490,26},{1237,231,28},{1377,231,28},{1237,322,28},{1377,322,28},{1237,408,26},{1377,408,26},{1237,490,26},{1377,490,26},
      {175,636,22},{332,636,22},{175,708,22},{332,708,22},{586,636,23},{749,636,23},{906,636,23},{586,710,23},{749,710,23},{906,710,23},{1135,636,23},{1265,636,23},{1394,636,23},{1135,710,23},{1265,710,23},{1394,710,23}};
    for (int i = 0; i < NP; ++i) {
      auto* k = sl.add(new Slider()); k->setTextBoxStyle(Slider::NoTextBox, true, 0, 0); root.addAndMakeVisible(k);
      if (i == FTYPE) { k->setSliderStyle(Slider::LinearVertical); k->setBounds(195, 200, 34, 82); }
      else { k->setSliderStyle(Slider::RotaryHorizontalVerticalDrag); k->setBounds(xy[i][0] - xy[i][2], xy[i][1] - xy[i][2], xy[i][2] * 2, xy[i][2] * 2); }
      att.add(new SliderParameterAttachment(*pr.s.p[i], *k));
    }
    // LP arriba, HP abajo
    sl[FTYPE]->setTransform(AffineTransform::verticalFlip(482.0f));
    auto button = [this](Rectangle<int> r, std::function<void()> f) { auto* b = bt.add(new TextButton()); b->setBounds(r); b->onClick = f; root.addAndMakeVisible(b); };
    button({498,152,102,31}, [this] { showCat(-1); });
    button({728,152,150,31}, [this] { pr.load(pr.s.preset + 1); });
    button({893,152,137,31}, [this] { pr.load(pr.s.preset - 1); });
    button({1045,152,137,31}, [this] { file(true); });
    button({457,552,109,33}, [this] { file(false); });
    button({584,552,116,33}, [this] { file(true); });
    for (auto& c : cats) cl.items.add(c.name);
    cl.selected = -1; cl.click = [this](int i) { showCat(i); };
    pl.click = [this](int i) { pr.load(map[(size_t) i]); };
    for (auto* b : {&cbox, &pbox}) { b->setRowHeight(23); b->setColour(ListBox::backgroundColourId, Colours::black); root.addAndMakeVisible(b); }
    cbox.setBounds(422, 196, 356, 345); pbox.setBounds(786, 196, 358, 345);
    root.addAndMakeVisible(kb); kb.setBounds(236, 807, 1093, 195); kb.setAvailableRange(36, 96); kb.setKeyWidth(1093 / 36.0f);
    for (auto* w : {&bendW, &modW}) { w->setSliderStyle(Slider::LinearBarVertical); w->setTextBoxStyle(Slider::NoTextBox, true, 0, 0); root.addAndMakeVisible(w); }
    bendW.setBounds(112, 806, 28, 149); bendW.setRange(0, 16383, 1); bendW.setValue(8192);
    bendW.onValueChange = [this] { sendWheel((int) bendW.getValue()); };
    bendW.onDragEnd = [this] { bendW.setValue(8192); };
    modW.setBounds(172, 806, 28, 149); modW.setRange(0, 1); modW.onValueChange = [this] { pr.s.mod = (float) modW.getValue(); };
    showCat(-1); root.setBounds(0, 0, 1561, 1008); root.setTransform(AffineTransform::scale(.75f)); setSize(1171, 756); startTimerHz(10);
  }
  ~Editor() override { setLookAndFeel(nullptr); }
  void sendWheel(int v) { pr.synth.handlePitchWheel(1, v); }
  void showCat(int c) {
    cat = c; map.clear(); pl.items.clear();
    for (int i = 0; i < numPres; ++i) if (c < 0 || pres[i].cat == c) { map.push_back(i); pl.items.add(U(pres[i].name)); }
    cl.selected = c; cbox.updateContent(); cbox.repaint(); pbox.updateContent(); shown = -1; timerCallback();
  }
  void timerCallback() override {
    const int n = pr.s.preset; if (n == shown) return; shown = n; pl.selected = -1;
    for (size_t i = 0; i < map.size(); ++i) if (map[i] == n) { pl.selected = (int) i; pbox.scrollToEnsureRowIsOnscreen((int) i); }
    pbox.repaint();
  }
  void file(bool save) {
    fc = std::make_unique<FileChooser>(save ? "Guardar preset" : "Cargar preset", File::getSpecialLocation(File::userDocumentsDirectory), "*.dbrax");
    fc->launchAsync(save ? FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting : FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
      [this, save](const FileChooser& c) { auto f = c.getResult(); if (f == File()) return; if (save) f.withFileExtension("dbrax").replaceWithText(pr.state()); else pr.restore(f.loadFileAsString()); });
  }
  void resized() override {}
};
AudioProcessorEditor* Proc::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
