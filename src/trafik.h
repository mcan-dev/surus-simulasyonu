// trafik.h — pistte kendi basina dolasan araclar
#pragma once
#include "dunya.h"

struct TrafikAraci {
    float t = 0.0f;             // pist uzerindeki ilerleme (nokta indeksi cinsinden, ondalikli)
    float serit = 0.0f;         // orta cizgiden yana uzaklik (m)
    int gidis = 1;              // +1: pist yonunde, -1: ters yonde
    float istenenHiz = 0.0f;    // m/s
    float hiz = 0.0f;           // m/s
    float bekleme = 0.0f;       // carpismadan sonra surucu fren yapip bekler (s)
    float hasar = 0.0f;
    float tekerDonus = 0.0f;    // tekerleklerin yuvarlanma acisi (radyan)         // 0-100, trafik araclari da hasar aliyor
    Color renk = WHITE;
    Vector3 konum = { 0.0f, 0.0f, 0.0f };
    float aci = 0.0f;           // radyan
};

void pisteYerlestir(const Pist& p, TrafikAraci& tr);
std::vector<TrafikAraci> trafikOlustur(const Pist& p);
void trafigiGuncelle(std::vector<TrafikAraci>& liste, const Pist& p, const Arac& oyuncu, float dt);
std::vector<Engel> trafikEngelleri(const std::vector<TrafikAraci>& liste);

// iki aracin carpismasi (momentum korunumu). Darbe hizini (m/s) dondurur, carpisma yoksa 0.
float aracCarpismasi(Arac& oyuncu, TrafikAraci& tr, const CarpismaBilgisi& c);
