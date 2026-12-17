// cizim.cpp
#include "cizim.h"
#include "rlgl.h"

const char* zamanYazisi(float saniye) {
    if (saniye < 0.0f) return "-:--.--";
    int dk = (int)(saniye / 60.0f);
    float sn = saniye - dk * 60.0f;
    return TextFormat("%d:%05.2f", dk, sn);
}

ArabaModeli arabaModeliYukle(const char* dosya) {
    ArabaModeli m;
    if (!FileExists(dosya)) {
        return m;
    }
    m.model = LoadModel(dosya);

    BoundingBox kutu = GetModelBoundingBox(m.model);
    float enX = kutu.max.x - kutu.min.x;
    float enZ = kutu.max.z - kutu.min.z;

    m.olcek = ARAC_UZUNLUGU / fmaxf(enX, enZ);
    if (enX > enZ) m.aciDuzeltme = 90.0f;
    m.yerdenYukseklik = -kutu.min.y * m.olcek;
    m.merkez = { (kutu.min.x + kutu.max.x) / 2.0f, 0.0f, (kutu.min.z + kutu.max.z) / 2.0f };

    // Tekerlekleri bul: modelin alt kisminda duran, govdeye gore kucuk parcalar.
    // Isimlere (wheel-front-left...) degil olculere bakiyoruz; baska modellerde de calissin.
    float yukseklik = kutu.max.y - kutu.min.y;
    float boyOrtasi = (kutu.min.z + kutu.max.z) / 2.0f;
    bool govdeBulundu = false;
    for (int i = 0; i < m.model.meshCount; i++) {
        BoundingBox k = GetMeshBoundingBox(m.model.meshes[i]);
        Vector3 orta = Vector3Scale(Vector3Add(k.min, k.max), 0.5f);
        float parcaBoyu = k.max.y - k.min.y;
        bool tekerMi = m.model.meshCount > 1 && m.tekerSayisi < 4 &&
                       parcaBoyu < 0.6f * yukseklik && orta.y < kutu.min.y + 0.45f * yukseklik;
        if (tekerMi) {
            TekerParcasi& t = m.tekerler[m.tekerSayisi++];
            t.mesh = i;
            t.merkez = orta;
            t.on = orta.z > boyOrtasi;          // modelin onu +Z yonunde
        } else if (!govdeBulundu) {
            m.govdeKutusu = k;
            govdeBulundu = true;
        } else {
            m.govdeKutusu.min = Vector3Min(m.govdeKutusu.min, k.min);
            m.govdeKutusu.max = Vector3Max(m.govdeKutusu.max, k.max);
        }
    }
    if (!govdeBulundu) m.govdeKutusu = kutu;

    m.yuklendi = true;
    return m;
}

// ================= CIZIM =================

static void bantCiz(const Pist& p, float d1, float d2, Color renk1, Color renk2) {
    size_t N = p.noktalar.size();
    for (size_t i = 0; i < N; i++) {
        Color renk = (i % 2 == 0) ? renk1 : renk2;
        if (renk.a == 0) continue;

        size_t j = (i + 1) % N;
        Vector3 a1 = Vector3Add(p.noktalar[i], Vector3Scale(p.yanlar[i], d1));
        Vector3 a2 = Vector3Add(p.noktalar[i], Vector3Scale(p.yanlar[i], d2));
        Vector3 b1 = Vector3Add(p.noktalar[j], Vector3Scale(p.yanlar[j], d1));
        Vector3 b2 = Vector3Add(p.noktalar[j], Vector3Scale(p.yanlar[j], d2));
        a1.y = a2.y = b1.y = b2.y = 0.01f;

        DrawTriangle3D(a1, a2, b1, renk);
        DrawTriangle3D(a2, b2, b1, renk);
    }
}

