# QRP Labs LightTracker Plus 1.0 desteği

Bu dal, CA2RXU LoRa APRS iGate firmware'ini **LightTracker Plus 1.0** (ESP32-S3, EBYTE E22-400M30S) kartında çalıştırmak için yapılan değişiklikleri içerir.

## Değişiklikler

| Dosya | Değişiklik |
|---|---|
| `variants/QRPLabs_LightTracker_Plus_1_0/` | Yeni kart tanımı. LightGateway Plus 1.0 tanımının kopyası, üzerine GPS ve buton eklendi. |
| `src/power_utils.cpp` | `GPS_VCC_PIN` tanımlıysa GPS beslemesi `activateGPS()` / `deactivateGPS()` içinde açılıp kapatılır. |
| `src/utils.cpp` | `DISPLAY_WAKE_BUTTON_PIN` tanımlıysa butona basılınca ekran açılır ve kapanma süresi baştan başlar. |

Diğer kartlar bu değişikliklerden etkilenmez; yeni kodlar yalnızca bu kart tanımındaki `#define`'larla devreye girer.

## Kart pinleri

| İşlev | Pin | Not |
|---|---|---|
| LoRa CS / RST / DIO1 / BUSY | 10 / 9 / 5 / 6 | SX1268 |
| LoRa SCK / MISO / MOSI | 12 / 13 / 11 | |
| LoRa RXEN / TXEN / VCC | 42 / 14 / 21 | |
| GPS RX (ESP32 RX ← GPS TX) | 18 | `GPS_TX` |
| GPS TX (ESP32 TX → GPS RX) | 17 | `GPS_RX` |
| GPS besleme | 33 | PNP: `LOW` = açık |
| OLED SDA / SCL | 3 / 4 | SSD1306 |
| Buton (BOOT) | 0 | Ekranı açar |
| LED / Pil ölçümü | 16 / 1 | |

GPS ve pin değerleri [lightaprs/LightLoRaAPRS](https://github.com/lightaprs/LightLoRaAPRS) `variants/light_tracker_plus_v1/variant.h` dosyasından alınmıştır.

## Derleme

PlatformIO ile:

```
pio run -e QRPLabs_LightTracker_Plus_1_0
```

Windows'ta proje klasörünün yolu uzunsa (260 karakter sınırı) kütüphane başlıkları bulunamaz. Projeyi kısa bir yola (ör. `C:\Users\<ad>\igb`) koyup derleyin.

## Yükleme

İlk kurulum için resmi web flasher'dan "QRP Labs LightGateway Plus 1.0" seçilebilir; bölüm tablosu aynıdır. Sonra yalnızca uygulamayı yazmak yeterlidir, ayarlar (SPIFFS) korunur:

```
esptool --port COMx --chip esp32s3 write-flash 0x10000 .pio/build/QRPLabs_LightTracker_Plus_1_0/firmware.bin
```

Cihaz normal çalışırken USB'de `303A:1001` olarak görünür; esptool kendisi programlama moduna alır. Olmazsa BOOT basılıyken RESET'e basıp bırakın.

## Notlar

- **Güç:** Arayüzdeki 22 dBm, SX1268 çipinin çıkışıdır. E22-400M30S'in amplifikatörü bunu yaklaşık 30 dBm'e (1 W) çıkarır. Anten bağlı olmadan gönderim yapmayın.
- **Ekran zaman aşımı** saniye cinsindendir.
- **Pil voltajı:** LightGateway Plus'ın bölücü katsayısı kullanılır; LightTracker Plus'ta yaklaşık 0,2 V yüksek okuyabilir.
- **CAD:** Bu kartta CAD sürekli "kanal dolu" sonucu verebiliyor; gerekirse LoRa ayarlarından kapatın.
- **Bluetooth yok:** ESP32-S3'te klasik Bluetooth yoktur. KISS TNC için Wi-Fi üzerinden TCP port 8001 kullanılabilir.
