// trafik.cpp
#include "trafik.h"

void pisteYerlestir(const Pist& p, TrafikAraci& tr) {
    int N = (int)p.noktalar.size();
    int i = (int)floorf(tr.t);
    float kesir = tr.t - i;                    // iki nokta arasinda ne kadar ilerlemis (0..1)
    int j = (i + 1) % N;

    Vector3 merkez = Vector3Lerp(p.noktalar[i], p.noktalar[j], kesir);
    Vector3 yan = Vector3Normalize(Vector3Lerp(p.yanlar[i], p.yanlar[j], kesir));
    tr.konum = Vector3Add(merkez, Vector3Scale(yan, tr.serit));

    Vector3 d = Vector3Subtract(p.noktalar[j], p.noktalar[i]);
    tr.aci = atan2f(d.x, d.z);
    if (tr.gidis < 0) tr.aci += PI;
}

std::vector<TrafikAraci> trafikOlustur(const Pist& p) {
    const Color renkler[10] = { BLUE, DARKGREEN, ORANGE, PURPLE, GOLD,
                                SKYBLUE, DARKBLUE, BEIGE, LIME, PINK };
    std::vector<TrafikAraci> liste;
    for (int k = 0; k < 10; k++) {
        TrafikAraci tr;
        bool ayniYon = (k < 6);
        tr.t = 20.0f + k * 17.0f;
        tr.gidis = ayniYon ? 1 : -1;
        tr.serit = ayniYon ? 2.5f : -2.5f;
        tr.istenenHiz = 10.0f + (k % 4) * 3.0f;      // 36-79 km/sa
        tr.hiz = tr.istenenHiz;
        tr.renk = renkler[k];
        pisteYerlestir(p, tr);
        liste.push_back(tr);
    }
    return liste;
}

void trafigiGuncelle(std::vector<TrafikAraci>& liste, const Pist& p, const Arac& oyuncu, float dt) {
    int N = (int)p.noktalar.size();

    for (TrafikAraci& tr : liste) {
        Vector3 ileri = { sinf(tr.aci), 0.0f, cosf(tr.aci) };

        auto ondeMi = [&](Vector3 diger) {
            Vector3 fark = Vector3Subtract(diger, tr.konum);
            float onde = Vector3DotProduct(fark, ileri);
            float yanda = fabsf(fark.x * ileri.z - fark.z * ileri.x);
            return onde > 0.0f && onde < 15.0f && yanda < 2.0f;
        };

        // hasarli arac daha yavas gider, hurdaysa ancak surunur
        float hedefHiz = tr.istenenHiz * (1.0f - 0.6f * tr.hasar / 100.0f);
        if (tr.hasar >= 100.0f) hedefHiz = 3.0f;

        if (ondeMi(oyuncu.konum)) hedefHiz = 0.0f;
        for (const TrafikAraci& diger : liste) {
            if (&diger != &tr && ondeMi(diger.konum)) {
                hedefHiz = fminf(hedefHiz, diger.hiz);
            }
        }

        // carpismadan sonra surucu fren yapar. Arac aninda durmaz, darbenin hiziyla bir sure kayar.
        float ivme = (hedefHiz < tr.hiz) ? 10.0f : 3.0f;
        if (tr.bekleme > 0.0f) {
            tr.bekleme -= dt;
            hedefHiz = 0.0f;
            ivme = 6.0f;                               // panik freni
        }

        float fark = hedefHiz - tr.hiz;
        tr.hiz += Clamp(fark, -ivme * dt, ivme * dt);

        int i = (int)floorf(tr.t);
        float parcaUzunlugu = Vector3Distance(p.noktalar[i], p.noktalar[(i + 1) % N]);
        tr.t += tr.gidis * tr.hiz * dt / parcaUzunlugu;
        if (tr.t >= N) tr.t -= N;
        if (tr.t < 0.0f) tr.t += N;

        tr.tekerDonus = fmodf(tr.tekerDonus + tr.hiz / TEKER_YARICAP * dt, 2.0f * PI);
        pisteYerlestir(p, tr);
    }
}

std::vector<Engel> trafikEngelleri(const std::vector<TrafikAraci>& liste) {
    std::vector<Engel> engeller;
    const float yerelZ[3] = { -1.5f, 0.0f, 1.5f };
    for (const TrafikAraci& tr : liste) {
        for (float z : yerelZ) {
            engeller.push_back({ donustur(tr.konum, tr.aci, { 0.0f, 0.0f, z }), 1.0f });
        }
    }
    return engeller;
}

// iki aracin carpismasi
// Fizik: iki cisim carpisinca toplam momentum korunur (m1*v1 + m2*v2 sabit kalir).
// Kutleler esit kabul edildi (ikisi de ~1400 kg binek araba).
float aracCarpismasi(Arac& a, TrafikAraci& tr, const CarpismaBilgisi& c) {
    const float ESNEKLIK = 0.3f;     // 0: yapisip kalirlar, 1: bilardo topu gibi tam seker
    Vector3 n = c.normal;            // carpma yonu: trafik aracindan bize dogru

    // 1) Ic ice gecmeyi coz: bizi carpma yonunde tam derinlik kadar disari it.
    //    (Carpilan araci pist uzerinde geri itmek, arkadan carpismada onu bizim icimize sokar.)
    a.konum = Vector3Add(a.konum, Vector3Scale(n, c.derinlik + 0.01f));

    // 2) Hizlari vektor yap (araclar kendi baktiklari yone gidiyor)
    Vector3 ileriBen = { sinf(a.yon), 0.0f, cosf(a.yon) };
    Vector3 ileriO   = { sinf(tr.aci), 0.0f, cosf(tr.aci) };
    Vector3 vBen = Vector3Scale(ileriBen, a.hiz);
    Vector3 vO   = Vector3Scale(ileriO, tr.hiz);

    // 3) Yaklasma hizi: bagil hizin carpma yonundeki bileseni.
    //    Pozitifse zaten uzaklasiyoruz, darbe yok (ayni carpismayi her karede tekrar saymayalim).
    float vn = Vector3DotProduct(Vector3Subtract(vBen, vO), n);
    if (vn >= 0.0f) return 0.0f;

    // 4) Itme (impulse): her iki araca carpma yonunde esit ve ters hiz degisimi
    float degisim = -(1.0f + ESNEKLIK) * vn / 2.0f;
    vBen = Vector3Add(vBen, Vector3Scale(n, degisim));       // biz geriye
    vO   = Vector3Subtract(vO, Vector3Scale(n, degisim));    // o ileriye (arkadan carptiysak)

    // 5) Araclar sadece ileri-geri gidebiliyor (yana kayma modelimizde yok),
    //    bu yuzden yeni hizi her aracin kendi yonune izdusuruyoruz.
    a.hiz  = Vector3DotProduct(vBen, ileriBen);
    tr.hiz = fmaxf(0.0f, Vector3DotProduct(vO, ileriO));     // trafik araci geri gitmez

    // 6) Trafik araci da hasar alir (arac.cpp'deki hasarAl ile ayni formul: hizin karesi)
    float darbe = -vn;
    if (darbe > 2.0f) {
        float oran = darbe / MAX_HIZ;
        tr.hasar = fminf(100.0f, tr.hasar + oran * oran * 60.0f);
        tr.bekleme = 1.5f + tr.hasar / 40.0f;                // agir hasarda daha uzun bekler
    }
    return darbe;
}