void zemindekileriCiz(const Pist& pist, const std::vector<Agac>& agaclar) {
    const float Y = YOL_GENISLIGI / 2.0f;
    const Color ASFALT = { 68, 68, 72, 255 };
    const Color TOPRAK = { 125, 110, 85, 255 };

    DrawPlane({ 0.0f, 0.0f, 0.0f }, { ZEMIN_BOYUTU, ZEMIN_BOYUTU }, { 60, 130, 50, 255 });

    rlDrawRenderBatchActive();
    rlDisableDepthTest();

    for (const Agac& agac : agaclar) {
        DrawCylinder({ agac.konum.x, 0.0f, agac.konum.z }, 1.8f, 1.8f, 0.01f, 12, Fade(BLACK, 0.25f));
    }
    bantCiz(pist, Y + 1.0f, Y + 2.5f, TOPRAK, TOPRAK);
    bantCiz(pist, -Y - 2.5f, -Y - 1.0f, TOPRAK, TOPRAK);
    bantCiz(pist, -Y, Y, ASFALT, ASFALT);
    bantCiz(pist, Y, Y + 1.0f, RED, WHITE);
    bantCiz(pist, -Y - 1.0f, -Y, RED, WHITE);
    bantCiz(pist, Y - 0.6f, Y - 0.4f, WHITE, WHITE);
    bantCiz(pist, -Y + 0.4f, -Y + 0.6f, WHITE, WHITE);
    bantCiz(pist, -0.12f, 0.12f, WHITE, BLANK);

    rlDrawRenderBatchActive();
    rlEnableDepthTest();
}

// lastik izleri: zemine yapisik ince koyu seritler.
// Yol gibi derinlik testi kapali cizilir (z-fighting olmasin), bu yuzden zeminden hemen sonra cagrilmali.
void izleriCiz(const LastikIzleri& iz) {
    rlDrawRenderBatchActive();
    rlDisableDepthTest();
    for (const IzParcasi& p : iz.parcalar) {
        Vector3 yon = Vector3Subtract(p.son, p.bas);
        if (Vector3LengthSqr(yon) < 1e-6f) continue;
        yon = Vector3Normalize(yon);
        Vector3 yan = Vector3Scale({ -yon.z, 0.0f, yon.x }, 0.12f);    // izin yarim genisligi
        Vector3 a1 = Vector3Add(p.bas, yan), a2 = Vector3Subtract(p.bas, yan);
        Vector3 b1 = Vector3Add(p.son, yan), b2 = Vector3Subtract(p.son, yan);
        a1.y = a2.y = b1.y = b2.y = 0.02f;
        Color renk = Fade(BLACK, 0.55f * p.omur / IZ_OMRU);
        // iki yonde de ciz: ucgenin hangi yuzu yukari bakarsa baksin gorunsun
        DrawTriangle3D(a1, a2, b1, renk);  DrawTriangle3D(b1, a2, a1, renk);
        DrawTriangle3D(a2, b2, b1, renk);  DrawTriangle3D(b1, b2, a2, renk);
    }
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
}

void agaclariCiz(const std::vector<Agac>& agaclar) {
    for (const Agac& agac : agaclar) {
        float x = agac.konum.x;
        float z = agac.konum.z;
        float govde = agac.boy * 0.3f;
        float yaprak = agac.boy - govde;

        DrawCylinder(agac.konum, 0.25f, 0.4f, govde, 8, { 100, 70, 40, 255 });
        for (int k = 0; k < 3; k++) {
            float taban = govde + yaprak * 0.25f * k;
            float r = 1.9f - 0.5f * k;
            DrawCylinder({ x, taban, z }, 0.0f, r, yaprak * 0.5f, 10, agac.renk);
        }
    }
}

void kapilariCiz(const Pist& pist, const YarisDurumu& y) {
    size_t N = pist.noktalar.size();
    for (size_t k = 0; k < KONTROL_NOKTALARI.size(); k++) {
        int indeks = KONTROL_NOKTALARI[k];
        const Vector3& a = pist.noktalar[indeks];
        const Vector3& b = pist.noktalar[(indeks + 1) % N];
        float yon = atan2f(b.x - a.x, b.z - a.z);

        bool siradaki = ((int)k == y.sonrakiKontrol);
        Color renk = siradaki ? YELLOW : LIGHTGRAY;
        float yan = YOL_GENISLIGI / 2.0f + 2.0f;

        rlPushMatrix();
            rlTranslatef(a.x, 0.0f, a.z);
            rlRotatef(yon * RAD2DEG, 0.0f, 1.0f, 0.0f);

            DrawCube({  yan, 2.5f, 0.0f }, 0.4f, 5.0f, 0.4f, renk);
            DrawCube({ -yan, 2.5f, 0.0f }, 0.4f, 5.0f, 0.4f, renk);
            DrawCube({ 0.0f, 5.0f, 0.0f }, 2.0f * yan + 0.4f, 0.8f, 0.4f, renk);

            if (indeks == 0) {
                for (int i = -5; i < 5; i++) {
                    for (int sira = 0; sira < 2; sira++) {
                        bool beyaz = ((i + sira + 10) % 2 == 0);
                        DrawCube({ i + 0.5f, 0.04f, sira + 0.5f }, 1.0f, 0.02f, 1.0f,
                                 beyaz ? WHITE : BLACK);
                    }
                }
            }
        rlPopMatrix();
    }
}

