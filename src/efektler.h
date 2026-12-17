// efektler.h — kivilcim, duman ve carpma sesi
#pragma once
#include "arac.h"

struct Parcacik {
    Vector3 konum;
    Vector3 hiz;
    float omur;      // kalan omur (s)
    float maxOmur;   // baslangictaki omur (s)
    float boyut;
    Color renk;
    bool duman;      // true: duman (yukselir, buyur), false: kivilcim (duser)
};

void kivilcimSac(std::vector<Parcacik>& p, Vector3 nokta, float darbeHizi);
void kaputDumani(std::vector<Parcacik>& p, Vector3 konum, float aci, float hasarYuzde, float dt);
void dumanCikar(std::vector<Parcacik>& p, const Arac& a, const Hasar& h, float dt);
void parcaciklariGuncelle(std::vector<Parcacik>& p, float dt);
Sound carpmaSesiOlustur();
