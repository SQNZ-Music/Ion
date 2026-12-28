#include "DistrhoUI.hpp"
#include "../src/IonParams.h"
#include <fstream>
#include <iterator>
#include <algorithm>
#ifdef _WIN32
# include <filesystem>
# define NATIVE_PATH(p) std::filesystem::u8path(p) // DPF hands over UTF-8, Windows streams expect wide paths
#else
# define NATIVE_PATH(p) (p)
#endif
START_NAMESPACE_DISTRHO
using namespace kation;

class KationUI : public UI {
    enum Kind { KNOB, SEL, NUM };
    struct Ctl { int pid; Kind k; float x, y, w, h; const char* label; };
    struct Sec { float x, y, w, h; const char* title; };
    struct Btn { float x, y, w, h; const char* t; int id; };
    static constexpr float W = 1240, H = 806;
    std::vector<Ctl> ctl; std::vector<Sec> sec; std::vector<Btn> btn; Patch pat; std::vector<Patch> bank; int cur = -1; bool dirty = false;
    float outDb = 0; int hot = -1, drag = -1, trkDrag = 0; double dragY = 0, dragV = 0; int popup = -1, popHot = -1; bool saving = false; std::string msg;
    float px0 = 0, py0 = 0, pcw = 0, pch = 0; int pcols = 1, prows = 1; int curHot = -1;
    const Color paper{0xE9, 0xE6, 0xDD}, card{0xF6, 0xF4, 0xEE}, ink{0x1D, 0x21, 0x26}, dim{0x6B, 0x6C, 0x68}, line{0xC9, 0xC4, 0xB6}, acc{0xD6, 0x45, 0x1E}, blue{0x1F, 0x4E, 0x8C}, lcd{0x18, 0x2A, 0x33}, lcdT{0xD8, 0xEE, 0xE6};
    static constexpr float TX = 1012, TY = 672, TW = 212, TH = 100;

