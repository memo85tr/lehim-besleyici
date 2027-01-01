// Tel teması karar mantığı. Donanımdan bağımsız; masa testi ve son yazılım aynı dosyayı kullanır.
#pragma once
#include <stdint.h>

struct Temas {
  uint32_t baslaUs = 20000;    // kesintisiz bu kadar temas olunca besleme başlar
  uint32_t birakUs = 150000;   // bu kadar temassızlıkta besleme biter

  enum Olay : uint8_t { YOK, BASLADI, BITTI, KISA };  // KISA: 20 ms dolmadan kopan temas
  bool besliyor = false;
  uint32_t sureUs = 0;         // son beslemenin süresi (sondaki 150 ms hariç)
  uint32_t enUzunKopmaUs = 0;  // besleme içindeki en uzun kopma (150 ms'den kısa)
  uint16_t kopma = 0;          // besleme içindeki kopma sayısı

  Olay guncelle(uint32_t t, bool degiyor) {
    Olay o = YOK;
    if (!besliyor) {
      if (degiyor && !onceki) ilk = t;
      if (!degiyor && onceki) o = KISA;
      if (degiyor && onceki && t - ilk >= baslaUs) {
        besliyor = true; kopma = 0; enUzunKopmaUs = 0; o = BASLADI;
      }
    } else if (degiyor) {
      if (!onceki) {
        uint32_t k = t - son;
        kopma++;
        if (k > enUzunKopmaUs) enUzunKopmaUs = k;
      }
    } else if (t - son >= birakUs) {
      besliyor = false; sureUs = son - ilk; o = BITTI;
    }
    if (degiyor) son = t;
    onceki = degiyor;
    return o;
  }

 private:
  bool onceki = false;
  uint32_t ilk = 0, son = 0;
};
