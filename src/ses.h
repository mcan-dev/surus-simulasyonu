// ses.h — motor, lastik ve yol sesini program icinde uretir (ses dosyasi gerekmez)
#pragma once

void sesBaslat();                    // InitAudioDevice'tan sonra
// her karede: devir (RPM), yuk 0..1 (gaz), lastik 0..1 (kayma), hiz (m/s, mutlak)
void sesGuncelle(float devir, float yuk, float lastik, float hiz);
void sesAcKapat();                   // M tusu
bool sesAcikMi();
void sesKapat();                     // CloseAudioDevice'tan once
