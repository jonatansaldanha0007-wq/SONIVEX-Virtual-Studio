#pragma once
// Biblioteca de presets de fabrica do MixAura AT 007.
// Nomes em portugues. Presets de "Estilos" (Matue, Teto, WIU, Will) sao INSPIRADOS na estetica sonora percebida em gravacoes
// publicas associadas a esses artistas/estilos. NAO sao configuracoes oficiais,
// privadas ou exatas dos artistas.
//
// Logica dos valores (ver README):
//  - Retune: 0-3 ms = efeito eletronico evidente; 5-10 ms = firme (funk/trap);
//    15-35 ms = correcao musical; 45-60 ms = natural.
//  - Flex Tune alto preserva inflexoes intencionais; 0 = trava em todas as notas.
//  - Humanize alto deixa notas longas respirarem; baixo = notas "presas".
//  - Natural Vibrato: 50 = vibrato original, < 50 reduz, 0 remove (som "reto").
//  - Tracking: menor = deteccao mais exigente (menos falsos positivos em
//    respiracoes/ruido), maior = aceita vozes soprosas/roucas.
//  - Hard Tune forca retune 0, flex 0 e vibrato 0 no motor.
// A preservacao de formantes e intrinseca ao TD-PSOLA e vale para todos.
#include <array>

