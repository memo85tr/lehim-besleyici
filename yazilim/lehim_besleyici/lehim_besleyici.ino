// Lehim Besleyici, iki kanallı yazılım (ESP32-S2 breakout). Bağlantı: ../../resimler/baglanti.png
// Derleme: arduino-cli compile -b esp32:esp32:esp32s2:CDCOnBoot=cdc
// Ana ekran: çevir = seçili kanalın hızı, kısa bas = kanal seç, çift bas = 5 mm sür, uzun bas = ayarlar.
// Ayarlarda: çevir = değer, kısa bas = sonraki satır, çift bas = 5 mm sür (yön/ölçü denemesi), uzun bas = kaydet ve çık.
// Seri: "E0"/"E1" = o kanalda 5 mm sür. "M0"/"M1" = motor denemesi: telsiz, enkodere bakmadan "H" hızında 2 sn ileri, 2 sn geri. Saniyede bir durum satırı: O,mV0,mV1,sayım0,sayım1,iş,aktif,sıkıştı0,sıkıştı1
#include <Preferences.h>
#include <U8g2lib.h>
#include <Wire.h>
#include "besle.h"

// Algılama uçları 2027-01-01'de yer değiştirdi: 0,75 kanalı IO2, 1 mm kanalı IO1.
const int TEL[2] = {2, 1}, LED = 18, STBY = 21, DA = 4, DB = 5, DSW = 6;
// 0,75 motoru ters dönüyordu: IN1/IN2 uçları yazılımda çevrildi (kablo IO10=AIN1, IO11=AIN2).
const int IN1[2] = {11, 12}, IN2[2] = {10, 13}, ENA[2] = {14, 16}, ENB[2] = {15, 17};
const int DEGDI = 300, AYRILDI = 500;  // mV, histerezis; gerçek temas 10-20, boşta 2534, görülen kaçak ~610

U8G2_SSD1306_128X64_NONAME_F_HW_I2C ekran(U8G2_R0, U8X8_PIN_NONE);
Preferences kayit;
Besle b;
Dugme dugme;
bool ekranVar = false;

volatile int32_t sayim[2] = {0, 0};
volatile int mv[2] = {0, 0};
volatile int elleIstek = -1;
volatile int denemeHiz = 100;            // "H1".."H9" = %10..%90, "H0" = %100
volatile int denemeKanal = -1;           // motor denemesi sürerken kanal no
volatile int32_t tirnak = 0;             // düğmenin toplam dönüşü
volatile uint8_t basma[4] = {0, 0, 0, 0};  // Dugme::Olay sayaçları
volatile bool menude = false;
int secili = 0, satir = 0;

const int8_t ADIM[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

void IRAM_ATTR enkoder(void* p) {
  int k = (int)(intptr_t)p;
  static uint8_t onceki[2] = {0, 0};
  uint8_t s = digitalRead(ENA[k]) << 1 | digitalRead(ENB[k]);
  sayim[k] = sayim[k] + ADIM[onceki[k] << 2 | s];
  onceki[k] = s;
}

void motor(int k, int yon, int hiz) {  // iki giriş de HIGH = fren
  if (b.ay[k].ters) yon = -yon;
  int d = 255 - constrain(hiz, 0, 100) * 255 / 100;
  ledcWrite(IN1[k], yon < 0 ? d : 255);
  ledcWrite(IN2[k], yon > 0 ? d : 255);
}

void dugmeOku(uint32_t t) {
  static uint8_t onceki = 3;
  static int8_t toplam = 0;
  uint8_t s = digitalRead(DA) << 1 | digitalRead(DB);
  toplam += ADIM[onceki << 2 | s];
  onceki = s;
  if (s == 3) {
    if (toplam >= 2) tirnak = tirnak + 1;
    else if (toplam <= -2) tirnak = tirnak - 1;
    toplam = 0;
  }
  uint8_t o = dugme.guncelle(t, !digitalRead(DSW));
  if (o) basma[o] = basma[o] + 1;
}

// Her 1 ms. Ekran çizimi (yaklaşık 25 ms) bunu bekletmesin diye ayrı ve öncelikli görev.
void kontrol(void*) {
  bool degiyor[2] = {false, false};
  uint32_t sonHareket = 0, denemeBas = 0;
  int denenen = -1;
  TickType_t uyan = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&uyan, pdMS_TO_TICKS(1));
    uint32_t t = micros();
    int32_t s[2];
    for (int k = 0; k < 2; k++) {
      int v = analogReadMilliVolts(TEL[k]);
      mv[k] = v;
      if (v < DEGDI) degiyor[k] = true;
      else if (v > AYRILDI) degiyor[k] = false;
      s[k] = sayim[k];
    }
    dugmeOku(t);
    int elle = elleIstek;
    int yon = b.guncelle(t, degiyor, s, !menude, elle);
    if (elle >= 0) elleIstek = -1;
    if (yon) { digitalWrite(STBY, HIGH); sonHareket = t; }
    int kanal = b.aktif;
    if (denenen < 0 && denemeKanal >= 0 && !yon) { denenen = denemeKanal; denemeBas = t; }
    if (denenen >= 0) {
      uint32_t g = t - denemeBas;
      if (yon || g >= 4500000) { denenen = -1; denemeKanal = -1; }  // gerçek besleme gelirse deneme biter
      else {
        kanal = denenen;
        yon = g < 2000000 ? 1 : g < 2500000 ? 0 : -1;
        digitalWrite(STBY, HIGH); sonHareket = t;
      }
    }
    for (int k = 0; k < 2; k++) motor(k, k == kanal ? yon : 0, denenen >= 0 ? denemeHiz : b.ay[k].hiz);
    if (!yon && t - sonHareket > 200000) digitalWrite(STBY, LOW);  // 200 ms frenden sonra sürücü uyur
    digitalWrite(LED, yon != 0);
  }
}

