// cizim.h — ekrana cizilen her sey: 3B sahne, kamera ve gostergeler (HUD)
#pragma once
#include "dunya.h"
#include "trafik.h"
#include "efektler.h"

enum class KameraModu { Takip, Kokpit, Kus };

struct ArabaModeli {
    Model model = { 0 };
    bool yuklendi = false;
    float olcek = 1.0f;
    float yerdenYukseklik = 0.0f;
    float aciDuzeltme = 0.0f;
    Vector3 merkez = { 0.0f, 0.0f, 0.0f };
};

ArabaModeli arabaModeliYukle(const char* dosya);
const char* zamanYazisi(float saniye);

// 3B sahne
void zemindekileriCiz(const Pist& pist, const std::vector<Agac>& agaclar);
void agaclariCiz(const std::vector<Agac>& agaclar);
void kapilariCiz(const Pist& pist, const YarisDurumu& y);
void arabaModeliCiz(const ArabaModeli& m, const Arac& a, const Hasar& h);
void kutuArabaCiz(const Arac& a, const Hasar& h);
void trafigiCiz(const std::vector<TrafikAraci>& liste, const ArabaModeli& m);
void parcaciklariCiz(const std::vector<Parcacik>& p);

// kamera
void kamerayiAyarla(Camera3D& kamera, const Arac& a, KameraModu mod, float dt);
Camera3D sarsintiEkle(Camera3D k, float sarsinti);

// 2B gostergeler
void kokpitCiz(const Arac& a, const Hasar& h);
void yarisBilgisiCiz(const YarisDurumu& y);
void hasarGostergesiCiz(const Hasar& h);
void miniHaritaCiz(const Pist& p, const Arac& a, const std::vector<TrafikAraci>& trafik);
