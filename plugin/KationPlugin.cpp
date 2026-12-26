#include "DistrhoPlugin.hpp"
#include "../src/Engine.h"
START_NAMESPACE_DISTRHO
using namespace kation;
class KationPlugin : public Plugin {
public:
    KationPlugin() : Plugin(kNumPatch + 1, 0, 2) { eng.setSampleRate(getSampleRate()); }
protected:
    const char* getLabel() const override { return "Kation"; }
    const char* getDescription() const override { return "8-stimmiger virtuell-analoger Synthesizer"; }
    const char* getMaker() const override { return "Kation Audio"; }
    const char* getLicense() const override { return "Privat"; }
    uint32_t getVersion() const override { return d_version(0, 1, 0); }
    void initAudioPort(bool input, uint32_t index, AudioPort& port) override {
        if (input) { port.hints = kAudioPortIsSidechain; port.groupId = kPortGroupStereo; port.name = index ? "Ext In R" : "Ext In L"; port.symbol = index ? "ext_r" : "ext_l"; }
        else { port.groupId = kPortGroupStereo; Plugin::initAudioPort(input, index, port); }
    }
    void initParameter(uint32_t i, Parameter& p) override {
        p.hints = kParameterIsAutomatable;
        if (i == kNumPatch) { p.name = "Output"; p.symbol = "output"; p.unit = "dB"; p.ranges.min = -24; p.ranges.max = 12; p.ranges.def = 0; return; }
        const Param& q = kParams[i];
        p.hints |= kParameterIsInteger; p.name = q.name; p.symbol = q.id; p.ranges.min = q.min; p.ranges.max = q.max; p.ranges.def = q.def;
        if (q.items) { int n = q.max - q.min + 1; p.enumValues.count = (uint8_t)n; p.enumValues.restrictedMode = true; auto* v = new ParameterEnumerationValue[n];
            for (int k = 0; k < n; ++k) { v[k].label = itemAt(q.items, k).c_str(); v[k].value = q.min + k; } p.enumValues.values = v; }
    }
    void initState(uint32_t index, State& s) override {
        s.key = index ? "bank" : "name"; s.defaultValue = index ? "" : "Init"; s.hints = kStateIsOnlyForUI;
    }
    void setState(const char*, const char*) override {}
    float getParameterValue(uint32_t i) const override { return i == kNumPatch ? outDb : (float)eng.v[i]; }
    void setParameterValue(uint32_t i, float x) override {
        if (i == kNumPatch) { outDb = x; eng.outTrim = std::pow(10.f, x / 20.f); } else eng.setParam((int)i, (int)std::lround(x));
    }
    void sampleRateChanged(double sr) override { eng.setSampleRate(sr); }
    void activate() override { eng.panic(); }
    void run(const float** in, float** out, uint32_t frames, const MidiEvent* ev, uint32_t nev) override {
        const TimePosition& t = getTimePosition();
        eng.g.bpm = (t.bbt.valid && t.bbt.beatsPerMinute > 1) ? (float)t.bbt.beatsPerMinute : eng.v[pTempo] * 0.1f;
        uint32_t pos = 0;
        // host buffers may alias, so the input is copied in small blocks
        auto render = [&](uint32_t to) { float a[128], b[128]; while (pos < to) { uint32_t n = std::min<uint32_t>(128, to - pos);
            std::memcpy(a, in[0] + pos, n * 4); std::memcpy(b, in[1] + pos, n * 4); eng.process(a, b, out[0] + pos, out[1] + pos, (int)n); pos += n; } };
        for (uint32_t i = 0; i < nev; ++i) {
            if (ev[i].size > 4 || ev[i].size < 1) continue;
            render(std::min(ev[i].frame, frames)); const uint8_t* d = ev[i].data;
            switch (d[0] & 0xF0) {
                case 0x90: eng.noteOn(d[1], d[2]); break; case 0x80: eng.noteOff(d[1], d[2]); break; case 0xA0: eng.polyPressure(d[1], d[2]); break;
                case 0xB0: eng.cc(d[1], d[2]); break; case 0xD0: eng.pressure(d[1]); break; case 0xE0: eng.bend(d[1] | d[2] << 7); break; }
        }
        render(frames);
    }
private:
    Engine eng; float outDb = 0;
};
Plugin* createPlugin() { return new KationPlugin(); }
END_NAMESPACE_DISTRHO
