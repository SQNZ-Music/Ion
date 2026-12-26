// Prueft das Patchformat und den Klangkern: test PATCH.syx ...
#include <cstdio>
#include <fstream>
#include <iterator>
#include "../src/Engine.h"
using namespace kation;
typedef std::vector<uint8_t> Bytes;
static int fails = 0;
static void check(bool ok, const char* what) { if (!ok) { ++fails; printf("FEHLER: %s\n", what); } }

int main(int argc, char** argv) {
    // Jeder Patch: 434 Bytes, gueltige Pruefsumme, Ziel Edit-Speicher Part A, verlustfreier Durchlauf
    for (int i = 1; i < argc; ++i) {
        std::ifstream f(argv[i], std::ios::binary); Bytes b((std::istreambuf_iterator<char>(f)), {});
        auto p = parseSyx(b.data(), b.size()); check(b.size() == 434 && p.size() == 1, argv[i]); if (p.empty()) continue;
        const uint8_t* d = p[0].d; uint32_t c = (uint32_t)d[15] << 24 | d[16] << 16 | d[17] << 8 | d[18];
        check(c == patchChecksum(d + 63), "Pruefsumme"); check(d[4] == 4 && d[6] == 0, "Ziel ist nicht der Edit-Speicher"); check(patchToSyx(p[0]) == b, "Durchlauf");
    }
    // Zwei Parameter duerfen sich kein Bit teilen
    std::vector<int> used(378 * 8, 0);
    for (auto& q : kParams) for (int k = 0; k < (q.enc == S16 ? 2 : 1); ++k) for (int t = 0; t < 8; ++t) if (q.enc != BITS || (q.mask >> t & 1)) check(++used[(q.off + k) * 8 + t] == 1, q.id);
    // Jeder Filtertyp bei voller Resonanz: hoerbar, begrenzt, danach still
    static Engine e; std::vector<float> l(4800), r(4800);
    for (int ty = 0; ty <= 20; ++ty) {
        Patch p; p.set(pFType1, ty); p.set(pFreq1, 579); p.set(pRes1, 100); for (int k = 0; k < kNumPatch; ++k) e.setParam(k, p.v[k]);
        e.panic(); e.noteOn(60, 100); float pk = 0; for (int k = 0; k < 10; ++k) { e.process(nullptr, nullptr, &l[0], &r[0], 4800); for (float x : l) pk = std::max(pk, std::fabs(x)); }
        char m[48]; snprintf(m, sizeof m, "Filtertyp %d, Spitze %.3f", ty, pk); check(pk > 0.001f && pk < 8.f, m);
        e.noteOff(60, 64); for (int k = 0; k < 10; ++k) e.process(nullptr, nullptr, &l[0], &r[0], 4800); check(e.activeVoices() == 0, "Stimme bleibt haengen");
    }
    printf("%d Patches, %d Fehler\n", argc - 1, fails); return fails != 0;
}
