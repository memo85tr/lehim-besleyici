# Lehim Besleyici (iki kanallı lehim teli besleyici)

Masada duran, 0,75 mm ve 1 mm lehim telini ayrı ayrı süren kutu. Havyayı tele değdirince tel gelir, çekince durur ve 2 mm geri sarar. Pedal yok.

*English: a benchtop dual-channel solder wire feeder (0.75 mm and 1 mm). Touch the wire with a grounded soldering iron tip and it feeds; pull away and it stops. ESP32-S2, DRV8833, two N20 encoder motors, 1.3" OLED, 3D-printed case. **Work in progress**, see "Durum" below. Docs are in Turkish.*

![Kutu](resimler/kutu_on.jpg)

## Durum: prototip, bitmiş ürün değil

Denendi:
- Havya değince iki kanal da gerçek teli sürüyor (kısa beslemeler), ekran ve ayar düğmesi çalışıyor.
- Gövde, çekmece, panel, mekanizma ve nozul tutucuları basıldı, takıldı.

Henüz denenmedi:
- Uzun süreli lehimleme ve verilen telin mm kalibrasyonu (`195 sayım/mm` hesapla bulundu).
- Üst kapak (`kapak_on`, `kapak_arka`) ve nozul bileziği: kapak hiç basılmadı, bilezik basıldı ama takılıp denenmedi.

Bilinen sorunlar:
- **Çelik dişli, motorun içinden GND'ye kısa devre olabiliyor.** Tel dişliye değince kart bunu havya teması sanar. Dişliyi ya da motoru yalıtmak gerekiyor; çözümü henüz yok. Takmadan önce dişli ile motorun GND ucu arasını ölç.
- Algılama hattında bir kez nedeni bulunamayan 610 mV kaçak görüldü. Temas eşiği bu yüzden 300 mV.

## Uyarılar
- Tel elektriksel olarak karta bağlıdır. **Enerjili veya pili takılı kartta kullanma.**
- Havya ucu şebeke toprağına bağlı olmalı ve kartın GND'si aynı toprağı görmeli (bizde USB ile bilgisayardan geliyor). Ucu topraksız havyada algılama çalışmaz.
- Motorlar USB'nin 5 V hattından beslenir. Bizim breakout'ta J2-22 ucu 12 V'tur, oraya bir şey bağlama.

## Parçalar
| Parça | Adet |
|---|---|
| ESP32-S2 kartı (pinler aşağıda) | 1 |
| DRV8833 motor sürücü modülü | 1 |
| JGA12-N20B 6 V 75 dev/dk, enkoderli motor, 3 mm D mil | 2 |
| Çelik dişli, 11 diş, dış çap 9,6 mm, 3 mm delik | 2 |
| 623ZZ rulman | 2 |
| 1,3" I2C OLED 128x64 (SSD1306 ayarıyla çalıştı) | 1 |
| EC11 döner enkoder (kartsız) | 1 |
| MK8 pirinç nozul (ucu 0,75 tel için 1,0 mm, 1 mm tel için 1,3 mm delinir) | 2 |
| PTFE boru: iç 1 / dış 2 mm ve iç 1,5 / dış 2,5 mm | kısa parça |
| 470 µF kondansatör, 10k direnç (STBY ile GND arası) | 1 + 1 |
| Algılama kartı: 10k, 1k, BAT85, 100 nF | 2'şer |

Vidalar: gövdeye 5 adet M3x20, çekmeceye 1 adet M3x8, panele 4 adet M3x8. Kanal başına: 4 adet M3x6, 3 adet M3x10, 1 adet M3x20, 1 adet M3x30, 1 adet M3x8 ve bir yay (iç çap 3 mm'den büyük, dış çap en çok 8 mm).

## Bağlantı
![Bağlantı](resimler/baglanti.png)

| İş | Pin |
|---|---|
| Tel teması 0,75 / 1 mm | IO2 / IO1 |
| Düğme A / B / basma | IO4 / IO5 / IO6 |
| OLED SDA / SCL | IO8 / IO9 |
| DRV8833 AIN1 / AIN2 (0,75 motoru) | IO10 / IO11 |
| DRV8833 BIN1 / BIN2 (1 mm motoru) | IO12 / IO13 |
| Enkoder 0,75 C1 / C2 | IO14 / IO15 |
| Enkoder 1 mm C1 / C2 | IO16 / IO17 |
| DRV8833 STBY | IO21 |

Motor ters dönerse kabloyu sökme: ekrandan o kanalın ayarlarında "Yön ters" seç.

## Algılama kartı
![Algılama kartı](resimler/algilama_karti.png)

Karta bu resme göre bağla. Devre şeması bağlantı resminin sol altında.

## Yazılım
Arduino ESP32 çekirdeği ve U8g2 kütüphanesi gerekir.

```
arduino-cli compile -b esp32:esp32:esp32s2:CDCOnBoot=cdc yazilim/lehim_besleyici
arduino-cli upload  -b esp32:esp32:esp32s2:CDCOnBoot=cdc -p <PORT> yazilim/lehim_besleyici
```

- Çevir: seçili kanalın hızı. Kısa bas: kanal seç. Çift bas: 5 mm sür. Uzun bas: ayarlar.
- Tek dokunuşta en çok 30 mm tel verir. Motor 300 ms dönmezse durur.
- Karar mantığı `besle.h` ve `temas.h` içinde, PC testi `yazilim/pc_testi/`.

## Baskı
MakerWorld: https://makerworld.com/en/models/4002231-dual-channel-solder-wire-feeder-esp32-s2

`stl/` içindeki parçalar; 0,2 mm katman, 3 duvar, desteksiz. Gövde PLA, kollar ile panel ve nozul tutucuları PETG basıldı. Her STL'den 1 adet, `kelepce` ve `nozul_bilezik` 2 adet.
Mekanizma 9,6 mm dış çaplı dişliye göre çizildi; başka çapta dişli uymaz.

![Mekanizma](resimler/mekanizma.png)
![Kapak çizimi](resimler/kapak.png)

## Lisans
[CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/deed.tr): kaynak göstererek kullanabilir, değiştirip aynı lisansla paylaşabilirsin; ticari kullanım yasaktır. © 2027 memo85tr
