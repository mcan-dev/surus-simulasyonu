// arac.h — oyuncunun araci: durum, girdi, hasar ve fizik
#pragma once
#include "ortak.h"

struct Arac {
    Vector3 konum = { 0.0f, 0.0f, 0.0f };
    float yon = 0.0f;               // radyan; 0 = +Z yonune bakiyor
    float hiz = 0.0f;               // m/s
    float direksiyonKonumu = 0.0f;  // sanal direksiyon simidi, -1 (tam sag) .. +1 (tam sol)
    float direksiyonAci = 0.0f;     // on tekerleklerin acisi (radyan, + = sol)
    float tekerDonus = 0.0f;        // tekerleklerin yuvarlanma acisi (radyan)
};

struct Girdi {
    float gaz = 0.0f;               // -1 .. +1
    float direksiyon = 0.0f;        // -1 .. +1 (klavyede sadece -1, 0, +1)
};

struct Hasar {
    float yuzde = 0.0f;         // 0-100
    float sarsinti = 0.0f;      // 0-1: kamera sarsintisinin siddeti
    float flas = 0.0f;          // kirmizi ekran flasinin kalan suresi (s)
    float sonDarbe = 0.0f;      // son darbenin hizi (km/sa)
    float darbeMesaji = 0.0f;   // darbe yazisinin kalan suresi (s)
    float cekme = 0.0f;         // hasarli direksiyonun cekmesi (direksiyon konumu cinsinden, + sol)
};

// Bu fonksiyonlarin GOVDELERI arac.cpp icinde. Burada sadece "boyle fonksiyonlar var" diyoruz (bildirim).
void araciGuncelle(Arac& a, const Girdi& g, const Hasar& h, bool yolda, float hassasiyet, float dt);
float azamiDireksiyonAcisi(float hiz);
void hasarAl(Hasar& h, float darbeHizi, float yanYer);
void hasarZamanlayicilari(Hasar& h, float dt);
Vector3 yereldenDunyaya(const Arac& a, Vector3 yerel);
Vector3 dunyadanYerele(const Arac& a, Vector3 dunya);
