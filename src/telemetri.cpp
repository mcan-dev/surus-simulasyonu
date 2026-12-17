// telemetri.cpp
#include "telemetri.h"
#include <fstream>          // std::ofstream: dosyaya yazma

void telemetriGuncelle(Telemetri& t, const Arac& a, const Girdi& g, const Hasar& h, const Motor& m,
                       bool yolda, float dt) {
    t.zaman += dt;
    t.mesajSuresi = fmaxf(0.0f, t.mesajSuresi - dt);

    // Her karede degil, sabit araliklarla olc: kare hizi degisse de veri duzenli olur
    t.ornekSayaci -= dt;
    if (t.ornekSayaci > 0.0f) return;
    t.ornekSayaci += ORNEK_ARALIGI;

    Ornek o;
    o.zaman = t.zaman;
    o.x = a.konum.x;
    o.z = a.konum.z;
    o.hizKmSa = a.hiz * 3.6f;
    o.simit = a.direksiyonKonumu;
    o.direksiyonDerece = a.direksiyonAci * RAD2DEG;
    o.gaz = g.gaz;
    o.devir = m.devir;
    o.vites = m.vites;
    o.hasar = h.yuzde;
    o.yolda = yolda;

    t.sonOrnekler.push_back(o);
    while (!t.sonOrnekler.empty() && t.zaman - t.sonOrnekler.front().zaman > GRAFIK_SURESI) {
        t.sonOrnekler.pop_front();             // 10 saniyeden eski olani bastan at
    }
    if (t.kayitta) t.kayit.push_back(o);
}

// CSV: her satir bir olcum, degerler virgulle ayrilmis. Excel, Python (pandas), MATLAB okuyabilir.
static bool csvYaz(const std::string& dosyaAdi, const std::vector<Ornek>& kayit) {
    std::ofstream dosya(dosyaAdi);             // dosyayi ac (varsa ustune yazar)
    if (!dosya.is_open()) return false;

    dosya << "zaman_s,x_m,z_m,hiz_kmsa,simit,teker_aci_derece,gaz,devir_rpm,vites,hasar_yuzde,yolda\n";
    for (const Ornek& o : kayit) {
        dosya << o.zaman << ',' << o.x << ',' << o.z << ',' << o.hizKmSa << ',' << o.simit << ','
              << o.direksiyonDerece << ',' << o.gaz << ',' << o.devir << ',' << o.vites << ',' << o.hasar << ','
              << (o.yolda ? 1 : 0) << '\n';
    }
    return true;
    // fonksiyon bitince 'dosya' yok olur ve destructor'i dosyayi KENDISI kapatir (RAII)
}

void kayitBaslatDurdur(Telemetri& t) {
    if (!t.kayitta) {
        t.kayit.clear();
        t.kayitta = true;
        t.mesaj = "Kayit basladi";
        t.mesajSuresi = 2.0f;
        return;
    }

    t.kayitta = false;
    std::string ad = "surus_kaydi_" + std::to_string(t.dosyaNo) + ".csv";
    if (csvYaz(ad, t.kayit)) {
        t.mesaj = "Kaydedildi: " + ad + " (" + std::to_string(t.kayit.size()) + " satir)";
        t.dosyaNo++;
    } else {
        t.mesaj = "HATA: " + ad + " yazilamadi";
    }
    t.mesajSuresi = 4.0f;
}

// son 10 saniyenin hiz ve direksiyon grafigi
void telemetriCiz(const Telemetri& t) {
    if (t.mesajSuresi > 0.0f) {
        DrawText(t.mesaj.c_str(), 20, 500, 20, DARKBLUE);   // c_str(): std::string -> C yazisi
    }
    if (t.kayitta) {
        bool yanik = fmodf(t.zaman, 1.0f) < 0.6f;          // yanip sonen kayit isareti
        if (yanik) DrawCircle(GetScreenWidth() - 250, 30, 9, RED);
        DrawText(TextFormat("KAYIT %d", (int)t.kayit.size()), GetScreenWidth() - 235, 21, 20, RED);
    }
    if (!t.grafikAcik) return;

    const int X = 20, Y = 340, W = 360, H = 140;
    DrawRectangle(X, Y, W, H, Fade(BLACK, 0.5f));
    DrawLine(X, Y + H / 2, X + W, Y + H / 2, Fade(WHITE, 0.25f));   // direksiyon icin sifir cizgisi
    DrawText("Hiz", X + 6, Y + 4, 16, GREEN);
    DrawText("Direksiyon simidi", X + 50, Y + 4, 16, SKYBLUE);
    DrawText("son 10 sn", X + W - 80, Y + 4, 16, LIGHTGRAY);

    // lambda: (zaman, deger) -> ekran pikseli. deger 0..1 arasina olceklenmis olmali
    auto ekrana = [&](float zaman, float oran) {
        float yas = t.zaman - zaman;                        // ornek kac saniye once alindi
        return Vector2{ X + W - (yas / GRAFIK_SURESI) * W, Y + H - oran * H };
    };

    for (size_t i = 1; i < t.sonOrnekler.size(); i++) {
        const Ornek& o1 = t.sonOrnekler[i - 1];
        const Ornek& o2 = t.sonOrnekler[i];

        float h1 = Clamp(fabsf(o1.hizKmSa) / (MAX_HIZ * 3.6f), 0.0f, 1.0f);
        float h2 = Clamp(fabsf(o2.hizKmSa) / (MAX_HIZ * 3.6f), 0.0f, 1.0f);
        DrawLineEx(ekrana(o1.zaman, h1), ekrana(o2.zaman, h2), 2.0f, GREEN);

        float d1 = 0.5f + 0.5f * o1.simit;                  // -1..+1 -> 0..1 (yukari = sol)
        float d2 = 0.5f + 0.5f * o2.simit;
        DrawLineEx(ekrana(o1.zaman, d1), ekrana(o2.zaman, d2), 2.0f, SKYBLUE);
    }
}