struct Satir { const char* ad; int32_t KanalAyar::*p; int32_t az, cok, adim; bool ondalik; const char* birim; };
const Satir SATIR[] = {
  {"Geri çek", &KanalAyar::geri, 0, 100, 5, true, " mm"},
  {"En çok", &KanalAyar::enCok, 50, 300, 10, true, " mm"},
  {"Sayım/mm", &KanalAyar::sayimMm, 20, 400, 1, false, ""},
  {"Yön ters", &KanalAyar::ters, 0, 1, 1, false, ""},
};
const int SATIR_N = sizeof(SATIR) / sizeof(SATIR[0]);
const char* AD[2] = {"0,75", "1 mm"};

void kaydet() { kayit.putBytes("ayar2", b.ay, sizeof(b.ay)); }

void ciz() {
  if (!ekranVar) return;
  char y[40];
  ekran.clearBuffer();
  ekran.setFont(u8g2_font_6x12_te);
  if (menude) {
    snprintf(y, sizeof y, "AYAR  %s", AD[secili]);
    ekran.drawUTF8(4, 10, y);
    for (int i = 0; i < SATIR_N; i++) {
      const Satir& a = SATIR[i];
      int32_t v = b.ay[secili].*a.p;
      if (a.ondalik) snprintf(y, sizeof y, "%d,%d%s", (int)v / 10, (int)v % 10, a.birim);
      else snprintf(y, sizeof y, "%d%s", (int)v, a.birim);
      int yy = 24 + i * 13;
      if (i == satir) ekran.drawStr(2, yy, ">");
      ekran.drawUTF8(12, yy, a.ad);
      ekran.drawStr(76, yy, y);
    }
  } else {
    for (int k = 0; k < 2; k++) {
      int yy = k * 21, mm = b.sonMm10[k];
      ekran.setDrawColor(1);
      if (k == b.aktif) { ekran.drawBox(0, yy, 128, 19); ekran.setDrawColor(0); }
      else if (k == secili) ekran.drawFrame(0, yy, 128, 19);
      snprintf(y, sizeof y, "%s %3d%% %2d,%d mm", AD[k], (int)b.ay[k].hiz, mm / 10, mm % 10);
      ekran.drawStr(8, yy + 13, y);
      ekran.setDrawColor(1);
    }
    const char* d = "Hazır";
    if (b.is != Besle::BOS) d = b.is == Besle::GERI ? "Geri çekiyor" : "Besliyor";
    else if (b.sikisti[0] || b.sikisti[1]) d = b.sikisti[0] ? "0,75 tel sıkıştı" : "1 mm tel sıkıştı";
    else if ((b.kilit[0] && mv[0] < DEGDI) || (b.kilit[1] && mv[1] < DEGDI)) d = "Teli ayır";
    ekran.drawUTF8((128 - ekran.getUTF8Width(d)) / 2, 58, d);
  }
  ekran.sendBuffer();
}