// Modelin tek bir parcasini (mesh) verilen donusumle ve renkle ciz.
// DrawModel butun parcalari ayni donusumle cizer; tekerlekleri ayri dondurmek icin parca parca ciziyoruz.
static void parcaCiz(const Model& model, int i, Matrix donusum, Color renk) {
    Material mat = model.materials[model.meshMaterial[i]];
    Color asil = mat.maps[MATERIAL_MAP_DIFFUSE].color;
    mat.maps[MATERIAL_MAP_DIFFUSE].color = {
        (unsigned char)(asil.r * renk.r / 255), (unsigned char)(asil.g * renk.g / 255),
        (unsigned char)(asil.b * renk.b / 255), asil.a };
    DrawMesh(model.meshes[i], mat, donusum);
    mat.maps[MATERIAL_MAP_DIFFUSE].color = asil;   // 'maps' bir pointer: kopyada degistirdik ama asli da degisti, geri al
}

// Modeli ciz: govde tek parca, tekerlekler kendi merkezleri etrafinda doner.
static void modelCiz(const ArabaModeli& m, Vector3 konum, float aci, Color renk, float yatma,
                     float direksiyonAci, float tekerDonus, bool frende) {
    rlPushMatrix();
        rlTranslatef(konum.x, 0.0f, konum.z);
        rlRotatef(aci * RAD2DEG, 0.0f, 1.0f, 0.0f);
        DrawCube({ 0.0f, 0.03f, 0.0f }, 2.0f, 0.01f, ARAC_UZUNLUGU, Fade(BLACK, 0.35f));

        rlRotatef(yatma, 0.0f, 0.0f, 1.0f);
        rlRotatef(m.aciDuzeltme, 0.0f, 1.0f, 0.0f);

        // model koordinatlarindan arac koordinatlarina: once olcekle, sonra ortala ve yere oturt
        Matrix taban = MatrixMultiply(MatrixScale(m.olcek, m.olcek, m.olcek),
                                      MatrixTranslate(-m.merkez.x * m.olcek, m.yerdenYukseklik,
                                                      -m.merkez.z * m.olcek));

        for (int i = 0; i < m.model.meshCount; i++) {
            const TekerParcasi* teker = nullptr;          // bu parca bir teker mi?
            for (int k = 0; k < m.tekerSayisi; k++) {
                if (m.tekerler[k].mesh == i) teker = &m.tekerler[k];
            }
            if (teker == nullptr) {
                parcaCiz(m.model, i, taban, renk);        // govde
                continue;
            }

            // Teker: merkezini orijine tasi -> yuvarla (X ekseni) -> on tekerse cevir (Y ekseni)
            //        -> merkezine geri koy -> govdeyle ayni tabana uygula.
            // MatrixMultiply(A, B): once A, sonra B uygulanir.
            Vector3 c = teker->merkez;
            Matrix d = MatrixTranslate(-c.x, -c.y, -c.z);
            d = MatrixMultiply(d, MatrixRotateX(tekerDonus));
            if (teker->on) d = MatrixMultiply(d, MatrixRotateY(direksiyonAci));
            d = MatrixMultiply(d, MatrixTranslate(c.x, c.y, c.z));
            d = MatrixMultiply(d, taban);

            // lastige trafik aracinin rengi bulasmasin: sadece parlakligini (hasarla kararmayi) al
            unsigned char parlaklik = (unsigned char)fmaxf(renk.r, fmaxf(renk.g, renk.b));
            Color lastik = { parlaklik, parlaklik, parlaklik, 255 };
            parcaCiz(m.model, i, d, lastik);
        }

        // fren lambalari: govdenin arka yuzune iki kirmizi kutu (model koordinatlarinda)
        if (frende) {
            const BoundingBox& g = m.govdeKutusu;
            float y = g.min.y + 0.55f * (g.max.y - g.min.y);
            float x = 0.6f * g.max.x;
            float z = g.min.z - 0.01f;
            rlPushMatrix();
                rlMultMatrixf(MatrixToFloat(taban));
                DrawCube({  x, y, z }, 0.3f, 0.12f, 0.04f, RED);
                DrawCube({ -x, y, z }, 0.3f, 0.12f, 0.04f, RED);
            rlPopMatrix();
        }
    rlPopMatrix();
}

