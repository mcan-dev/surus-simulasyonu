// efektler.cpp
#include "efektler.h"
#include <algorithm>        // std::remove_if

void kivilcimSac(std::vector<Parcacik>& p, Vector3 nokta, float darbeHizi) {
    int adet = 10 + (int)(darbeHizi * 2.0f);
    for (int i = 0; i < adet; i++) {
        Vector3 v = { rastgele(-5.0f, 5.0f), rastgele(1.0f, 6.0f), rastgele(-5.0f, 5.0f) };
        float omur = rastgele(0.3f, 0.8f);
        Color renk = (GetRandomValue(0, 1) == 0) ? ORANGE : YELLOW;
        p.push_back({ nokta, v, omur, omur, 0.08f, renk, false });
    }
}

// herhangi bir aracin kaputundan duman (oyuncu ve trafik ayni fonksiyonu kullanir)
void kaputDumani(std::vector<Parcacik>& p, Vector3 konum, float aci, float hasarYuzde, float dt) {
    if (hasarYuzde < 35.0f) return;
    float oran = (hasarYuzde - 35.0f) / 65.0f;
    float saniyedeKac = 5.0f + 35.0f * oran;
    if (rastgele(0.0f, 1.0f) < saniyedeKac * dt) {
        Vector3 kaput = donustur(konum, aci, { rastgele(-0.4f, 0.4f), 0.9f, 1.6f });
        Vector3 v = { rastgele(-0.3f, 0.3f), rastgele(1.0f, 1.8f), rastgele(-0.3f, 0.3f) };
        float omur = rastgele(1.5f, 2.5f);
        Color renk = (oran > 0.6f) ? DARKGRAY : GRAY;
        p.push_back({ kaput, v, omur, omur, 0.3f, renk, true });
    }
}

void dumanCikar(std::vector<Parcacik>& p, const Arac& a, const Hasar& h, float dt) {
    kaputDumani(p, a.konum, a.yon, h.yuzde, dt);
}

void parcaciklariGuncelle(std::vector<Parcacik>& p, float dt) {
    for (Parcacik& q : p) {
        q.konum = Vector3Add(q.konum, Vector3Scale(q.hiz, dt));
        if (q.duman) {
            q.boyut += 0.6f * dt;
            q.hiz.y += 0.3f * dt;
        } else {
            q.hiz.y -= 9.81f * dt;
            if (q.konum.y < 0.0f) {
                q.konum.y = 0.0f;
                q.hiz.y *= -0.3f;
            }
        }
        q.omur -= dt;
    }
    p.erase(std::remove_if(p.begin(), p.end(),
                           [](const Parcacik& q) { return q.omur <= 0.0f; }),
            p.end());
}

Sound carpmaSesiOlustur() {
    const int ORNEK_HIZI = 22050;
    const int ADET = ORNEK_HIZI * 6 / 10;
    short* veri = (short*)MemAlloc(ADET * sizeof(short));

    for (int i = 0; i < ADET; i++) {
        float t = (float)i / ADET;
        float zarf = (1.0f - t) * (1.0f - t);
        float gurultu = rastgele(-1.0f, 1.0f);
        float gumbur = sinf(2.0f * PI * 55.0f * i / ORNEK_HIZI);
        veri[i] = (short)(30000.0f * zarf * (0.7f * gurultu + 0.3f * gumbur));
    }

    Wave dalga = { 0 };
    dalga.frameCount = ADET;
    dalga.sampleRate = ORNEK_HIZI;
    dalga.sampleSize = 16;
    dalga.channels = 1;
    dalga.data = veri;

    Sound ses = LoadSoundFromWave(dalga);
    UnloadWave(dalga);
    return ses;
}
