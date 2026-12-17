// efektler.h — kivilcim, duman ve carpma sesi
#pragma once
#include "arac.h"
#include <deque>

struct Parcacik {
    Vector3 konum;
    Vector3 hiz;
    float omur;      // kalan omur (s)
    float maxOmur;   // baslangictaki omur (s)
    float boyut;
    Color renk;
    bool duman;      // true: duman (yukselir, buyur), false: kivilcim (duser)
};

// lastik izi: yerde kalan kisa bir cizgi parcasi
struct IzParcasi {
    Vector3 bas;
    Vector3 son;
    float omur;      // kalan sure (s); azaldikca iz soluklasir
};

struct LastikIzleri {
    std::deque<IzParcasi> parcalar;
    Vector3 oncekiSol = { 0.0f, 0.0f, 0.0f };   // arka tekerlerin bir onceki karedeki yeri
    Vector3 oncekiSag = { 0.0f, 0.0f, 0.0f };
    bool izSuruyor = false;                     // bir onceki karede de iz birakiyor muyduk
};

const float IZ_OMRU = 25.0f;

float kaymaSiddeti(const Arac& a, const Girdi& g, bool yolda);    // 0..1: lastikler ne kadar zorlaniyor
void lastikIzleriGuncelle(LastikIzleri& iz, const Arac& a, float kayma, float dt);
void kivilcimSac(std::vector<Parcacik>& p, Vector3 nokta, float darbeHizi);
void kaputDumani(std::vector<Parcacik>& p, Vector3 konum, float aci, float hasarYuzde, float dt);
void dumanCikar(std::vector<Parcacik>& p, const Arac& a, const Hasar& h, float dt);
void parcaciklariGuncelle(std::vector<Parcacik>& p, float dt);
Sound carpmaSesiOlustur();