// hasar arttikca araba kararir ve hafifce yana yatar
void arabaModeliCiz(const ArabaModeli& m, const Arac& a, const Hasar& h, bool frende) {
    unsigned char ton = (unsigned char)(255.0f - h.yuzde * 1.3f);
    float yatma = (h.yuzde > 50.0f) ? (h.yuzde - 50.0f) * 0.06f : 0.0f;
    modelCiz(m, a.konum, a.yon, { ton, ton, ton, 255 }, yatma, a.direksiyonAci, a.tekerDonus, frende);
}

// model yoksa trafik icin basit kutu araba
static void basitArabaCiz(Vector3 konum, float aci, Color renk) {
    rlPushMatrix();
        rlTranslatef(konum.x, 0.0f, konum.z);
        rlRotatef(aci * RAD2DEG, 0.0f, 1.0f, 0.0f);
        DrawCube({ 0.0f, 0.03f, 0.0f }, 2.1f, 0.01f, 4.6f, Fade(BLACK, 0.35f));
        DrawCube({ 0.0f, 0.6f, 0.0f }, 1.8f, 0.6f, 4.2f, renk);
        DrawCube({ 0.0f, 1.1f, -0.4f }, 1.6f, 0.5f, 2.0f, { 40, 55, 75, 255 });
    rlPopMatrix();
}

void trafigiCiz(const std::vector<TrafikAraci>& liste, const ArabaModeli& m) {
    for (const TrafikAraci& tr : liste) {
        // hasar arttikca renk kararir, agir hasarda araba yana yatar
        float k = 1.0f - 0.5f * tr.hasar / 100.0f;
        Color renk = { (unsigned char)(tr.renk.r * k), (unsigned char)(tr.renk.g * k),
                       (unsigned char)(tr.renk.b * k), 255 };
        float yatma = (tr.hasar > 50.0f) ? (tr.hasar - 50.0f) * 0.06f : 0.0f;
        if (m.yuklendi) modelCiz(m, tr.konum, tr.aci, renk, yatma, 0.0f, tr.tekerDonus, tr.bekleme > 0.0f);
        else            basitArabaCiz(tr.konum, tr.aci, renk);
    }
}

// sag ustte pist, oyuncu ve trafik
void miniHaritaCiz(const Pist& p, const Arac& a, const std::vector<TrafikAraci>& trafik) {
    const float BOYUT = 200.0f;
    Vector2 merkez = { GetScreenWidth() - BOYUT / 2.0f - 20.0f, 55.0f + BOYUT / 2.0f };
    float olcek = BOYUT / 460.0f;                    // ~460 m'lik alan 200 piksele sigsin

    // lambda: dunya konumunu haritadaki piksele cevir (x saga, z asagi)
    auto haritaya = [&](Vector3 d) {
        return Vector2{ merkez.x + d.x * olcek, merkez.y + d.z * olcek };
    };

    DrawRectangle((int)(merkez.x - BOYUT / 2), (int)(merkez.y - BOYUT / 2), (int)BOYUT, (int)BOYUT,
                  Fade(BLACK, 0.45f));
    size_t N = p.noktalar.size();
    for (size_t i = 0; i < N; i++) {
        DrawLineEx(haritaya(p.noktalar[i]), haritaya(p.noktalar[(i + 1) % N]), 3.0f, LIGHTGRAY);
    }
    DrawCircleV(haritaya(p.noktalar[0]), 4.0f, WHITE);           // baslangic cizgisi

    for (const TrafikAraci& tr : trafik) {
        DrawCircleV(haritaya(tr.konum), 3.5f, tr.renk);
    }

    Vector2 ben = haritaya(a.konum);
    Vector2 burun = { ben.x + sinf(a.yon) * 10.0f, ben.y + cosf(a.yon) * 10.0f };
    DrawLineEx(ben, burun, 2.0f, RED);                               // baktigimiz yon
    DrawCircleV(ben, 5.0f, RED);
}

