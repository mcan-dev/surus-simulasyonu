// arac.cpp — arac fizigi ve hasar
#include "arac.h"

// hiza gore tekerleklerin en fazla ne kadar donebilecegi.
// Gercek bir binek araba virajda en fazla ~0.9 g (9 m/s^2) yanal ivme tasiyabilir.
// Klavyeyle surus rahat olsun diye daha yuksek bir deger secildi (oyun hissi).
// Bisiklet modelinde yanal ivme = v^2 / R ve R = L / tan(aci)  =>  tan(aci) = L * a / v^2
float azamiDireksiyonAcisi(float hiz) {
    const float EN_BUYUK = 35.0f * DEG2RAD;       // dururken tekerlekler 35 dereceye kadar doner
    const float YANAL_IVME = 27.0f;               // m/s^2, tutunma siniri (gercekci deger: 9)
    float v2 = hiz * hiz;
    if (v2 < 0.01f) return EN_BUYUK;
    return fminf(EN_BUYUK, atanf(DINGIL_MESAFESI * YANAL_IVME / v2));
}

void araciGuncelle(Arac& a, const Girdi& g, const Hasar& h, bool yolda, float hassasiyet, float dt) {
    const float IVME = 8.0f;
    float surtunme = yolda ? 1.5f : 6.0f;

    // hasar arttikca azami hiz duser; tamamen hasarliysa arac ancak surunur
    float maxHiz = MAX_HIZ * (1.0f - 0.6f * h.yuzde / 100.0f);
    if (h.yuzde >= 100.0f) maxHiz = 3.0f;

    a.hiz += g.gaz * IVME * dt;
    if (a.hiz > 0.0f) a.hiz = fmaxf(0.0f, a.hiz - surtunme * dt);
    else              a.hiz = fminf(0.0f, a.hiz + surtunme * dt);
    a.hiz = Clamp(a.hiz, -8.0f, maxHiz);

    // ---- DIREKSIYON ----
    // Klavye 0 ya da 1 verir. Tusa basinca direksiyon ANINDA donmez,
    // sanal direksiyon simidi saniyede belli bir hizla doner (rampa).
    const float DONUS_HIZI = 1.6f;          // simidin donme hizi (tam tur/sn degil, -1..1 araliginda birim/sn)
    const float KARSI_DONUS = 3.5f;         // ters yone cevirirken daha hizli (refleks)
    const float MERKEZE_DONUS = 2.5f;       // tus birakilinca simit kendiliginden ortalanir

    float hedef = g.direksiyon;
    float oran;
    if (g.direksiyon == 0.0f)                          oran = MERKEZE_DONUS;
    else if (g.direksiyon * a.direksiyonKonumu < 0.0f) oran = KARSI_DONUS;
    else                                               oran = DONUS_HIZI * hassasiyet;

    float fark = hedef - a.direksiyonKonumu;
    a.direksiyonKonumu += Clamp(fark, -oran * dt, oran * dt);

    // simit konumu -> teker acisi; hizli giderken ayni simit konumu daha az aci verir
    float maxAci = fminf(35.0f * DEG2RAD, azamiDireksiyonAcisi(a.hiz) * hassasiyet);
    float simit = Clamp(a.direksiyonKonumu + h.cekme, -1.0f, 1.0f);   // hasarli direksiyon bir yone ceker
    a.direksiyonAci = simit * maxAci;

    // bisiklet modeli: donme hizi = v / L * tan(aci)
    a.yon += (a.hiz / DINGIL_MESAFESI) * tanf(a.direksiyonAci) * dt;

    a.konum.x += sinf(a.yon) * a.hiz * dt;
    a.konum.z += cosf(a.yon) * a.hiz * dt;

    a.tekerDonus += (a.hiz / TEKER_YARICAP) * dt;
    a.tekerDonus = fmodf(a.tekerDonus, 2.0f * PI);
}

void hasarAl(Hasar& h, float darbeHizi, float yanYer) {
    float oran = darbeHizi / MAX_HIZ;                    // 0..1
    float artis = oran * oran * 60.0f;                   // carpma enerjisi hizin karesiyle artar
    h.yuzde = fminf(100.0f, h.yuzde + artis);
    h.sarsinti = fminf(1.0f, h.sarsinti + 0.3f + oran);
    h.flas = 0.25f + 0.5f * oran;
    h.sonDarbe = darbeHizi * 3.6f;
    h.darbeMesaji = 2.0f;

    // Arabanin hangi tarafi carptiysa o taraftaki teker ayari bozulur, araba o tarafa ceker.
    float tarafEtkisi = Clamp(yanYer / 0.9f, -1.0f, 1.0f);   // -1 (sag) .. +1 (sol)
    h.cekme = Clamp(h.cekme + tarafEtkisi * artis * 0.004f, -0.2f, 0.2f);
}

void hasarZamanlayicilari(Hasar& h, float dt) {
    h.sarsinti = fmaxf(0.0f, h.sarsinti - 1.5f * dt);
    h.flas = fmaxf(0.0f, h.flas - dt);
    h.darbeMesaji = fmaxf(0.0f, h.darbeMesaji - dt);
}

Vector3 yereldenDunyaya(const Arac& a, Vector3 yerel) {
    return donustur(a.konum, a.yon, yerel);
}

Vector3 dunyadanYerele(const Arac& a, Vector3 dunya) {
    float c = cosf(a.yon);
    float s = sinf(a.yon);
    float dx = dunya.x - a.konum.x;
    float dz = dunya.z - a.konum.z;
    return { dx * c - dz * s, dunya.y - a.konum.y, dx * s + dz * c };
}
