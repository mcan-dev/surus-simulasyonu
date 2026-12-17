// dunya.cpp
#include "dunya.h"

Pist pistOlustur() {
    Pist p;
    const int N = 200;
    for (int i = 0; i < N; i++) {
        float aci = 2.0f * PI * i / N;
        float r = 150.0f + 35.0f * sinf(3.0f * aci) + 15.0f * cosf(5.0f * aci);
        p.noktalar.push_back({ r * cosf(aci), 0.0f, r * sinf(aci) });
    }
    for (int i = 0; i < N; i++) {
        Vector3 onceki = p.noktalar[(i + N - 1) % N];
        Vector3 sonraki = p.noktalar[(i + 1) % N];
        Vector3 yon = Vector3Normalize(Vector3Subtract(sonraki, onceki));
        p.yanlar.push_back({ -yon.z, 0.0f, yon.x });
    }
    return p;
}

// 'static': bu fonksiyon sadece bu dosyanin icinde gorunur (disariya acilmayan yardimci)
static float noktaParcaMesafesi(Vector2 p, Vector2 a, Vector2 b) {
    Vector2 ab = Vector2Subtract(b, a);
    Vector2 ap = Vector2Subtract(p, a);
    float t = Vector2DotProduct(ap, ab) / Vector2DotProduct(ab, ab);
    t = Clamp(t, 0.0f, 1.0f);
    Vector2 enYakin = Vector2Add(a, Vector2Scale(ab, t));
    return Vector2Distance(p, enYakin);
}

float pisteMesafe(Vector3 konum, const Pist& pist) {
    Vector2 p = { konum.x, konum.z };
    float enKucuk = 1e9f;
    size_t N = pist.noktalar.size();
    for (size_t i = 0; i < N; i++) {
        const Vector3& a = pist.noktalar[i];
        const Vector3& b = pist.noktalar[(i + 1) % N];
        float d = noktaParcaMesafesi(p, { a.x, a.z }, { b.x, b.z });
        if (d < enKucuk) enKucuk = d;
    }
    return enKucuk;
}

Arac baslangicOlustur(const Pist& pist) {
    Vector3 p0 = pist.noktalar[0];
    Vector3 p1 = pist.noktalar[1];
    Arac a;
    a.konum = p0;
    a.yon = atan2f(p1.x - p0.x, p1.z - p0.z);
    return a;
}

std::vector<Agac> agaclariOlustur(int adet, const Pist& pist) {
    const Color tonlar[3] = { { 34, 120, 50, 255 }, { 20, 95, 40, 255 }, { 70, 140, 55, 255 } };
    std::vector<Agac> agaclar;
    SetRandomSeed(42);
    int deneme = 0;
    while ((int)agaclar.size() < adet && deneme < adet * 20) {
        deneme++;
        float x = (float)GetRandomValue(-240, 240);
        float z = (float)GetRandomValue(-240, 240);
        Vector3 konum = { x, 0.0f, z };
        if (pisteMesafe(konum, pist) < YOL_GENISLIGI / 2.0f + 5.0f) {
            continue;
        }
        float boy = (float)GetRandomValue(40, 90) / 10.0f;
        agaclar.push_back({ konum, boy, tonlar[GetRandomValue(0, 2)] });
    }
    return agaclar;
}

std::vector<Engel> engelleriOlustur(const std::vector<Agac>& agaclar, const Pist& pist) {
    std::vector<Engel> engeller;
    for (const Agac& agac : agaclar) {
        engeller.push_back({ agac.konum, AGAC_YARICAP });
    }

    // kontrol kapilarinin direkleri (kapilariCiz ile ayni olculer)
    size_t N = pist.noktalar.size();
    float yan = YOL_GENISLIGI / 2.0f + 2.0f;
    for (int indeks : KONTROL_NOKTALARI) {
        const Vector3& a = pist.noktalar[indeks];
        const Vector3& b = pist.noktalar[(indeks + 1) % N];
        float yon = atan2f(b.x - a.x, b.z - a.z);
        engeller.push_back({ donustur(a, yon, {  yan, 0.0f, 0.0f }), 0.3f });
        engeller.push_back({ donustur(a, yon, { -yan, 0.0f, 0.0f }), 0.3f });
    }
    return engeller;
}

// araba boyu boyunca dizilmis 3 daire (arka, orta, on)
CarpismaBilgisi carpismaBul(const Arac& a, const std::vector<Engel>& engeller) {
    const float ARAC_DAIRE = 1.0f;
    const float yerelZ[3] = { -1.5f, 0.0f, 1.5f };

    CarpismaBilgisi sonuc;
    for (float z : yerelZ) {
        Vector3 daire = yereldenDunyaya(a, { 0.0f, 0.0f, z });
        for (size_t no = 0; no < engeller.size(); no++) {
            const Engel& e = engeller[no];
            float dx = daire.x - e.konum.x;
            float dz = daire.z - e.konum.z;
            float minMesafe = ARAC_DAIRE + e.yaricap;
            if (dx * dx + dz * dz < minMesafe * minMesafe) {
                Vector3 yon = Vector3Normalize({ dx, 0.0f, dz });
                sonuc.var = true;
                sonuc.normal = yon;
                sonuc.derinlik = minMesafe - sqrtf(dx * dx + dz * dz);
                sonuc.nokta = Vector3Add(e.konum, Vector3Scale(yon, e.yaricap));
                sonuc.nokta.y = 0.6f;
                sonuc.yanYer = dunyadanYerele(a, e.konum).x;
                sonuc.engelNo = (int)no;
                return sonuc;
            }
        }
    }
    return sonuc;
}

void yarisiGuncelle(YarisDurumu& y, const Arac& a, const Girdi& g, const Pist& pist, float dt) {
    if (!y.basladi && g.gaz > 0.0f) y.basladi = true;
    if (y.basladi) y.turSuresi += dt;
    if (y.mesajSuresi > 0.0f) y.mesajSuresi -= dt;

    int hedefIndeks = KONTROL_NOKTALARI[y.sonrakiKontrol];
    const Vector3& hedef = pist.noktalar[hedefIndeks];
    float dx = a.konum.x - hedef.x;
    float dz = a.konum.z - hedef.z;

    if (dx * dx + dz * dz < YOL_GENISLIGI * YOL_GENISLIGI) {
        if (y.sonrakiKontrol == 0) {
            y.tur++;
            y.sonTur = y.turSuresi;
            if (y.enIyiTur < 0.0f || y.turSuresi < y.enIyiTur) {
                y.enIyiTur = y.turSuresi;
            }
            y.turSuresi = 0.0f;
            y.mesajSuresi = 3.0f;
        }
        y.sonrakiKontrol = (y.sonrakiKontrol + 1) % (int)KONTROL_NOKTALARI.size();
    }
}