namespace mixaura {

struct PresetDef {
    const char* name;
    const char* category;
    float retuneMs, amount, flexTune, humanize, vibrato, tracking; // amount..tracking em %
    int mode; // 0 = Natural, 1 = Hard Tune
};

inline constexpr std::array<PresetDef, 50> kPresets { {
    // Todos os presets mantem correção audível. Os nomes e a ordem são preservados.
    // Retune em ms; amount/flex/humanize/vibrato/tracking em %.
    { "Auto-Tune Natural",             "Correcao",  8.0f, 100.0f, 12.0f,  5.0f, 25.0f, 58.0f, 0 },
    { "Auto-Tune Voz Natural",         "Correcao",  7.0f, 100.0f, 10.0f,  5.0f, 25.0f, 60.0f, 0 },
    { "Auto-Tune Suave",               "Correcao",  6.0f, 100.0f,  8.0f,  4.0f, 22.0f, 58.0f, 0 },
    { "Auto-Tune Equilibrado",         "Correcao",  5.0f, 100.0f,  6.0f,  3.0f, 18.0f, 60.0f, 0 },
    { "Auto-Tune Vocal Profissional",  "Correcao",  5.0f, 100.0f,  6.0f,  3.0f, 18.0f, 65.0f, 0 },
    { "Auto-Tune Forte",               "Correcao",  2.5f, 100.0f,  3.0f,  1.0f, 12.0f, 50.0f, 0 },
    { "Auto-Tune Rapido",              "Correcao",  1.5f, 100.0f,  2.0f,  0.0f,  8.0f, 55.0f, 0 },
    { "Auto-Tune Melodico",            "Efeito",    2.0f, 100.0f,  3.0f,  1.0f, 10.0f, 50.0f, 0 },
    { "Auto-Tune Pesado",              "Efeito",    0.5f, 100.0f,  0.0f,  0.0f,  0.0f, 50.0f, 0 },
    { "Auto-Tune Trap Pesado",         "Efeito",    0.0f, 100.0f,  0.0f,  0.0f,  0.0f, 45.0f, 1 },
    { "Auto-Tune Funk",                "Efeito",    3.0f, 100.0f,  4.0f,  1.0f, 12.0f, 55.0f, 0 },
    { "Auto-Tune Funk Melodico",       "Efeito",    4.0f, 100.0f,  5.0f,  2.0f, 15.0f, 60.0f, 0 },
    { "Matuê • Trap",               "Estilos",   0.5f, 100.0f,  0.0f,  0.0f,  5.0f, 45.0f, 0 },
    { "Teto • Trap",                "Estilos",   1.0f, 100.0f,  1.0f,  0.0f,  8.0f, 50.0f, 0 },
    { "WIU • Trap",                 "Estilos",   2.0f, 100.0f,  3.0f,  1.0f, 12.0f, 55.0f, 0 },
    { "Will • Funk",                "Estilos",   3.5f, 100.0f,  6.0f,  2.5f, 17.0f, 62.0f, 0 },
    { "Mix Aura Autotune 100%",         "SONIVEX",   0.0f, 100.0f,  0.0f,  0.0f,  0.0f,100.0f, 1 },
    { "Veigh • Trap",               "Estilos",   2.0f, 100.0f,  3.0f,  1.0f, 12.0f, 58.0f, 0 },
    { "KayBlack • Trap",            "Estilos",   4.0f, 100.0f,  5.0f,  2.0f, 18.0f, 62.0f, 0 },
    { "Orochi • Trap",              "Estilos",   3.0f, 100.0f,  4.0f,  1.0f, 14.0f, 58.0f, 0 },
    { "Oruam • Trap",               "Estilos",   1.5f, 100.0f,  2.0f,  0.0f,  8.0f, 52.0f, 0 },
    { "MC Cabelinho • Rap/Trap",        "Estilos",   5.0f, 100.0f,  7.0f,  3.0f, 20.0f, 68.0f, 0 },
    { "L7NNON • Rap",              "Estilos",   5.0f, 100.0f,  7.0f,  3.0f, 18.0f, 68.0f, 0 },
    { "Filipe Ret • Rap",          "Estilos",   7.0f, 100.0f,  9.0f,  4.5f, 24.0f, 72.0f, 0 },
    { "MC Poze • Funk",              "Estilos",   1.0f, 100.0f,  1.0f,  0.0f,  8.0f, 52.0f, 0 },
    { "Sidoka • Trap",              "Estilos",   0.5f, 100.0f,  0.0f,  0.0f,  5.0f, 48.0f, 0 },
    { "TZ da Coronel • Trap",        "Estilos",   2.5f, 100.0f,  4.0f,  1.2f, 13.0f, 57.0f, 0 },
    { "Xamã • Rap",                "Estilos",   6.0f, 100.0f,  8.0f,  4.0f, 22.0f, 72.0f, 0 },
    { "Alee • Trap",                "Estilos",   3.0f, 100.0f,  4.0f,  2.0f, 15.0f, 58.0f, 0 },
    { "Hungria • Rap",             "Estilos",   7.5f, 100.0f,  9.0f,  4.5f, 25.0f, 74.0f, 0 },
    { "Vibrato Natural Preservado",    "Vibrato",   5.0f, 100.0f,  8.0f,  3.0f, 45.0f, 72.0f, 0 },
    { "Voz Natural Quase Sem Tune",    "Vibrato",   8.0f, 100.0f, 12.0f,  5.0f, 35.0f, 72.0f, 0 },
    { "Vibrato Reduzido",              "Vibrato",   3.0f, 100.0f,  4.0f,  1.0f,  8.0f, 65.0f, 0 },
    { "Vocal Pop Melodico",            "Correcao",  4.0f, 100.0f,  5.0f,  2.0f, 18.0f, 65.0f, 0 },
    { "Trap Melodico Suave",           "Correcao",  3.0f, 100.0f,  4.0f,  2.0f, 15.0f, 62.0f, 0 },
    { "MC Ryan SP • Funk",           "Estilos",      1.2f, 100.0f,  1.5f,  0.3f,  5.0f, 52.0f, 0 },
    { "MC IG • Funk",                "Estilos",      0.7f, 100.0f,  0.5f,  0.2f,  3.0f, 48.0f, 0 },
    { "MC Livinho • Funk",           "Estilos",      5.5f, 100.0f,  8.0f,  5.0f, 30.0f, 72.0f, 0 },
    { "MC Hariel • Funk",            "Estilos",      4.5f, 100.0f,  6.0f,  3.0f, 18.0f, 64.0f, 0 },
    { "MC Lele JP • Funk",           "Estilos",      1.0f, 100.0f,  1.0f,  0.5f,  5.0f, 50.0f, 0 },
    { "MC Jacaré • Funk",            "Estilos",      1.8f, 100.0f,  2.2f,  0.7f,  7.0f, 54.0f, 0 },
    { "Derxan • Drill",               "Estilos",     1.2f, 100.0f,  1.5f,  0.5f,  4.0f, 50.0f, 0 },
    { "Major RD • Drill",             "Estilos",     2.2f, 100.0f,  3.0f,  1.0f,  9.0f, 56.0f, 0 },
    // Dois perfis adicionais, com objetivos diferentes e parametros proprios.
    { "Vocal Studio Polido",          "Correcao", 8.0f, 100.0f, 12.0f,  5.0f, 32.0f, 68.0f, 0 },
    { "Trap Melodico Moderno",        "Estilos",   1.8f, 100.0f,  2.5f,  0.8f,  9.0f, 56.0f, 0 },
    // Banco dedicado a efeito robótico extremo. HardTune quantiza a altura;
    // tracking varia para adaptar a detecção a vozes limpas, soprosas e roucas.
    // A intenção é um timbre eletrônico firme, sem cortes, estalos ou saltos de oitava.
    { "ROBÓTICO EXTREMO • Trap",       "Robótico",   0.1f, 100.0f,  0.0f,  0.0f,  0.0f, 38.0f, 1 },
    { "ROBÓTICO • Funk",               "Robótico",   0.3f, 100.0f,  0.0f,  0.0f,  0.0f, 58.0f, 1 },
    { "ROBÓTICO • Drill",               "Robótico",   0.6f, 100.0f,  0.0f,  0.0f,  0.0f, 65.0f, 1 },
    { "ROBÓTICO • Voz Limpa",           "Robótico",   1.0f, 100.0f,  0.0f,  0.0f,  0.0f, 78.0f, 1 },
    { "ROBÓTICO • Rap",                 "Robótico",   2.0f, 100.0f,  0.0f,  0.0f,  0.0f, 88.0f, 1 },
} };

} // namespace mixaura
