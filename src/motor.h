// motor.h — otomatik vites kutusu ve motor devri
#pragma once
#include "arac.h"

struct Motor {
    int vites = 1;              // 0 = geri (R), 1..5 ileri vitesler
    float devir = 850.0f;       // motor devri (devir/dakika, RPM)
    float vitesBekleme = 0.0f;  // vites degisirken gazin kisa sure kesildigi an (s)
};

const float RALANTI = 850.0f;    // motor calisir ama arac durur
const float KESICI = 6500.0f;    // motorun cikabilecegi en yuksek devir

void motoruGuncelle(Motor& m, const Arac& a, const Girdi& g, float dt);
float motorYuku(const Motor& m, const Girdi& g);   // 0..1: motor ne kadar zorlaniyor (ses icin)
const char* vitesYazisi(const Motor& m);           // "R", "1", "2"...