void setup() {
  pinMode(STBY, OUTPUT); digitalWrite(STBY, LOW);
  pinMode(LED, OUTPUT);
  Serial.begin(250000);
  Serial.setTxTimeoutMs(0);
  kayit.begin("besleyici");
  KanalAyar oku[2];
  if (kayit.getBytesLength("ayar2") == sizeof(oku)) {
    kayit.getBytes("ayar2", oku, sizeof(oku));
    for (int k = 0; k < 2; k++) {
      oku[k].hiz = constrain(oku[k].hiz, 20, 100);
      for (const Satir& a : SATIR) oku[k].*a.p = constrain(oku[k].*a.p, a.az, a.cok);
      b.ay[k] = oku[k];
    }
  }
  for (int p : {DA, DB, DSW}) pinMode(p, INPUT_PULLUP);
  for (int k = 0; k < 2; k++) {
    analogReadMilliVolts(TEL[k]);
    gpio_pullup_en((gpio_num_t)TEL[k]);  // devresi takılı olmayan kanal boşta kalıp "temas" sanılmasın
    // 1 kHz ölçülerek seçildi: 20 kHz'te bu motorlar hiç dönmüyor, 4 kHz'te %50 altında kalkmıyor.
    ledcAttach(IN1[k], 1000, 8); ledcAttach(IN2[k], 1000, 8);
    motor(k, 0, 0);
    for (int p : {ENA[k], ENB[k]}) { pinMode(p, INPUT_PULLUP); attachInterruptArg(p, enkoder, (void*)(intptr_t)k, CHANGE); }
  }
  Wire.begin(8, 9);
  for (uint8_t a = 0x3C; a <= 0x3D && !ekranVar; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { ekranVar = true; ekran.setI2CAddress(a << 1); }
  }
  if (ekranVar) { ekran.setBusClock(400000); ekran.begin(); }
  xTaskCreate(kontrol, "kontrol", 4096, nullptr, 10, nullptr);
}

void loop() {
  static int32_t sonTirnak = 0;
  static uint8_t sonBas[4] = {0, 0, 0, 0};
  static uint32_t cizim = 0, ozet = 0, degisti = 0;
  static char onek = 0;
  uint32_t ms = millis();

  int32_t fark = tirnak - sonTirnak;
  sonTirnak += fark;
  if (fark) {
    int32_t& v = menude ? b.ay[secili].*SATIR[satir].p : b.ay[secili].hiz;
    int32_t az = menude ? SATIR[satir].az : 20, cok = menude ? SATIR[satir].cok : 100, ad = menude ? SATIR[satir].adim : 5;
    v = constrain(v + fark * ad, az, cok);
    degisti = ms | 1;
    Serial.printf("D,%d\n", (int)sonTirnak);
  }
  for (int o = 1; o < 4; o++) if (basma[o] != sonBas[o]) {
    sonBas[o]++;
    Serial.printf("P,%d\n", o);
    if (o == Dugme::KISA) { if (menude) satir = (satir + 1) % SATIR_N; else secili = !secili; }
    else if (o == Dugme::CIFT) elleIstek = secili;
    else { menude = !menude; satir = 0; degisti = ms | 1; }
  }
  // Flash yazımı kısa süre işlemciyi durdurur; motor dönerken yapılmaz.
  if (degisti && ms - degisti > 2000 && !menude && b.is == Besle::BOS) { kaydet(); degisti = 0; Serial.println("# kaydedildi"); }

  while (Serial.available()) {
    char c = Serial.read();
    if (onek == 'E' && (c == '0' || c == '1')) elleIstek = c - '0';
    if (onek == 'M' && (c == '0' || c == '1')) denemeKanal = c - '0';
    if (onek == 'H' && c >= '0' && c <= '9') denemeHiz = c == '0' ? 100 : (c - '0') * 10;
    onek = c;
  }
  if (ms - cizim >= 100) { cizim = ms; ciz(); }
  if (ms - ozet >= 1000) {
    ozet = ms;
    Serial.printf("O,%d,%d,%d,%d,%d,%d,%d,%d\n", mv[0], mv[1], (int)sayim[0], (int)sayim[1], b.is, b.aktif, b.sikisti[0], b.sikisti[1]);
    if (ms % 10000 < 1000) Serial.println(ekranVar ? "# ekran var" : "# ekran yok");
  }
  delay(5);
}
