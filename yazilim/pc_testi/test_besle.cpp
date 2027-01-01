#include "../lehim_besleyici/besle.h"
#include <cstdio>
#include <initializer_list>
#define BEKLE(x) do { if (!(x)) { printf("HATA satir %d (t0=%u): %s\n", __LINE__, T0, #x); exit(1); } } while (0)
static uint32_t T0;
struct Duzen {
  Besle b; uint32_t t = T0; int32_t s[2] = {0, 0}; bool d[2] = {false, false}; bool izin = true, takili = true;
  int yon = 0, ileri[2] = {0, 0}, geri[2] = {0, 0};
  void sur(int ms, int elle = -1) {   // motor modeli: 28 mm/sn, sayımMm 195 -> 5,5 sayım/ms
    for (int i = 0; i < ms; i++, t += 1000) {
      yon = b.guncelle(t, d, s, izin, elle); elle = -1;
      if (yon) { int k = b.aktif; (yon > 0 ? ileri : geri)[k]++; if (takili) s[k] += yon * (i % 2 ? 5 : 6); }
    }
  }
};
int main() {
  for (uint32_t x : {0u, 0xFFFFFFFFu - 900000u}) { T0 = x;
    { Duzen z; z.sur(300); z.d[0] = 1; z.sur(15); BEKLE(!z.yon); z.sur(20); BEKLE(z.yon == 1 && z.b.aktif == 0);   // 20 ms'de başlar
      z.d[0] = 0; z.sur(140); BEKLE(z.yon == 1); z.sur(20); BEKLE(z.yon == -1);                                    // 150 ms'de geri çeker
      z.sur(300); BEKLE(z.yon == 0 && z.geri[0] > 55 && z.geri[0] < 95 && !z.b.sikisti[0]); }                      // yaklaşık 2 mm
    { Duzen z; z.sur(300); z.d[1] = 1; z.sur(3000); BEKLE(z.yon == 0 && z.b.sonMm10[1] >= 300 && z.b.sonMm10[1] < 303);  // 30 mm sınırı
      int n = z.ileri[1]; z.sur(2000); BEKLE(z.ileri[1] == n);                                                     // temas sürerken yeniden beslemez
      z.d[1] = 0; z.sur(200); z.d[1] = 1; z.sur(50); BEKLE(z.yon == 1 && z.b.aktif == 1); }
    { Duzen z; z.takili = false; z.sur(300); z.d[0] = 1; z.sur(5000);                                             // enkoder yoksa/sıkışmışsa 300 ms
      BEKLE(z.yon == 0 && z.b.sikisti[0] && z.ileri[0] >= 299 && z.ileri[0] <= 301); }
    { Duzen z; z.d[0] = 1; z.sur(1000); BEKLE(!z.ileri[0] && z.b.kilit[0]);                                        // açılışta temas: beslemez
      z.d[0] = 0; z.sur(200); z.d[0] = 1; z.sur(50); BEKLE(z.yon == 1); }
    { Duzen z; z.sur(300); z.d[0] = 1; z.sur(50); z.d[1] = 1; z.sur(200); BEKLE(z.b.aktif == 0 && !z.ileri[1]);    // ilk değen kazanır
      z.d[0] = 0; z.sur(400); BEKLE(z.b.aktif == 1 && z.yon == 1); }
    { Duzen z; z.sur(300); z.sur(1000, 1); BEKLE(z.yon == 0 && z.b.sonMm10[1] >= 50 && z.b.sonMm10[1] < 53 && !z.ileri[0] && !z.geri[1]); }  // elle 5 mm
    { Duzen z; z.sur(300); z.izin = false; z.d[0] = 1; z.sur(500); BEKLE(!z.ileri[0]); z.izin = true; z.sur(500); BEKLE(!z.ileri[0]); }       // menüde beslemez
    { Duzen z; z.sur(300); z.d[0] = 1; z.sur(50); z.izin = false; z.sur(5); BEKLE(z.yon == 0); }
    { Dugme g; uint32_t t = T0 + 50000; int n[4] = {0};
      auto bas = [&](int ms, bool h) { for (int i = 0; i < ms; i++, t += 1000) n[g.guncelle(t, h)]++; };
      bas(100, 0); bas(80, 1); bas(400, 0); BEKLE(n[1] == 1 && !n[2] && !n[3]);
      bas(80, 1); bas(100, 0); bas(80, 1); bas(400, 0); BEKLE(n[1] == 1 && n[2] == 1);
      bas(1000, 1); bas(400, 0); BEKLE(n[1] == 1 && n[2] == 1 && n[3] == 1); }
  }
  puts("besleme mantigi testi gecti");
}
