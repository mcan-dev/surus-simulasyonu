// motor.cpp
#include "motor.h"

// Her vitesin dislisi: motor kac tur donunce tekerlek 1 tur doner (diferansiyelden once).
// Dusuk viteste oran buyuk: motor hizli doner, araba yavas gider ama guclu ceker.
// Azami hizimiz 108 km/sa oldugu icin oranlar kisa secildi: 5 vitesin hepsi kullanilsin
// (yaklasik 35, 55, 75, 95 km/sa'te vites atar).
static const float VITES_ORANI[6] = { 5.0f, 5.5f, 3.5f, 2.56f, 2.02f, 1.3f };   // [0] = geri
static const float SON_ORAN = 4.1f;          // diferansiyel
static const float YUKARI_DEVIR = 5800.0f;   // bu devrin ustunde bir ust vitese gec
static const float ASAGI_DEVIR = 2200.0f;    // bu devrin altinda bir alt vitese in

void motoruGuncelle(Motor& m, const Arac& a, const Girdi& g, float dt) {
    // tekerlegin dakikadaki tur sayisi: hiz / cevre * 60
    float tekerDevri = fabsf(a.hiz) / (2.0f * PI * TEKER_YARICAP) * 60.0f;

    // geri vites: arac geri gidiyorsa R, ileri gitmeye baslayinca 1
    if (a.hiz < -0.3f) m.vites = 0;
    else if (m.vites == 0) m.vites = 1;

    // otomatik vites: devir cok yukselince ust vitese, cok dusunce alt vitese
    if (m.vites >= 1) {
        float d = tekerDevri * VITES_ORANI[m.vites] * SON_ORAN;
        if (d > YUKARI_DEVIR && m.vites < 5) {
            m.vites++;
            m.vitesBekleme = 0.25f;
        } else if (d < ASAGI_DEVIR && m.vites > 1) {
            m.vites--;
        }
    }
    m.vitesBekleme = fmaxf(0.0f, m.vitesBekleme - dt);

    float bagliDevir = tekerDevri * VITES_ORANI[m.vites] * SON_ORAN;

    // Debriyaj: cok yavasken motor tekerlere tam bagli degil (kayar).
    // Dururken gaza basinca motor bosta bagirir, hizlandikca tekerlerin devrine oturur.
    float kavrama = Clamp(fabsf(a.hiz) / 3.0f, 0.0f, 1.0f);
    float bosDevir = RALANTI + fabsf(g.gaz) * 2200.0f;
    float hedef = Lerp(bosDevir, fmaxf(bagliDevir, RALANTI), kavrama);
    hedef = Clamp(hedef, RALANTI, KESICI);

    // devir aninda degil, yumusakca degisir (motorun ataleti)
    m.devir += (hedef - m.devir) * (1.0f - expf(-12.0f * dt));
}

float motorYuku(const Motor& m, const Girdi& g) {
    if (m.vitesBekleme > 0.0f) return 0.0f;      // vites degisirken gaz kesilir
    return fabsf(g.gaz);
}

const char* vitesYazisi(const Motor& m) {
    if (m.vites == 0) return "R";
    return TextFormat("%d", m.vites);
}
