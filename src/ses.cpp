// ses.cpp — fizige dayali ses sentezi
//
// Ses, hoparlore saniyede 44100 kez gonderilen sayilardan (ornek) olusur.
// raylib, ses kartinin tamponu bosaldikca 'sesUret' fonksiyonumuzu cagirir ve yeni ornekler ister.
// ONEMLI: bu cagri oyun dongusunden degil, AYRI BIR IS PARCACIGINDAN (audio thread) gelir.
// Oyun dongusunden gelen degerleri bu yuzden std::atomic ile aktariyoruz.
//
// MOTOR SESI NASIL OLUSUR?
//   Gercek motor sesi sinus dalgasi degildir. Her silindirde yakit patlar; her patlama egzoza
//   kisa, gurultulu bir basinc darbesi gonderir. Bu darbeler egzoz borusunda yankilanir
//   (rezonans) ve susturucu yuksek frekanslari yutar (alcak geciren filtre).
//   4 silindirli, 4 zamanli motor: her krank turunda 2 patlama -> saniyede devir/30 patlama.
//   Silindirler birbirinin tam aynisi olmadigi icin darbeler hafif farkli: motorun "karakteri".
//
// LASTIK SESI NASIL OLUSUR?
//   Kayan lastik yola yapisip kayar (stick-slip). Bu titresim ~1 kHz civarinda dar bir bantta
//   toplanir: gurultuyu dar bant geciren filtreden gecirince "cigilik" elde edilir.
#include "ses.h"
#include "raylib.h"
#include "raymath.h"
#include <atomic>
#include <cmath>

static const float ORNEK_HIZI = 44100.0f;
static AudioStream akis;
static bool acik = true;

// ---- oyun dongusu yazar, ses is parcacigi okur ----
static std::atomic<float> hedefDevir{ 850.0f };
static std::atomic<float> hedefYuk{ 0.0f };
static std::atomic<float> hedefLastik{ 0.0f };
static std::atomic<float> hedefHiz{ 0.0f };

// ---- yardimcilar ----
static unsigned int tohum = 12345;
static float gurultu() {                       // -1..1 beyaz gurultu (is parcacigi icin kendi uretecimiz)
    tohum = tohum * 1664525u + 1013904223u;
    return (tohum >> 8) / 8388608.0f - 1.0f;
}

// Durum degiskenli filtre (state variable filter): ayni anda alcak, bant ve yuksek geciren cikis verir.
// 'kesim' Hz cinsinden, 'sonum' kucukse filtre o frekansta "cinlar" (rezonans).
struct Filtre {
    float alcak = 0.0f, bant = 0.0f;
    void isle(float giris, float kesim, float sonum) {
        float f = 2.0f * sinf(PI * fminf(kesim, 6000.0f) / ORNEK_HIZI);
        alcak += f * bant;
        float yuksek = giris - alcak - sonum * bant;
        bant += f * yuksek;
    }
};

// ---- sadece ses is parcacigi dokunur ----
static float devir = 850.0f, yuk = 0.0f, lastik = 0.0f, hiz = 0.0f;
static float oncekiDevir = 850.0f;

// motor
static float atesSayaci = 0.0f;               // bir sonraki patlamaya ne kadar kaldi (0..1)
static float atesAraligi = 1.0f;              // bu patlamanin araligi (titresimle biraz oynar)
static int silindir = 0;
static const float SILINDIR_FARKI[4] = { 1.00f, 0.86f, 1.08f, 0.93f };   // her silindir biraz farkli
static float darbe = 0.0f;                    // son patlamanin sonumlenen enerjisi
static float darbeSonum = 0.99f;
static float temelFaz = 0.0f;
static Filtre egzoz, govde, emme;
static float dcGiris = 0.0f, dcCikis = 0.0f;  // sabit (DC) bileseni temizleyen filtrenin hafizasi

// lastik
static Filtre cigilik1, cigilik2, surtunme;
static float kaymaYuruyus = 0.0f;             // cigiligin perdesinin yavasca gezinmesi
static float tanecik = 0.0f;                  // yapis-kay titresimi

// yol ve ruzgar
static Filtre yolFiltre, ruzgarFiltre;