static void tekerlekCiz(Vector3 yer, float direksiyonDerece, float donusDerece) {
    rlPushMatrix();
        rlTranslatef(yer.x, yer.y, yer.z);
        rlRotatef(direksiyonDerece, 0.0f, 1.0f, 0.0f);
        rlRotatef(donusDerece, 1.0f, 0.0f, 0.0f);

        DrawCylinderEx({ -0.14f, 0.0f, 0.0f }, { 0.14f, 0.0f, 0.0f },
                       TEKER_YARICAP, TEKER_YARICAP, 18, { 25, 25, 25, 255 });
        DrawCylinderEx({ -0.15f, 0.0f, 0.0f }, { 0.15f, 0.0f, 0.0f }, 0.2f, 0.2f, 12, LIGHTGRAY);
        DrawCube({ 0.0f, 0.0f, 0.0f }, 0.32f, 0.42f, 0.06f, GRAY);
        DrawCube({ 0.0f, 0.0f, 0.0f }, 0.32f, 0.06f, 0.42f, GRAY);
    rlPopMatrix();
}

void kutuArabaCiz(const Arac& a, const Hasar& h) {
    const Color GOVDE = { 200, 30, 40, 255 };
    const Color KOYU_GOVDE = { 150, 20, 30, 255 };
    const Color CAM = { 40, 55, 75, 255 };
    float yatma = (h.yuzde > 50.0f) ? (h.yuzde - 50.0f) * 0.06f : 0.0f;

    rlPushMatrix();
        rlTranslatef(a.konum.x, 0.0f, a.konum.z);
        rlRotatef(a.yon * RAD2DEG, 0.0f, 1.0f, 0.0f);
        DrawCube({ 0.0f, 0.03f, 0.0f }, 2.1f, 0.01f, 4.6f, Fade(BLACK, 0.35f));
        rlRotatef(yatma, 0.0f, 0.0f, 1.0f);

        DrawCube({ 0.0f, 0.6f, 0.0f }, 1.8f, 0.5f, 4.2f, GOVDE);
        DrawCube({ 0.0f, 1.08f, -0.4f }, 1.6f, 0.46f, 2.0f, CAM);
        DrawCube({ 0.0f, 1.33f, -0.45f }, 1.62f, 0.06f, 1.7f, KOYU_GOVDE);
        DrawCube({ 0.0f, 0.38f, 2.12f }, 1.85f, 0.22f, 0.15f, DARKGRAY);
        DrawCube({ 0.0f, 0.38f, -2.12f }, 1.85f, 0.22f, 0.15f, DARKGRAY);
        DrawCube({ 0.6f, 0.68f, 2.11f }, 0.4f, 0.16f, 0.04f, { 255, 250, 210, 255 });
        DrawCube({ -0.6f, 0.68f, 2.11f }, 0.4f, 0.16f, 0.04f, { 255, 250, 210, 255 });
        DrawCube({ 0.65f, 0.7f, -2.11f }, 0.35f, 0.14f, 0.04f, { 180, 0, 0, 255 });
        DrawCube({ -0.65f, 0.7f, -2.11f }, 0.35f, 0.14f, 0.04f, { 180, 0, 0, 255 });

        float yuvarlanma = a.tekerDonus * RAD2DEG;
        float onAci = a.direksiyonAci * RAD2DEG;
        tekerlekCiz({  0.9f, TEKER_YARICAP,  1.35f }, onAci, yuvarlanma);
        tekerlekCiz({ -0.9f, TEKER_YARICAP,  1.35f }, onAci, yuvarlanma);
        tekerlekCiz({  0.9f, TEKER_YARICAP, -1.35f }, 0.0f, yuvarlanma);
        tekerlekCiz({ -0.9f, TEKER_YARICAP, -1.35f }, 0.0f, yuvarlanma);
    rlPopMatrix();
}

// kivilcimlar kucuk kupler, duman saydamlasan kureler
void parcaciklariCiz(const std::vector<Parcacik>& p) {
    for (const Parcacik& q : p) {
        float saydamlik = q.omur / q.maxOmur;    // 1 -> 0
        if (q.duman) {
            DrawSphereEx(q.konum, q.boyut, 6, 6, Fade(q.renk, 0.5f * saydamlik));
        } else {
            DrawCube(q.konum, q.boyut, q.boyut, q.boyut, Fade(q.renk, saydamlik));
        }
    }
}

