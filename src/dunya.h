// dunya.h — pist, agaclar, engeller, carpisma ve yaris kurallari
#pragma once
#include "ortak.h"
#include "arac.h"

struct Pist {
    std::vector<Vector3> noktalar;
    std::vector<Vector3> yanlar;   // her noktada yola dik birim vektor
};

struct Agac {
    Vector3 konum;
    float boy;
    Color renk;
};

// carpisilabilecek her cisim yerde bir daire olarak
struct Engel {
    Vector3 konum;
    float yaricap;
};

struct CarpismaBilgisi {
    bool var = false;
    Vector3 nokta = { 0.0f, 0.0f, 0.0f };   // carpmanin oldugu yer (dunya)
    float yanYer = 0.0f;                    // engel arabanin neresinde: + sol, - sag
    int engelNo = -1;                       // listedeki kacinci engele carpildi
    Vector3 normal = { 0.0f, 0.0f, 0.0f };  // carpma yonu, engelden arabaya dogru birim vektor
    float derinlik = 0.0f;                  // ne kadar ic ice gecmisler (m)
};

struct YarisDurumu {
    int sonrakiKontrol = 1;
    int tur = 0;
    float turSuresi = 0.0f;
    float sonTur = -1.0f;
    float enIyiTur = -1.0f;
    bool basladi = false;
    float mesajSuresi = 0.0f;
};

Pist pistOlustur();
float pisteMesafe(Vector3 konum, const Pist& pist);
Arac baslangicOlustur(const Pist& pist);
std::vector<Agac> agaclariOlustur(int adet, const Pist& pist);
std::vector<Engel> engelleriOlustur(const std::vector<Agac>& agaclar, const Pist& pist);
CarpismaBilgisi carpismaBul(const Arac& a, const std::vector<Engel>& engeller);
void yarisiGuncelle(YarisDurumu& y, const Arac& a, const Girdi& g, const Pist& pist, float dt);