static float motorOrnegi() {
    // 1) Patlama zamanlamasi: saniyede devir/30 patlama
    float frekans = devir / 30.0f;
    atesSayaci += frekans / ORNEK_HIZI;
    if (atesSayaci >= atesAraligi) {
        atesSayaci -= atesAraligi;
        // Rolantide motor daha duzensiz calisir (titresim), yuksek devirde daha duzgun
        float duzensizlik = Lerp(0.06f, 0.01f, Clamp(devir / 4000.0f, 0.0f, 1.0f));
        atesAraligi = 1.0f + duzensizlik * gurultu();

        // Patlamanin siddeti: gaza basinca guclu, gaz kesikken zayif
        float siddet = (0.50f + 0.50f * yuk) * SILINDIR_FARKI[silindir] * (1.0f + 0.12f * gurultu());
        darbeSonum = expf(-1.0f / (0.0035f * ORNEK_HIZI));     // ~3.5 ms'de soner

        // Gaz aniden kesilince, yuksek devirde egzozda yanmamis yakit patlar ("pat pat")
        bool devirDusuyor = devir < oncekiDevir - 0.5f;
        if (yuk < 0.05f && devir > 3500.0f && devirDusuyor && gurultu() > 0.93f) {
            siddet = 2.2f;
            darbeSonum = expf(-1.0f / (0.009f * ORNEK_HIZI));  // daha uzun, daha kalin patlama
        }
        darbe = fmaxf(darbe, siddet);
        silindir = (silindir + 1) % 4;
    }
    darbe *= darbeSonum;

    // 2) Uyarim: patlama darbesi gurultulu bir basinc dalgasidir
    float uyarim = darbe * (0.6f + 0.4f * gurultu());

    // 3) Egzoz: susturucu alcak geciren filtre; acik gazda ve yuksek devirde daha parlak
    float kesim = 140.0f + devir * 0.10f + yuk * 450.0f;
    egzoz.isle(uyarim, kesim, 0.55f);
    // Egzoz borusunun sabit rezonansi (~95 Hz): sese "govde" ve derinlik verir
    govde.isle(uyarim, 95.0f, 0.25f);
    // Emme hissi: yuksek frekansli hisirti, gaza ve devire bagli
    emme.isle(gurultu(), 2600.0f, 0.8f);

    // temel ton: patlama frekansinda zayif bir alt ton (motor bloğunun titresimi)
    temelFaz = fmodf(temelFaz + 2.0f * PI * frekans / ORNEK_HIZI, 2.0f * PI);

    float ses = 1.6f * egzoz.alcak + 0.9f * govde.bant + 0.12f * sinf(temelFaz)
              + emme.bant * 0.05f * yuk * (devir / 6500.0f);

    // 4) Sabit bileseni (DC) at: hoparlor zarinin bir yone itili kalmasini onler
    float dc = ses - dcGiris + 0.995f * dcCikis;
    dcGiris = ses;
    dcCikis = dc;

    // seviye: yuksek devirde ve gazda daha gur
    return dc * (0.80f + 0.25f * yuk) * (0.80f + 0.30f * devir / 6500.0f);
}

static float lastikOrnegi() {
    if (lastik < 0.001f) {                     // kayma yokken filtreleri yavasca sondur
        cigilik1.alcak *= 0.99f; cigilik1.bant *= 0.99f;
        cigilik2.alcak *= 0.99f; cigilik2.bant *= 0.99f;
        return 0.0f;
    }
    float g = gurultu();

    // perde yavasca gezinir (kayma yuzeyi surekli degisiyor), kayma artinca yukselir
    kaymaYuruyus = kaymaYuruyus * 0.9997f + 0.0003f * gurultu() * 120.0f;
    float merkez = 850.0f + 450.0f * lastik + 6.0f * kaymaYuruyus + 4.0f * hiz;

    // yapis-kay titresimi: ses saniyede onlarca kez dalgalanir
    tanecik += (gurultu() - tanecik) * 0.012f;
    float dalgalanma = 0.5f + 0.5f * Clamp(tanecik * 5.0f, -1.0f, 1.0f);

    cigilik1.isle(g, merkez, 0.06f);            // dar bant: tonlu cigilik
    cigilik2.isle(g, merkez * 1.95f, 0.12f);    // ust harmonik
    surtunme.isle(g, 450.0f, 1.0f);             // genis bantli surtunme hisirtisi

    float siddet = powf(lastik, 1.5f);
    return siddet * dalgalanma * (0.30f * cigilik1.bant + 0.12f * cigilik2.bant)
         + 0.10f * siddet * surtunme.alcak;
}

static float yolOrnegi() {
    float oran = Clamp(hiz / 30.0f, 0.0f, 1.0f);
    yolFiltre.isle(gurultu(), 180.0f + 200.0f * oran, 1.2f);     // lastigin asfalttaki ugultusu
    ruzgarFiltre.isle(gurultu(), 700.0f, 1.4f);                 // ruzgar
    return 0.07f * oran * yolFiltre.alcak + 0.035f * oran * oran * ruzgarFiltre.bant;
}

static void sesUret(void* tampon, unsigned int adet) {
    short* ornekler = (short*)tampon;
    float hD = hedefDevir.load(), hY = hedefYuk.load(), hL = hedefLastik.load(), hH = hedefHiz.load();

    for (unsigned int i = 0; i < adet; i++) {
        // ani sicramalar "tik" sesi yapar: degerlere ornek ornek yumusakca yaklas
        oncekiDevir = devir;
        devir += (hD - devir) * 0.002f;
        yuk += (hY - yuk) * 0.003f;
        lastik += (hL - lastik) * 0.0015f;
        hiz += (hH - hiz) * 0.001f;

        float toplam = motorOrnegi() + lastikOrnegi() + yolOrnegi();
        toplam = tanhf(toplam * 1.3f) * 0.85f;       // yumusak kirpma: sert bozulma yerine dogal doygunluk
        ornekler[i] = (short)(toplam * 30000.0f);
    }
}

void sesBaslat() {
    akis = LoadAudioStream((unsigned int)ORNEK_HIZI, 16, 1);   // 44100 Hz, 16 bit, mono
    SetAudioStreamCallback(akis, sesUret);                    // fonksiyon isaretcisi (function pointer)
    PlayAudioStream(akis);
}

void sesGuncelle(float d, float y, float l, float h) {
    hedefDevir.store(d);
    hedefYuk.store(y);
    hedefLastik.store(l);
    hedefHiz.store(fabsf(h));
}

void sesAcKapat() {
    acik = !acik;
    SetAudioStreamVolume(akis, acik ? 1.0f : 0.0f);
}

bool sesAcikMi() { return acik; }

void sesKapat() {
    UnloadAudioStream(akis);
}
