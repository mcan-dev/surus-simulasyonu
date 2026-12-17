// main.cpp — sadece ana dongu: girdiyi oku, modulleri guncelle, ciz
#include "raylib.h"
#include "resource_dir.h"   // sablondaki yardimci: resources klasorunu bulur
#include "arac.h"
#include "dunya.h"
#include "trafik.h"
#include "efektler.h"
#include "telemetri.h"
#include "cizim.h"

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Surus Simulasyonu");
    InitAudioDevice();
    SetTargetFPS(60);
    SearchAndSetResourceDir("resources");

    ArabaModeli arabaModeli = arabaModeliYukle("araba.glb");
    Pist pist = pistOlustur();
    std::vector<Agac> agaclar = agaclariOlustur(400, pist);
    std::vector<Engel> engeller = engelleriOlustur(agaclar, pist);
    std::vector<TrafikAraci> trafik = trafikOlustur(pist);
    const Arac BASLANGIC = baslangicOlustur(pist);
    Arac arac = BASLANGIC;
    YarisDurumu yaris;
    Hasar hasar;
    std::vector<Parcacik> parcaciklar;
    Sound carpmaSesi = carpmaSesiOlustur();
    Telemetri telemetri;
    float hassasiyet = 1.0f;                                 // 1/2 tuslariyla ayarlanir

    Camera3D kamera = { 0 };
    kamera.up = { 0.0f, 1.0f, 0.0f };
    kamera.fovy = 60.0f;
    kamera.projection = CAMERA_PERSPECTIVE;
    KameraModu kameraModu = KameraModu::Takip;
    kamerayiAyarla(kamera, arac, kameraModu, 10.0f);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // 1) GIRDI
        Girdi g;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    g.gaz += 1.0f;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  g.gaz -= 1.0f;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  g.direksiyon += 1.0f;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) g.direksiyon -= 1.0f;

        if (IsKeyPressed(KEY_ONE)) hassasiyet = fmaxf(0.4f, hassasiyet - 0.1f);
        if (IsKeyPressed(KEY_TWO)) hassasiyet = fminf(1.6f, hassasiyet + 0.1f);
        if (IsKeyPressed(KEY_L))   kayitBaslatDurdur(telemetri);
        if (IsKeyPressed(KEY_G))   telemetri.grafikAcik = !telemetri.grafikAcik;
        if (IsKeyPressed(KEY_R)) {
            arac = BASLANGIC;
            float rekor = yaris.enIyiTur;
            yaris = YarisDurumu{};
            yaris.enIyiTur = rekor;
            hasar = Hasar{};
            parcaciklar.clear();
            trafik = trafikOlustur(pist);
        }
        if (IsKeyPressed(KEY_C)) {
            if (kameraModu == KameraModu::Takip)       kameraModu = KameraModu::Kokpit;
            else if (kameraModu == KameraModu::Kokpit) kameraModu = KameraModu::Kus;
            else                                       kameraModu = KameraModu::Takip;
        }
        if (IsKeyPressed(KEY_T) && arabaModeli.yuklendi) {
            arabaModeli.aciDuzeltme += 180.0f;
        }

        // 2) GUNCELLEME
        Arac onceki = arac;
        bool yolda = pisteMesafe(arac.konum, pist) < YOL_GENISLIGI / 2.0f;
        araciGuncelle(arac, g, hasar, yolda, hassasiyet, dt);
        trafigiGuncelle(trafik, pist, arac, dt);

        // Carpisma 1: sabit engeller (agac, direk). Bunlar hareket etmez, biz geri sekeriz.
        CarpismaBilgisi carpma = carpismaBul(arac, engeller);
        if (carpma.var) {
            float darbeHizi = fabsf(onceki.hiz);
            arac = onceki;
            arac.hiz = -onceki.hiz * 0.3f;                   // geri sekme
            if (darbeHizi > 2.0f) {
                hasarAl(hasar, darbeHizi, carpma.yanYer);
                kivilcimSac(parcaciklar, carpma.nokta, darbeHizi);
                SetSoundVolume(carpmaSesi, Clamp(darbeHizi / 20.0f, 0.2f, 1.0f));
                SetSoundPitch(carpmaSesi, rastgele(0.85f, 1.15f));
                PlaySound(carpmaSesi);
            }
        } else {
            // Carpisma 2 : trafik araclari. Ikisi de hareketli, momentum paylasilir.
            CarpismaBilgisi tc = carpismaBul(arac, trafikEngelleri(trafik));
            if (tc.var) {
                TrafikAraci& tr = trafik[tc.engelNo / 3];   // her aracin 3 dairesi var
                float darbeHizi = aracCarpismasi(arac, tr, tc);
                if (darbeHizi > 2.0f) {
                    hasarAl(hasar, darbeHizi, tc.yanYer);
                    kivilcimSac(parcaciklar, tc.nokta, darbeHizi);
                    SetSoundVolume(carpmaSesi, Clamp(darbeHizi / 20.0f, 0.2f, 1.0f));
                    SetSoundPitch(carpmaSesi, rastgele(0.85f, 1.15f));
                    PlaySound(carpmaSesi);
                }
            }
        }

        for (const TrafikAraci& tr : trafik) {               // hasarli trafik de duman cikarir
            kaputDumani(parcaciklar, tr.konum, tr.aci, tr.hasar, dt);
        }

        hasarZamanlayicilari(hasar, dt);
        dumanCikar(parcaciklar, arac, hasar, dt);
        parcaciklariGuncelle(parcaciklar, dt);
        yarisiGuncelle(yaris, arac, g, pist, dt);
        telemetriGuncelle(telemetri, arac, g, hasar, yolda, dt);
        kamerayiAyarla(kamera, arac, kameraModu, dt);
        Camera3D cizimKamerasi = sarsintiEkle(kamera, hasar.sarsinti);

        // 3) CIZIM
        BeginDrawing();
        ClearBackground({ 150, 200, 240, 255 });

        BeginMode3D(cizimKamerasi);
            zemindekileriCiz(pist, agaclar);
            agaclariCiz(agaclar);
            kapilariCiz(pist, yaris);
            trafigiCiz(trafik, arabaModeli);
            if (kameraModu != KameraModu::Kokpit) {
                if (arabaModeli.yuklendi) arabaModeliCiz(arabaModeli, arac, hasar);
                else                      kutuArabaCiz(arac, hasar);
            }
            parcaciklariCiz(parcaciklar);
        EndMode3D();

        if (kameraModu == KameraModu::Kokpit) kokpitCiz(arac, hasar);
        if (hasar.flas > 0.0f) {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(RED, fminf(0.5f, hasar.flas)));
        }

        DrawText(TextFormat("Hiz: %.0f km/sa", arac.hiz * 3.6f), 20, 20, 30, BLACK);
        DrawText(yolda ? "Yolda" : "Toprakta (yavaslarsin)", 20, 55, 20, yolda ? DARKGRAY : MAROON);
        DrawText(TextFormat("Teker acisi: %.1f derece   Hassasiyet: %.1f", arac.direksiyonAci * RAD2DEG, hassasiyet),
                 20, 80, 20, DARKGRAY);
        yarisBilgisiCiz(yaris);
        hasarGostergesiCiz(hasar);
        telemetriCiz(telemetri);
        miniHaritaCiz(pist, arac, trafik);
        if (!arabaModeli.yuklendi) {
            DrawText("resources/araba.glb bulunamadi: kutu araba ciziliyor", 20, 225, 18, MAROON);
        }
        DrawText("W/S gaz/fren  A/D direksiyon  1/2 hassasiyet  C kamera  G grafik  L kayit  T model  R basa don",
                 20, 690, 20, DARKGRAY);
        DrawFPS(1180, 20);
        EndDrawing();
    }

    // dongu bitti ama kayit acik kaldiysa kaybolmasin
    if (telemetri.kayitta) kayitBaslatDurdur(telemetri);

    UnloadSound(carpmaSesi);
    CloseAudioDevice();
    if (arabaModeli.yuklendi) UnloadModel(arabaModeli.model);
    CloseWindow();
    return 0;
}