    void S(float x, float y, float w, float h, const char* t) { sec.push_back({x, y, w, h, t}); }
    void K(int p, float x, float y, const char* l) { ctl.push_back({p, KNOB, x, y, 46, 58, l}); }
    void E(int p, float x, float y, float w, const char* l = nullptr) { ctl.push_back({p, SEL, x, y, w, 18, l}); }
    void layout() {
        const float g = 8; float y = 52, h = 158;
        const char* on[3] = {"OSZILLATOR 1", "OSZILLATOR 2", "OSZILLATOR 3"};
        for (int i = 0; i < 3; ++i) { float x = 12 + i * (156 + g); S(x, y, 156, h, on[i]); E(pWave1 + i, x + 8, y + 24, 140); K(pShape1 + i, x + 6, y + 46, "Shape"); K(pOct1 + i, x + 55, y + 46, "Oktave"); K(pSemi1 + i, x + 104, y + 46, "Halbton"); K(pFine1 + i, x + 30, y + 100, "Fine"); K(pBend1 + i, x + 80, y + 100, "Bend"); }
        float x = 504; S(x, y, 168, h, "SYNC / FM"); E(pSyncOff, x + 8, y + 24, 46); E(pSyncTgt, x + 58, y + 24, 102); E(pSyncHard, x + 8, y + 58, 72, "Sync-Typ"); E(pFmType, x + 88, y + 58, 72, "FM-Typ"); E(pFmAlg, x + 8, y + 94, 72, "FM-Weg"); K(pFmAmt, x + 101, y + 92, "FM");
        x = 680; S(x, y, 548, h, "PRE FILTER MIX   Pegel / Balance Filter 1:2");
        const int lv[6] = {pLev1, pLev2, pLev3, pLevR, pLevN, pLevX}, bl[6] = {pBal1, pBal2, pBal3, pBalR, pBalN, pBalX}; const char* ln[6] = {"Osz 1", "Osz 2", "Osz 3", "Ring", "Rauschen", "Ext In"};
        for (int i = 0; i < 6; ++i) { K(lv[i], x + 12 + i * 68, y + 34, ln[i]); K(bl[i], x + 12 + i * 68, y + 96, "Balance"); }
        E(pNoise, x + 436, y + 44, 100, "Rauschart"); K(pF1F2, x + 463, y + 88, "F1 > F2");
        y += h + g; h = 150;
        for (int i = 0; i < 2; ++i) { x = 12 + i * (324 + g); S(x, y, 324, h, i ? "FILTER 2" : "FILTER 1"); E(pFType1 + i, x + 8, y + 24, 150); }
        x = 12; K(pFreq1, x + 170, y + 20, "Cutoff"); K(pRes1, x + 222, y + 20, "Resonanz"); K(pEnvA1, x + 170, y + 84, "Env"); K(pKey1, x + 222, y + 84, "Keytrack");
        x = 344; K(pFreq2, x + 170, y + 20, "Cutoff"); K(pRes2, x + 222, y + 20, "Resonanz"); K(pEnvA2, x + 170, y + 84, "Env"); K(pKey2, x + 222, y + 84, "Keytrack"); K(pF2Ofs, x + 274, y + 84, "Offset"); E(pF2Mode, x + 8, y + 124, 96);
        x = 676; S(x, y, 330, h, "POST FILTER MIX"); K(pPostF1, x + 10, y + 22, "Filter 1"); K(pPostF2, x + 66, y + 22, "Filter 2"); K(pPostP, x + 122, y + 22, "Direkt"); K(pPan1, x + 10, y + 86, "Pan 1"); K(pPan2, x + 66, y + 86, "Pan 2"); K(pPanP, x + 122, y + 86, "Pan Dir."); E(pPreSig, x + 190, y + 40, 130, "Direktsignal"); E(pF1Pol, x + 190, y + 80, 130, "Polung Filter 1");
        x = 1014; S(x, y, 214, h, "AUSGANG"); E(pDriveType, x + 8, y + 24, 198); K(pDrive, x + 14, y + 66, "Drive"); K(pProgLev, x + 84, y + 66, "Level"); K(kNumPatch, x + 154, y + 66, "Master");
        y += h + g; h = 166;
        const char* en[3] = {"HÜLLKURVE AMP", "HÜLLKURVE FILTER", "HÜLLKURVE PITCH / MOD"};
        for (int i = 0; i < 3; ++i) { x = 12 + i * (400 + g); S(x, y, 400, h, en[i]); int b = pE1 + 13 * i; const char* kn[6] = {"Attack", "Decay", "Sustain", "Sus-Zeit", "Release", "Velocity"}; const int kp[6] = {eAtk, eDec, eSus, eStm, eRel, eVel};
            for (int k = 0; k < 6; ++k) K(b + kp[k], x + 6 + k * 49, y + 70, kn[k]);
            E(b + eAsl, x + 6, y + 142, 58); E(b + eDsl, x + 68, y + 142, 58); E(b + eRsl, x + 202, y + 142, 58);
            E(b + eLoop, x + 316, y + 34, 76, "Loop"); E(b + eRst, x + 316, y + 66, 76, "Reset"); E(b + ePed, x + 316, y + 98, 76, "Pedal"); E(b + eFree, x + 316, y + 130, 76, "Freerun"); }
        y += h + g; h = 94;
        for (int i = 0; i < 2; ++i) { x = 12 + i * (188 + g); S(x, y, 188, h, i ? "LFO 2" : "LFO 1"); K(pLfo1Rate + i, x + 6, y + 26, "Rate"); K(pLfo1M1 + i, x + 54, y + 26, "M1"); E(pLfo1Off + i, x + 108, y + 32, 34, "Sync"); E(pLfo1Sync + i, x + 144, y + 32, 40, " "); E(pLfo1Reset + i, x + 108, y + 66, 76, "Reset"); }
        x = 404; S(x, y, 232, h, "SAMPLE & HOLD"); K(pShRate, x + 6, y + 26, "Rate"); K(pShSmooth, x + 54, y + 26, "Smooth"); E(pShIn, x + 108, y + 32, 116, "Eingang"); E(pShOff, x + 108, y + 66, 36, "Sync"); E(pShSync, x + 146, y + 66, 38, " "); E(pShReset, x + 186, y + 66, 40, "Reset");
        x = 644; S(x, y, 300, h, "STIMMEN"); E(pPoly, x + 8, y + 32, 50, "Modus"); E(pUniOff, x + 62, y + 32, 40, "Unison"); E(pUniV, x + 106, y + 32, 34, "Zahl"); E(pPortaOff, x + 8, y + 66, 40, "Porta"); E(pPortaType, x + 52, y + 66, 60, "Art"); E(pPortaMode, x + 116, y + 66, 46, " "); K(pUniDet, x + 158 + 6, y + 26, "Detune"); K(pPortaTime, x + 208, y + 26, "Zeit"); K(pDrift, x + 252, y + 26, "Drift");
        x = 952; S(x, y, 276, h, "EFFEKT"); E(pFxType, x + 8, y + 32, 84, "Typ"); E(pFxE, x + 8, y + 66, 84, "LFO-Form");
        K(pFxA, x + 90, y + 26, "Feedb."); K(pFxB, x + 126, y + 26, "Freq/Dly"); K(pFxC, x + 163, y + 26, "Rate"); K(pFxD, x + 197, y + 26, "Tiefe"); K(pFxMix, x + 230, y + 26, "Mix");
        y += h + g; h = 806 - y - 10; S(12, y, 984, h, "MODULATIONSMATRIX   Quelle > Ziel   Stärke / Offset");
        for (int i = 0; i < 12; ++i) { float cx = 20 + (i / 4) * 326, cy = y + 26 + (i % 4) * 25; int b = pM1 + 4 * i; ctl.push_back({b, SEL, cx, cy, 100, 18, nullptr}); ctl.push_back({b + 1, SEL, cx + 104, cy, 104, 18, nullptr}); ctl.push_back({b + 2, NUM, cx + 212, cy, 50, 18, nullptr}); ctl.push_back({b + 3, NUM, cx + 264, cy, 50, 18, nullptr}); }
        S(1004, y, 224, h, "TRACKING GENERATOR"); ctl.push_back({pTrkIn, SEL, 1140, y + 5, 82, 16, nullptr});
        btn = {{190, 10, 30, 30, "<", 1}, {520, 10, 30, 30, ">", 2}, {566, 10, 110, 30, "SysEx laden", 3}, {682, 10, 110, 30, "Patch sichern", 4}, {798, 10, 60, 30, "Init", 5}};
    }
public:
    KationUI() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT) { loadSharedResources(); layout(); }
