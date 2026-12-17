// ortak.h — butun dosyalarin kullandigi sabitler ve kucuk yardimcilar
#pragma once                 // bu dosya bir .cpp icinde iki kez eklense bile tek sefer islenir

#include "raylib.h"
#include "raymath.h"
#include <cmath>
#include <vector>

// Sabitler: 'const' degiskenler her .cpp dosyasina ayri kopya olarak girer, sorun cikmaz.
const float YOL_GENISLIGI = 10.0f;
const float AGAC_YARICAP = 0.4f;
const float ARAC_UZUNLUGU = 4.6f;
const float ZEMIN_BOYUTU = 500.0f;
const float MAX_HIZ = 30.0f;            // m/s (108 km/sa)
const float DINGIL_MESAFESI = 2.7f;     // on ve arka aks arasi (m)
const float TEKER_YARICAP = 0.36f;
const std::vector<int> KONTROL_NOKTALARI = { 0, 50, 100, 150 };

// Header'da GOVDESIYLE yazilan fonksiyonlar 'inline' olmali.
// Yoksa her .cpp kendi kopyasini derler ve linker "ayni fonksiyon iki kez tanimli" (LNK2005) der.
inline float rastgele(float a, float b) {
    return a + (b - a) * (GetRandomValue(0, 10000) / 10000.0f);
}

// 'merkez'de duran ve 'aci' kadar donmus bir cismin yerel noktasini dunya koordinatina cevir
inline Vector3 donustur(Vector3 merkez, float aci, Vector3 yerel) {
    float c = cosf(aci);
    float s = sinf(aci);
    return {
        merkez.x + yerel.x * c + yerel.z * s,
        merkez.y + yerel.y,
        merkez.z - yerel.x * s + yerel.z * c
    };
}
