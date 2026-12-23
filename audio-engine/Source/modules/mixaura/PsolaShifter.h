#pragma once
// Pitch shifter TD-PSOLA em tempo real, sincronizado ao periodo detectado.
//
// Por que PSOLA e nao phase vocoder: para voz monofonica, o PSOLA desloca a
// periodicidade (F0) mantendo cada grao (= resposta do trato vocal) intacto,
// entao os FORMANTES SAO PRESERVADOS naturalmente, sem envelope espectral
// estimado, com latencia menor e sem o "phasiness"/metalico do vocoder.
//
// Funcionamento: graos Hann de 2T (T = periodo de analise) sao lidos em
// marcas de analise espacadas de T e somados (overlap-add) em marcas de
// sintese espacadas de T/ratio. Com ratio = 1 a reconstrucao e identidade
// (Hann a 50% soma 1). A soma das janelas e acumulada e usada para
// normalizar o ganho durante transicoes de periodo (sem "bombeamento").
//
// Latencia fixa = setLatency(D), exige D >= 2 * periodo maximo + 2.
// Nenhuma alocacao em process().
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace mixaura {

class PsolaShifter {
public:
    void allocate(int ringSizePow2, int maxPeriodSamples) {
        size = ringSizePow2;
        mask = (int64_t) size - 1;
        maxT = maxPeriodSamples;
        in.assign((size_t) size, 0.0f);
        acc.assign((size_t) size, 0.0f);
        wsum.assign((size_t) size, 0.0f);
        inEpoch.assign((size_t) size, 0u);
        slotEpoch.assign((size_t) size, 0u);
        window.resize(kWindowSize + 1);
        for (int i = 0; i <= kWindowSize; ++i) {
            const double u = (double) i / kWindowSize * 2.0 - 1.0; // -1..1
            window[(size_t) i] = (float) (0.5 * (1.0 + std::cos(3.14159265358979323846 * u)));
        }
    }

    void setLatency(int samples) { latency = samples; }

    // Reset logico O(1): invalida os slots por geracao, sem limpar vetores
    // grandes na thread de audio durante a troca LIVE/STUDIO.
    void reset() {
        ++generation;
        if (generation == 0) {
            std::fill(inEpoch.begin(), inEpoch.end(), 0u);
            std::fill(slotEpoch.begin(), slotEpoch.end(), 0u);
            generation = 1;
        }
        w = 0; nextSynth = 0.0; anaMark = 0.0; lastDry = 0.0f;
        ratioSlow = 1.0f;
    }

    // Sinal original atrasado exatamente pela latencia (para bypass alinhado).
    float delayedDry() const { return lastDry; }

    float process(float x, float periodSamples, float ratio) {
        const size_t wi = (size_t) (w & mask);
        in[wi] = x;
        inEpoch[wi] = generation;
        const int64_t t = w - latency; // instante de saida
        const int T = std::clamp((int) std::lround(periodSamples), 16, maxT);
        const float invT = 1.0f / (float) T;
        ratioSlow += (std::clamp(ratio, 0.5f, 2.0f) - ratioSlow) * kRatioSmooth;
        const float synthesisRatio = std::clamp(ratioSlow, 0.5f, 2.0f);

        while (nextSynth <= (double) (t + T)) {
            // Marca de analise = ultima marca <= marca de sintese (permite latencia 2T).
            // Marcas avancam exatamente um periodo detectado: graos coerentes em fase.
            // (Alinhamento a picos glotais foi testado e medido PIOR em notas agudas.)
            while (anaMark + T <= nextSynth) anaMark += T;
            const int64_t s = (int64_t) std::llround(nextSynth);
            const int64_t c = (int64_t) std::llround(anaMark);
            const int lo = (int) std::max<int64_t>(-(T - 1), t - s + 1); // nunca escreve atras da leitura
            const int hi = (int) std::min<int64_t>(T - 1, w - c);        // nunca le o futuro
            for (int k = lo; k <= hi; ++k) {
                // Interpolacao linear da janela: evita quantizacao da envoltoria
                // quando o periodo muda continuamente durante vibrato/portamento.
                const float windowPos = std::clamp((k * invT + 1.0f) * 0.5f * kWindowSize,
                                                   0.0f, (float) kWindowSize);
                const int wi = (int) windowPos;
                const int wi1 = std::min(wi + 1, kWindowSize);
                const float wf = windowPos - (float) wi;
                const float wv = window[(size_t) wi] +
                                 (window[(size_t) wi1] - window[(size_t) wi]) * wf;
                const size_t si = (size_t) ((s + k) & mask);
                if (slotEpoch[si] != generation) {
                    acc[si] = 0.0f;
                    wsum[si] = 0.0f;
                    slotEpoch[si] = generation;
                }
                const size_t source = (size_t) ((c + k) & mask);
                const float sample = inEpoch[source] == generation ? in[source] : 0.0f;
                acc[si] += sample * wv;
                wsum[si] += wv;
            }
            nextSynth += (double) T / (double) synthesisRatio;
        }

        const size_t ri = (size_t) (t & mask);
        const bool validSlot = slotEpoch[ri] == generation;
        const float y = validSlot ? acc[ri] : 0.0f;
        const float ws = validSlot ? wsum[ri] : 0.0f;
        acc[ri] = 0.0f;
        wsum[ri] = 0.0f;
        slotEpoch[ri] = 0u;
        lastDry = inEpoch[ri] == generation ? in[ri] : 0.0f;
        ++w;
        // Normalize the overlap-add where a grain contributes, then crossfade
        // continuously to latency-aligned dry audio as coverage approaches zero.
        // A hard `ws > epsilon` switch creates a discontinuity at grain edges
        // (especially when period/ratio changes), which can be heard as clicks.
        // `coverage` is bounded so overlapping windows above unity do not boost
        // the wet signal; normalization still uses the actual accumulated sum.
        const float coverage = std::clamp(ws, 0.0f, 1.0f);
        const float wetNormalized = ws > 1e-6f ? y / ws : lastDry;
        return lastDry + (wetNormalized - lastDry) * coverage;
    }

private:
    static constexpr int kWindowSize = 4096;
    static constexpr float kRatioSmooth = 0.0025f;
    std::vector<float> in, acc, wsum, window;
    std::vector<uint32_t> inEpoch, slotEpoch;
    uint32_t generation = 0;
    int size = 0, maxT = 1024, latency = 0;
    int64_t mask = 0, w = 0;
    double nextSynth = 0.0, anaMark = 0.0;
    float lastDry = 0.0f;
    float ratioSlow = 1.0f;
};

} // namespace mixaura
