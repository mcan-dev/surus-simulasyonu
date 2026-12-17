// telemetri.h — surus verisini olcme, grafigini cizme ve CSV dosyasina kaydetme
#pragma once
#include "arac.h"
#include "motor.h"
#include <deque>
#include <string>

// tek bir olcum ani
struct Ornek {
    float zaman;            // s
    float x, z;             // konum (m)
    float hizKmSa;
    float simit;            // surucunun direksiyon simidi -1..1
    float direksiyonDerece; // tekerleklerin gercek acisi
    float gaz;              // -1..1
    float devir;            // motor devri (RPM)
    int vites;              // 0 = geri
    float hasar;            // 0..100
    bool yolda;
};

struct Telemetri {
    std::deque<Ornek> sonOrnekler;   // grafik icin son 10 saniye (bastan silinip sona eklenir)
    std::vector<Ornek> kayit;        // L ile baslatilan kaydin tamami
    bool kayitta = false;
    bool grafikAcik = false;         // G ile acilir
    float zaman = 0.0f;              // simulasyon baslangicindan beri gecen sure
    float ornekSayaci = 0.0f;        // bir sonraki olcume kalan sure
    int dosyaNo = 1;
    std::string mesaj;               // "kaydedildi: ..." gibi bilgi yazisi
    float mesajSuresi = 0.0f;
};

const float ORNEK_ARALIGI = 0.1f;     // saniyede 10 olcum (10 Hz)
const float GRAFIK_SURESI = 10.0f;    // grafikte son kac saniye gorunsun

void telemetriGuncelle(Telemetri& t, const Arac& a, const Girdi& g, const Hasar& h, const Motor& m,
                       bool yolda, float dt);
void kayitBaslatDurdur(Telemetri& t);
void telemetriCiz(const Telemetri& t);
