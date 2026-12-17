// cizim.h — ekrana cizilen her sey: 3B sahne, kamera ve gostergeler (HUD)
#pragma once
#include "dunya.h"
#include "trafik.h"
#include "efektler.h"
#include "motor.h"

enum class KameraModu { Takip, Kokpit, Kus };

// modeldeki bir tekerlek parcasi (mesh) ve donme merkezi
struct TekerParcasi {
    int mesh = -1;                          // model.meshes[] icindeki sirasi
    Vector3 merkez = { 0.0f, 0.0f, 0.0f };  // tekerin ortasi (model koordinatlarinda)
    bool on = false;                        // on teker mi (direksiyonla doner)
};

struct ArabaModeli {
    Model model = { 0 };
    bool yuklendi = false;
    float olcek = 1.0f;
    float yerdenYukseklik = 0.0f;
    float aciDuzeltme = 0.0f;
    Vector3 merkez = { 0.0f, 0.0f, 0.0f };
    TekerParcasi tekerler[4];               // modelde ayri teker parcalari varsa
    int tekerSayisi = 0;
    BoundingBox govdeKutusu = { { 0, 0, 0 }, { 0, 0, 0 } };   // fren lambalarinin yeri icin
};

ArabaModeli arabaModeliYukle(const char* dosya);
const char* zamanYazisi(float saniye);

// 3B sahne
void zemindekileriCiz(const Pist& pist, const std::vector<Agac>& agaclar);
void izleriCiz(const LastikIzleri& iz);
void agaclariCiz(const std::vector<Agac>& agaclar);
void kapilariCiz(const Pist& pist, const YarisDurumu& y);
void arabaModeliCiz(const ArabaModeli& m, const Arac& a, const Hasar& h, bool frende);
void kutuArabaCiz(const Arac& a, const Hasar& h);
void trafigiCiz(const std::vector<TrafikAraci>& liste, const ArabaModeli& m);
void parcaciklariCiz(const std::vector<Parcacik>& p);

// kamera
void kamerayiAyarla(Camera3D& kamera, const Arac& a, KameraModu mod, float dt);
Camera3D sarsintiEkle(Camera3D k, float sarsinti);

// 2B gostergeler
void kokpitCiz(const Arac& a, const Hasar& h, const Motor& motor);
void yarisBilgisiCiz(const YarisDurumu& y);
void hasarGostergesiCiz(const Hasar& h);
void miniHaritaCiz(const Pist& p, const Arac& a, const std::vector<TrafikAraci>& trafik);