// kokpit artik darbeyle titriyor ve uyari lambasi var
void kokpitCiz(const Arac& a, const Hasar& h, const Motor& motor) {
    int W = GetScreenWidth();
    int H = GetScreenHeight();

    float s = h.sarsinti * h.sarsinti;
    rlPushMatrix();
    rlTranslatef(rastgele(-1.0f, 1.0f) * 14.0f * s, rastgele(-1.0f, 1.0f) * 10.0f * s, 0.0f);

    DrawRectangle(0, H - 150, W, 150, { 22, 22, 26, 255 });
    DrawRectangle(0, H - 156, W, 6, { 60, 60, 66, 255 });

    // hiz gostergesi
    Vector2 gm = { W * 0.78f, H - 75.0f };
    DrawCircleV(gm, 66, { 12, 12, 14, 255 });
    DrawRing(gm, 58, 64, 135, 405, 48, GRAY);
    float oran = Clamp(fabsf(a.hiz) / MAX_HIZ, 0.0f, 1.0f);
    float ibreAci = (135.0f + 270.0f * oran) * DEG2RAD;
    Vector2 ibreUcu = { gm.x + cosf(ibreAci) * 54, gm.y + sinf(ibreAci) * 54 };
    DrawLineEx(gm, ibreUcu, 4, RED);
    DrawCircleV(gm, 6, LIGHTGRAY);
    DrawText(TextFormat("%.0f", fabsf(a.hiz) * 3.6f), (int)gm.x - 18, (int)gm.y + 16, 24, WHITE);
    DrawText("km/sa", (int)gm.x - 20, (int)gm.y + 40, 14, GRAY);

    // devir gostergesi (takometre): 0-8000, 6000 ustu kirmizi bolge
    Vector2 dg = { W * 0.22f, H - 75.0f };
    DrawCircleV(dg, 66, { 12, 12, 14, 255 });
    DrawRing(dg, 58, 64, 135, 337.5f, 48, GRAY);                  // 0-6000
    DrawRing(dg, 58, 64, 337.5f, 405, 16, RED);                   // 6000-8000
    float devirOrani = Clamp(motor.devir / 8000.0f, 0.0f, 1.0f);
    float devirAci = (135.0f + 270.0f * devirOrani) * DEG2RAD;
    DrawLineEx(dg, { dg.x + cosf(devirAci) * 54, dg.y + sinf(devirAci) * 54 }, 4, ORANGE);
    DrawCircleV(dg, 6, LIGHTGRAY);
    DrawText(vitesYazisi(motor), (int)dg.x - 8, (int)dg.y + 12, 30, WHITE);
    DrawText("x1000 d/dk", (int)dg.x - 38, (int)dg.y + 44, 12, GRAY);

    // motor uyari lambasi
    Vector2 lamba = { W * 0.07f, H - 75.0f };
    Color lambaRengi = { 50, 50, 50, 255 };                          // sonuk
    if (h.yuzde >= 70.0f)      lambaRengi = RED;
    else if (h.yuzde >= 35.0f) lambaRengi = ORANGE;
    DrawCircleV(lamba, 16, lambaRengi);
    DrawText("MOTOR", (int)lamba.x - 26, (int)lamba.y + 22, 16, GRAY);

    // direksiyon simidi
    Vector2 dm = { W * 0.5f, H + 40.0f };
    float donus = a.direksiyonKonumu * 2.5f;           // simit konumu: tam kilitte ~145 derece
    DrawRing(dm, 200, 232, 0, 360, 72, { 30, 30, 32, 255 });

    float kollar[3] = { 0.0f, PI / 2.0f, PI };
    for (float taban : kollar) {
        float aci = taban - donus;
        Vector2 kolUcu = { dm.x + cosf(aci) * 205, dm.y + sinf(aci) * 205 };
        DrawLineEx(dm, kolUcu, 22, { 40, 40, 44, 255 });
    }
    DrawCircleV(dm, 55, { 45, 45, 50, 255 });
    float ust = -PI / 2.0f - donus;
    DrawCircleV({ dm.x + cosf(ust) * 216, dm.y + sinf(ust) * 216 }, 9, ORANGE);

    rlPopMatrix();
}