protected:
    void parameterChanged(uint32_t i, float v) override { if (i == kNumPatch) outDb = v; else if (i < kNumPatch) pat.v[i] = (int)std::lround(v); repaint(); }
    void stateChanged(const char* k, const char* v) override {
        if (!std::strcmp(k, "name")) { pat.setName(v); }
        else if (!std::strcmp(k, "bank")) { std::vector<uint8_t> b; for (const char* p = v; p[0] && p[1]; p += 2) { auto hx = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; }; b.push_back((uint8_t)(hx(p[0]) << 4 | hx(p[1]))); }
            bank.clear(); for (size_t o = 0; o + 315 <= b.size(); o += 315) { Patch q; memcpy(q.d + 63, &b[o], 315); q.readFields(); bank.push_back(q); } cur = -1; for (size_t i = 0; i < bank.size(); ++i) if (bank[i].name() == pat.name()) { cur = (int)i; break; } }
        repaint();
    }
    float val(int p) const { return p == kNumPatch ? outDb : (float)pat.v[p]; }
    float mn(int p) const { return p == kNumPatch ? -24.f : kParams[p].min; }
    float mx(int p) const { return p == kNumPatch ? 12.f : kParams[p].max; }
    void setv(int p, float v) { v = std::max(mn(p), std::min(mx(p), v)); if (p == kNumPatch) outDb = v; else { v = std::round(v); if ((int)v == pat.v[p]) return; pat.v[p] = (int)v; } setParameterValue(p, v); dirty = true; repaint(); }
    void apply(const Patch& q) { std::string n = q.name(); for (int i = 0; i < kNumPatch; ++i) { editParameter(i, true); setParameterValue(i, (float)q.v[i]); editParameter(i, false); } pat = q; setState("name", n.c_str()); dirty = false; repaint(); }
    void storeBank() { std::string h; static const char* x = "0123456789abcdef"; for (auto& q : bank) { Patch t = q; t.writeFields(); for (int i = 0; i < 315; ++i) { h += x[t.d[63 + i] >> 4]; h += x[t.d[63 + i] & 15]; } } setState("bank", h.c_str()); }
    void uiFileBrowserSelected(const char* f) override {
        if (!f) return;
        if (saving) { auto e = patchToSyx(pat); std::string n = f; if (n.size() < 4 || n.substr(n.size() - 4) != ".syx") n += ".syx"; std::ofstream o(NATIVE_PATH(n), std::ios::binary); o.write((const char*)&e[0], e.size()); msg = o ? "Gesichert" : "Speichern fehlgeschlagen"; }
        else load(f);
        repaint();
    }
    void load(const char* f) { std::ifstream i(NATIVE_PATH(f), std::ios::binary); std::vector<uint8_t> b((std::istreambuf_iterator<char>(i)), {}); auto p = parseSyx(b.data(), b.size()); if (p.empty()) { msg = "Keine Ion-Patches in dieser Datei"; return; } if (p.size() > 512) p.resize(512); bank = p; cur = 0; storeBank(); apply(bank[0]); msg = std::to_string(p.size()) + (p.size() == 1 ? " Patch geladen" : " Patches geladen"); }

    // ---- drawing
    void txt(float x, float y, const char* s, float sz, Color c, int al) { if (!s || !*s) return; fontSize(sz); fillColor(c); textAlign(al); text(x, y, s, nullptr); }
    void clipTxt(float x, float y, float w, const char* s, float sz, Color c, int al) { save(); intersectScissor(al & ALIGN_CENTER ? x - w / 2 : x, y - sz, w, sz * 2); txt(x, y, s, sz, c, al); restore(); }
    std::string disp(int p) const { if (p == pFxE && pat.v[pFxType] != 6) return pat.v[p] ? "Dreieck" : "Sinus"; if (p == kNumPatch) { char b[16]; snprintf(b, sizeof b, "%+.1f dB", outDb); return b; } return display(kParams[p], pat.v[p]); }
    void onNanoDisplay() override {
        const float s = getWidth() / W; scale(s, s); fontFace(NANOVG_DEJAVU_SANS_TTF);
        beginPath(); rect(0, 0, W, H); fillColor(paper); fill();
        txt(14, 25, "KATION", 24, ink, ALIGN_LEFT | ALIGN_MIDDLE); txt(128, 28, "v0.3", 11, dim, ALIGN_LEFT | ALIGN_MIDDLE);
        beginPath(); roundedRect(226, 8, 288, 34, 4); fillColor(lcd); fill();
        char b[64]; if (bank.size()) snprintf(b, sizeof b, "%03d / %03d", cur + 1, (int)bank.size()); else snprintf(b, sizeof b, "Patch");
        txt(238, 25, b, 11, Color(lcdT, lcd, 0.35f), ALIGN_LEFT | ALIGN_MIDDLE); snprintf(b, sizeof b, "%s%s", pat.name().c_str(), dirty ? " *" : ""); clipTxt(318, 25, 190, b, 17, lcdT, ALIGN_LEFT | ALIGN_MIDDLE);
        for (auto& q : btn) { beginPath(); roundedRect(q.x, q.y, q.w, q.h, 4); fillColor(card); fill(); strokeColor(line); strokeWidth(1); stroke(); txt(q.x + q.w / 2, q.y + q.h / 2, q.t, 12, ink, ALIGN_CENTER | ALIGN_MIDDLE); }
        std::string info = msg; if (hot >= 0) { int p = ctl[hot].pid; info = std::string(p == kNumPatch ? "Master" : kParams[p].name) + ":  " + disp(p); }
        clipTxt(872, 25, 354, info.c_str(), 13, hot >= 0 ? ink : dim, ALIGN_LEFT | ALIGN_MIDDLE);
        for (auto& q : sec) { beginPath(); roundedRect(q.x, q.y, q.w, q.h, 5); fillColor(card); fill(); strokeColor(line); strokeWidth(1); stroke(); txt(q.x + 8, q.y + 12, q.title, 10.5f, blue, ALIGN_LEFT | ALIGN_MIDDLE); }
        for (int i = 0; i < 2; ++i) drawFilter(20 + i * 332, 258, 150, i ? 50 : 86, i);
        for (int i = 0; i < 3; ++i) drawEnv(20 + i * 408, 394, 290, 40, i);
        drawTrack();
        for (size_t i = 0; i < ctl.size(); ++i) drawCtl(ctl[i], (int)i == hot || (int)i == drag);
        if (popup >= 0) drawPopup();
    }
    void drawCtl(const Ctl& c, bool h) {
        std::string d = disp(c.pid);
        if (c.k == KNOB) { float cx = c.x + c.w / 2, cy = c.y + 17, r = 13; float a0 = 0.75f * (float)M_PI, sp = 1.5f * (float)M_PI, t = (val(c.pid) - mn(c.pid)) / (mx(c.pid) - mn(c.pid)); bool bi = mn(c.pid) < 0; float z = bi ? (0 - mn(c.pid)) / (mx(c.pid) - mn(c.pid)) : 0;
            beginPath(); arc(cx, cy, r + 2.5f, a0, a0 + sp, CW); strokeColor(line); strokeWidth(2.5f); stroke();
            if (std::fabs(t - z) > 0.002f) { beginPath(); arc(cx, cy, r + 2.5f, a0 + sp * std::min(t, z), a0 + sp * std::max(t, z), CW); strokeColor(acc); strokeWidth(2.5f); stroke(); }
            beginPath(); circle(cx, cy, r - 1.5f); fillColor(h ? blue : ink); fill(); float a = a0 + sp * t; beginPath(); moveTo(cx + std::cos(a) * 4, cy + std::sin(a) * 4); lineTo(cx + std::cos(a) * (r - 3), cy + std::sin(a) * (r - 3)); strokeColor(card); strokeWidth(2); stroke();
            if (c.label) txt(cx, c.y + 40, c.label, 9.5f, ink, ALIGN_CENTER | ALIGN_MIDDLE); txt(cx, c.y + 51, d.c_str(), 8.5f, dim, ALIGN_CENTER | ALIGN_MIDDLE);
        } else { if (c.label) txt(c.x, c.y - 7, c.label, 9, dim, ALIGN_LEFT | ALIGN_MIDDLE); bool off = c.k == SEL && pat.v[c.pid] == 0 && c.pid >= pM1 && c.pid < pTrkIn;
            beginPath(); roundedRect(c.x, c.y, c.w, c.h, 3); fillColor(h ? Color(blue, card, 0.8f) : paper); fill(); strokeColor(h ? blue : line); strokeWidth(1); stroke();
            if (c.k == NUM) { float t = val(c.pid) / 1000.f; if (t != 0) { float m = c.x + c.w / 2; beginPath(); rect(t > 0 ? m : m + t * c.w / 2, c.y + c.h - 3, std::fabs(t) * c.w / 2, 2); fillColor(acc); fill(); } clipTxt(c.x + c.w / 2, c.y + c.h / 2, c.w - 4, d.c_str(), 9.5f, val(c.pid) == 0 ? dim : ink, ALIGN_CENTER | ALIGN_MIDDLE); }
            else clipTxt(c.x + 5, c.y + c.h / 2 + 0.5f, c.w - 8, d.c_str(), 10, off ? dim : ink, ALIGN_LEFT | ALIGN_MIDDLE); }
    }
    void drawFilter(float x, float y, float w, float h, int i) { // sketch of the response, not a measurement
        beginPath(); rect(x, y + 8, w, h); fillColor(lcd); fill(); save(); intersectScissor(x, y + 8, w, h); int ty = kFilterModel[pat.v[pFType1 + i]]; float fc = i && pat.v[pF2Mode] ? pat.v[pFreq1] / 1023.f + pat.v[pF2Ofs] / 997.f : pat.v[pFreq1 + i] / 1023.f, r = pat.v[pRes1 + i] / 100.f;
        beginPath(); for (int k = 0; k <= 100; ++k) { float u = k / 100.f, o = (u - fc) * 9.966f, g = 0; float f = std::exp2(o); auto lp = [&](int n) { return -10 * std::log10(1 + std::pow(f, 2.f * n)); }; auto hp = [&](int n) { return -10 * std::log10(1 + std::pow(f, -2.f * n)); }; float pk = 20 * r * std::exp(-o * o * 14);
            switch (ty) { case 0: break; case 1: case 5: case 7: g = lp(4) + pk - 8 * r * (ty != 7) * (o < 0); break; case 2: g = lp(2) + pk; break; case 6: g = lp(3) + pk - 8 * r * (o < 0); break; case 8: g = lp(8) + pk; break; case 4: g = hp(2) + pk; break; case 9: g = hp(4) + pk; break;
                case 3: g = -20 * std::log10(1 + std::fabs(f - 1 / f) * (1 + 3 * r)) + pk * 0.5f; break; case 11: g = -40 * std::log10(1 + std::fabs(f - 1 / f) * (0.7f + 2 * r)); break; case 10: { float f2 = f / 2; g = 10 * std::log10(1 / (1 + 6 * (f - 1 / f) * (f - 1 / f)) + 1 / (1 + 6 * (f2 - 1 / f2) * (f2 - 1 / f2))); break; }
                case 12: g = 20 * std::log10(0.03f + std::fabs(std::cos(8 * std::atan(f)))); break; case 13: case 14: case 15: case 16: g = 20 * std::log10(0.05f + std::fabs(ty == 16 ? std::sin((float)M_PI * f) : std::cos((float)M_PI * f))) + 6 * r; if (f > 16) g = -3; break;
                case 17: case 18: case 19: for (int q = 0; q < (ty == 19 ? 5 : 3); ++q) { float m = 0.35f + q * (ty == 19 ? 0.09f : 0.15f) + 0.12f * fc; g = std::max(g, 24 * std::exp(-(u - m) * (u - m) * 1500)); } g -= 24; break; case 20: g = -10 * std::log10(1 + std::pow(std::fabs(o) / (2.2f - 1.9f * r), 6.f)); break; }
            float py = y + 8 + h * 0.3f - g / 48.f * h; if (k) lineTo(x + w * u, py); else moveTo(x, py); }
        strokeColor(lcdT); strokeWidth(1.6f); stroke(); restore(); }
    void drawEnv(float x, float y, float w, float h, int i) { int b = pE1 + 13 * i; const int* v = pat.v + b; beginPath(); rect(x, y, w, h); fillColor(lcd); fill(); auto cv = [](float t, int s) { const float k = 5, n = 1 / (1 - std::exp(-k)); return s == 0 ? t : s == 1 ? (1 - std::exp(-k * t)) * n : (std::exp(k * (t - 1)) - std::exp(-k)) * n; };
        float a = v[eAtk] / 255.f, d = v[eDec] / 255.f, st = 0.6f, r = std::min(v[eRel], 255) / 255.f; float u = (w - 8) / 3.6f; float z = i ? y + h / 2 : y + h - 3, A = i ? h / 2 - 3 : h - 6; float su = v[eSus] / 100.f; float xx = x + 4; beginPath(); moveTo(xx, z); for (int k = 1; k <= 24; ++k) lineTo(xx + u * a * k / 24, z - A * cv(k / 24.f, v[eAsl])); xx += u * a; for (int k = 1; k <= 24; ++k) lineTo(xx + u * d * k / 24, z - A * (1 + (su - 1) * cv(k / 24.f, v[eDsl]))); xx += u * d; float s2 = v[eStm] >= 256 ? su : su * 0.35f; lineTo(xx + u * st, z - A * s2); xx += u * st; for (int k = 1; k <= 24; ++k) lineTo(xx + u * r * k / 24, z - A * s2 * (1 - cv(k / 24.f, v[eRsl]))); strokeColor(lcdT); strokeWidth(1.6f); stroke(); }
    void drawTrack() { beginPath(); rect(TX, TY + 4, TW, TH); fillColor(lcd); fill(); float cw = TW / 33.f; for (int i = 0; i < 33; ++i) { float v = pat.v[pTrk0 + i] / 100.f, m = TY + 4 + TH / 2; beginPath(); rect(TX + i * cw + 1, v > 0 ? m - v * TH / 2 : m, cw - 2, std::max(1.f, std::fabs(v) * TH / 2)); fillColor(i == 16 ? acc : lcdT); fill(); } }
    void openPopup(int c) { popup = c; popHot = -1; int n = kParams[ctl[c].pid].max + 1; prows = std::min(n, 30); pcols = (n + prows - 1) / prows; pch = 19; pcw = n > 30 ? 122 : std::max(ctl[c].w, 128.f); float pw = pcw * pcols, ph = pch * prows; px0 = std::min(ctl[c].x, W - pw - 8); py0 = ctl[c].y + ctl[c].h + 2; if (py0 + ph > H - 6) py0 = std::max(6.f, H - 6 - ph); }
    void drawPopup() { const Param& p = kParams[ctl[popup].pid]; beginPath(); roundedRect(px0 - 3, py0 - 3, pcw * pcols + 6, pch * prows + 6, 4); fillColor(card); fill(); strokeColor(ink); strokeWidth(1.2f); stroke();
        for (int i = 0; i <= p.max; ++i) { float x = px0 + (i / prows) * pcw, y = py0 + (i % prows) * pch; bool sel = i == pat.v[ctl[popup].pid]; if (i == popHot || sel) { beginPath(); rect(x, y, pcw, pch); fillColor(i == popHot ? blue : line); fill(); } clipTxt(x + 7, y + pch / 2 + 0.5f, pcw - 10, itemAt(p.items, i).c_str(), 11, i == popHot ? card : ink, ALIGN_LEFT | ALIGN_MIDDLE); } }

    // ---- input
    int hit(double x, double y) const { for (int i = (int)ctl.size() - 1; i >= 0; --i) { auto& c = ctl[i]; if (x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) return i; } return -1; }
    int popIdx(double x, double y) const { int cx = (int)std::floor((x - px0) / pcw), r = (int)std::floor((y - py0) / pch); if (cx < 0 || cx >= pcols || r < 0 || r >= prows) return -1; int i = cx * prows + r; return i <= kParams[ctl[popup].pid].max ? i : -1; }
    void trackSet(double x, double y) { int i = (int)std::floor((x - TX) / (TW / 33.)); if (i < 0 || i > 32) return; float v = (float)(100 - (y - TY - 4) / TH * 200); int p = pTrk0 + i; editParameter(p, true); setv(p, v); editParameter(p, false); }
    bool onMouse(const MouseEvent& e) override { double s = getWidth() / (double)W, x = e.pos.getX() / s, y = e.pos.getY() / s;
        if (e.button != 1) return false;
        if (!e.press) { if (drag >= 0) { editParameter(ctl[drag].pid, false); drag = -1; repaint(); } trkDrag = 0; return true; }
        if (popup >= 0) { int i = popIdx(x, y), p = ctl[popup].pid; if (i >= 0) { editParameter(p, true); setv(p, (float)i); editParameter(p, false); } popup = -1; repaint(); return true; }
        for (auto& b : btn) if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) { click(b.id); return true; }
        if (x >= TX && x < TX + TW && y >= TY + 4 && y < TY + 4 + TH) { trkDrag = 1; trackSet(x, y); return true; }
        int i = hit(x, y); if (i < 0) return false; auto& c = ctl[i];
        if (c.k == SEL) { const Param& q = kParams[c.pid]; if (!q.items) { editParameter(c.pid, true); setv(c.pid, pat.v[c.pid] ? 0.f : 1.f); editParameter(c.pid, false); } else if (q.max == 1) { editParameter(c.pid, true); setv(c.pid, 1.f - pat.v[c.pid]); editParameter(c.pid, false); } else openPopup(i); repaint(); return true; }
        static uint lastT = 0; static int lastI = -1; if (lastI == i && e.time - lastT < 350) { editParameter(c.pid, true); setv(c.pid, c.pid == kNumPatch ? 0.f : kParams[c.pid].def); editParameter(c.pid, false); lastI = -1; return true; } lastT = e.time; lastI = i;
        drag = i; dragY = y; dragV = val(c.pid); editParameter(c.pid, true); repaint(); return true; }
    bool onMotion(const MotionEvent& e) override { double s = getWidth() / (double)W, x = e.pos.getX() / s, y = e.pos.getY() / s;
        if (popup >= 0) { int i = popIdx(x, y); if (i != popHot) { popHot = i; repaint(); } return true; }
        if (trkDrag) { trackSet(x, y); return true; }
        if (drag >= 0) { int p = ctl[drag].pid; double k = (mx(p) - mn(p)) / (e.mod & kModifierShift ? 1400. : 170.); dragV += (dragY - y) * k; dragV = std::max<double>(mn(p), std::min<double>(mx(p), dragV)); dragY = y; setv(p, (float)dragV); return true; }
        int i = hit(x, y); if (i != hot) { hot = i; repaint(); } return false; }
    bool onScroll(const ScrollEvent& e) override { double s = getWidth() / (double)W; if (popup >= 0) return true; int i = hit(e.pos.getX() / s, e.pos.getY() / s); if (i < 0) return false; int p = ctl[i].pid; float d = e.delta.getY() > 0 ? 1.f : -1.f, r = mx(p) - mn(p); float st = p == kNumPatch ? 0.5f : (ctl[i].k == SEL || r < 60 || (e.mod & kModifierShift)) ? 1.f : std::round(r / 60); editParameter(p, true); setv(p, val(p) + d * st); editParameter(p, false); return true; }
    void click(int id) { msg.clear(); switch (id) { case 1: case 2: if (bank.size()) { int n = (int)bank.size(); cur = ((cur < 0 ? 0 : cur + (id == 1 ? -1 : 1)) + n) % n; apply(bank[cur]); } break;
            case 3: case 4: { saving = id == 4; FileBrowserOptions o; o.saving = saving; o.title = saving ? "Patch als SysEx sichern" : "Ion-Patches laden (.syx)"; std::string dn = pat.name() + ".syx"; if (saving) o.defaultName = dn.c_str(); openFileBrowser(o); break; }
            case 5: apply(Patch()); break; } repaint(); }
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KationUI)
};
UI* createUI() { return new KationUI(); }
END_NAMESPACE_DISTRHO
