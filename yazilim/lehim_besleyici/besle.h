// İki kanallı besleme mantığı. Donanımdan bağımsız; pc_testi/test_besle.cpp ile denenir. Zaman birimi mikrosaniye.
#pragma once
#include <stdlib.h>
#include "temas.h"

struct KanalAyar {
  int32_t hiz = 60;      // PWM yüzdesi
  int32_t geri = 20;     // geri çekme, 0,1 mm
  int32_t enCok = 300;   // tek dokunuşta en fazla tel, 0,1 mm
  // Enkoder sayımı / mm. Tam güçte ölçülen 5700 sayım/sn, 7 darbe x 4 x 1:210 (5880 sayım/tur) ve 30,2 mm/tur ile uyumlu.
  // Telle ölçülüp ayarlardan düzeltilecek.
  int32_t sayimMm = 195;
  int32_t ters = 0;      // motor yönü
};

struct Besle {
  static constexpr uint32_t SIKISMA_US = 300000;    // bu sürede enkoder ilerlemezse dur
  static constexpr uint32_t SINIR_US = 10000000;    // tek hareketin kesin üst süresi
  static constexpr int32_t ELLE_MM10 = 50, ILERLEME = 3;

  enum Is : uint8_t { BOS, BESLIYOR, GERI, ELLE };
  KanalAyar ay[2];
  Temas tm[2];
  bool kilit[2] = {true, true};     // temas kesilene kadar besleme yok (açılış, sınır, sıkışma)
  bool sikisti[2] = {false, false};
  int32_t sonMm10[2] = {0, 0};
  int aktif = -1;
  Is is = BOS;

  // Motorun yönünü döndürür: 1 ileri, -1 geri, 0 dur. Hangi motor: aktif.
  int guncelle(uint32_t t, const bool degiyor[2], const int32_t sayim[2], bool izin, int elle) {
    for (int k = 0; k < 2; k++) {
      tm[k].guncelle(t, degiyor[k]);
      if (degiyor[k] || !basladi) sonDegme[k] = t;
      if (!izin && degiyor[k]) kilit[k] = true;
      if (kilit[k] && !tm[k].besliyor && t - sonDegme[k] >= tm[k].birakUs) kilit[k] = false;
    }
    basladi = true;

    if (is == BOS) {
      if (elle >= 0) basla(ELLE, elle, t, sayim);
      else if (izin) {
        for (int k = 0; k < 2 && is == BOS; k++)
          if (tm[k].besliyor && !kilit[k]) basla(BESLIYOR, k, t, sayim);
      }
    }
    if (is == BOS) return 0;

    const int k = aktif;
    const int32_t mm10 = (int32_t)((int64_t)labs(sayim[k] - baz) * 10 / ay[k].sayimMm);
    if (labs(sayim[k] - ilerSayim) >= ILERLEME) { ilerSayim = sayim[k]; ilerZaman = t; }
    if (is != GERI) sonMm10[k] = mm10;

    if (t - ilerZaman >= SIKISMA_US || t - bas >= SINIR_US) { sikisti[k] = true; return dur(k, true); }
    if (is == GERI) return mm10 >= ay[k].geri ? dur(k, false) : -1;
    if (is == ELLE) return mm10 >= ELLE_MM10 ? dur(k, tm[k].besliyor) : 1;
    if (!izin || mm10 >= ay[k].enCok) return dur(k, true);
    if (!tm[k].besliyor) {
      if (ay[k].geri <= 0) return dur(k, false);
      basla(GERI, k, t, sayim);
      return -1;
    }
    return 1;
  }

 private:
  bool basladi = false;
  uint32_t sonDegme[2] = {0, 0}, bas = 0, ilerZaman = 0;
  int32_t baz = 0, ilerSayim = 0;

  void basla(Is i, int k, uint32_t t, const int32_t sayim[2]) {
    is = i; aktif = k; bas = ilerZaman = t; baz = ilerSayim = sayim[k];
    if (i != GERI) sikisti[k] = false;
  }
  int dur(int k, bool kilitle) { is = BOS; aktif = -1; if (kilitle) kilit[k] = true; return 0; }
};

// Basma düğmesi: kısa, çift, uzun.
struct Dugme {
  enum Olay : uint8_t { YOK, KISA, CIFT, UZUN };
  Olay guncelle(uint32_t t, bool ham) {
    if (ham != basili && t - degisim >= 20000) {
      basili = ham; degisim = t;
      if (basili) uzunOldu = false;
      else if (!uzunOldu) {
        if (bekleyen) { bekleyen = false; return CIFT; }
        bekleyen = true; birakma = t;
      }
    }
    if (basili && !uzunOldu && t - degisim >= 700000) { uzunOldu = true; bekleyen = false; return UZUN; }
    if (bekleyen && !basili && t - birakma >= 300000) { bekleyen = false; return KISA; }
    return YOK;
  }
 private:
  bool basili = false, uzunOldu = false, bekleyen = false;
  uint32_t degisim = 0, birakma = 0;
};