void kamerayiAyarla(Camera3D& kamera, const Arac& a, KameraModu mod, float dt) {
    Vector3 ileri = { sinf(a.yon), 0.0f, cosf(a.yon) };
    Vector3 hedefKonum = kamera.position;
    Vector3 hedefBakis = kamera.target;

    switch (mod) {
    case KameraModu::Takip:
        hedefKonum = { a.konum.x - ileri.x * 10.0f, 4.0f, a.konum.z - ileri.z * 10.0f };
        hedefBakis = { a.konum.x + ileri.x * 5.0f,  1.0f, a.konum.z + ileri.z * 5.0f };
        break;
    case KameraModu::Kokpit:
        kamera.position = yereldenDunyaya(a, { 0.35f, 1.2f, 0.2f });
        kamera.target   = yereldenDunyaya(a, { 0.35f, 1.1f, 10.0f });
        return;
    case KameraModu::Kus:
        hedefKonum = { a.konum.x - ileri.x * 15.0f, 60.0f, a.konum.z - ileri.z * 15.0f };
        hedefBakis = a.konum;
        break;
    }

    float k = 1.0f - expf(-6.0f * dt);
    kamera.position = Vector3Lerp(kamera.position, hedefKonum, k);
    kamera.target   = Vector3Lerp(kamera.target, hedefBakis, k);
}

// kameranin sarsilmis bir KOPYASINI dondurur; asil kamera bozulmaz
Camera3D sarsintiEkle(Camera3D k, float sarsinti) {
    float s = sarsinti * sarsinti;     // kucuk darbe hafif, buyuk darbe cok sarsar
    if (s <= 0.0f) return k;
    Vector3 ofset = { rastgele(-1.0f, 1.0f) * 0.5f * s,
                      rastgele(-1.0f, 1.0f) * 0.35f * s,
                      rastgele(-1.0f, 1.0f) * 0.5f * s };
    k.position = Vector3Add(k.position, ofset);
    k.target = Vector3Add(k.target, Vector3Scale(ofset, 0.5f));
    return k;
}

void yarisBilgisiCiz(const YarisDurumu& y) {
    DrawText(TextFormat("Tur: %d", y.tur), 20, 115, 22, BLACK);
    DrawText(TextFormat("Sure:    %s", zamanYazisi(y.turSuresi)), 20, 142, 22, BLACK);
    DrawText(TextFormat("Son tur: %s", zamanYazisi(y.sonTur)), 20, 167, 22, DARKGRAY);
    DrawText(TextFormat("En iyi:  %s", zamanYazisi(y.enIyiTur)), 20, 192, 22, DARKGREEN);

    if (!y.basladi) {
        DrawText("Gaza bas, sure baslasin!", 470, 250, 30, BLACK);
    }
    if (y.mesajSuresi > 0.0f) {
        DrawText(TextFormat("TUR TAMAM!  %s", zamanYazisi(y.sonTur)), 430, 250, 40, YELLOW);
        if (y.sonTur == y.enIyiTur) {
            DrawText("YENI REKOR!", 520, 300, 40, GREEN);
        }
    }
}

// hasar cubugu ve uyarilar
void hasarGostergesiCiz(const Hasar& h) {
    int x = 20, y = 275, w = 200, yuk = 18;
    DrawText("Hasar", x, y - 22, 20, BLACK);
    DrawRectangle(x, y, w, yuk, Fade(BLACK, 0.3f));

    Color renk = GREEN;
    if (h.yuzde >= 70.0f)      renk = RED;
    else if (h.yuzde >= 35.0f) renk = ORANGE;
    DrawRectangle(x, y, (int)(w * h.yuzde / 100.0f), yuk, renk);
    DrawRectangleLines(x, y, w, yuk, BLACK);
    DrawText(TextFormat("%%%.0f", h.yuzde), x + w + 10, y, 18, BLACK);

    if (fabsf(h.cekme) > 0.03f) {
        DrawText(h.cekme > 0.0f ? "Direksiyon sola cekiyor" : "Direksiyon saga cekiyor",
                 x, y + 25, 18, MAROON);
    }
    if (h.darbeMesaji > 0.0f) {
        DrawText(TextFormat("DARBE: %.0f km/sa", h.sonDarbe), 500, 120, 36, RED);
    }
    if (h.yuzde >= 100.0f) {
        DrawText("ARAC KULLANILAMAZ - R ile tamir et", 330, 400, 30, RED);
    }
}
