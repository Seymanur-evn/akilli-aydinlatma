# 🏠 Akıllı Aydınlatma Sistemi (IoT)

ESP32 tabanlı, hareket ve ortam ışığına göre otonom çalışan; kullanıcı geri
bildirimiyle ışık eşiğini zamanla adapte eden akıllı aydınlatma sistemi.
MQTT üzerinden gerçek zamanlı bir web dashboard'a veri yayınlar.

## 🎯 Özellikler

- **Çift ultrasonik sensör (HC-SR04)** ile hareket algılama — boş oda referans
  mesafesine göre sapma kontrolü yapılır (gürültüye karşı eşikleme).
- **LDR ile ortam ışığı ölçümü.**
- **Adaptif ışık eşiği:** Kullanıcı lambayı manuel açıp kapattıkça (`LAMBA_AC` /
  `LAMBA_KAPAT`), sistem o anki ortam ışığını örnek alarak eşiğini kural
  tabanlı, çevrimiçi (online) bir ortalama ile günceller.
- **MQTT üzerinden gerçek zamanlı telemetri** (HiveMQ public broker, demo amaçlı).
- **Web dashboard:** Bağlantı durumu, röle/sensör durumları, öğrenme geçmişi ve
  manuel kontrol butonları.

## 🗺️ Mimari

```
[HC-SR04 x2]  [LDR]  [Röle]
      \         |      /
        \       |    /
          [ESP32 - akilli_aydinlatma.ino]
                  |
          MQTT (broker.hivemq.com)
           /                \
   ev_isik/GRUP_NO/telemetry   ev_isik/GRUP_NO/command
           |                        ^
           v                        |
   [Web Dashboard - index.html] ----'
     (görüntüleme + manuel komut gönderimi)
```

## 📦 Klasör Yapısı

```
akilli-aydinlatma/
├── esp32/
│   ├── akilli_aydinlatma.ino   # Ana ESP32 kodu
│   ├── secrets_example.h       # Örnek WiFi/MQTT ayarları (bunu kopyala)
│   └── secrets.h               # Gerçek bilgiler — GİT'E DAHİL DEĞİL
├── dashboard/
│   └── index.html              # Web dashboard (MQTT over WebSocket)
├── .gitignore
└── README.md
```

## ⚙️ Kurulum

### 1. ESP32 tarafı

1. Arduino IDE'de gerekli kütüphaneleri kur: `PubSubClient`, `ArduinoJson`.
2. `esp32/secrets_example.h` dosyasını `esp32/secrets.h` olarak kopyala ve
   kendi WiFi/MQTT bilgilerinle doldur.
3. `esp32/akilli_aydinlatma.ino` dosyasını ESP32'ye yükle.
4. Pin bağlantıları:

   | Bileşen        | ESP32 Pin |
   |----------------|-----------|
   | Sensör 1 TRIG  | GPIO19    |
   | Sensör 1 ECHO  | GPIO21    |
   | Sensör 2 TRIG  | GPIO22    |
   | Sensör 2 ECHO  | GPIO23    |
   | Röle           | GPIO27    |
   | LDR (analog)   | GPIO34    |

### 2. Dashboard tarafı

`dashboard/index.html` dosyasını tarayıcıda açman yeterli — herhangi bir
kurulum gerekmez. Broker/topic bilgilerini script içindeki `broker`, `topic`,
`topicCmd` değişkenlerinden değiştirebilirsin.

> **Not:** Bu projede demo amaçlı public bir MQTT broker (HiveMQ) kullanılmaktadır,
> kimlik doğrulama yoktur. Gerçek/prod bir kullanımda private broker + kullanıcı
> adı-şifre (veya TLS sertifikası) ile kimlik doğrulaması yapılmalıdır.

## 📡 MQTT Mesaj Formatı

**Telemetri** (`ev_isik/GRUP_NO/telemetry`, ESP32 → Dashboard):

```json
{
  "sensor_id": "oda1_esp32",
  "values": {
    "isik": 1761,
    "hareket": 0,
    "karanlik": 0,
    "role": 0,
    "mod": "otomatik",
    "d1": 22.981,
    "d2": 26.11945,
    "ogrenilen_esik": 2599,
    "ogrenme_sayisi": 1
  },
  "unit": "metric",
  "timestamp": "2026-06-14T18:45:42Z"
}
```

| Alan             | Açıklama                                              |
|------------------|--------------------------------------------------------|
| `isik`           | LDR ham okuma değeri (0–4095)                          |
| `hareket`        | Hareket algılandı mı (0/1)                              |
| `karanlik`       | Ortam öğrenilen eşiğe göre karanlık mı (0/1)             |
| `role`           | Röle/lamba durumu (0/1)                                 |
| `mod`            | `"otomatik"` veya `"manuel"`                             |
| `d1`, `d2`       | İki ultrasonik sensörün anlık mesafe ölçümü (cm)         |
| `ogrenilen_esik` | O anki öğrenilmiş ışık eşiği                             |
| `ogrenme_sayisi` | Kaç kez manuel geri bildirimle öğrenme yapıldığı         |

**Komut** (`ev_isik/GRUP_NO/command`, Dashboard → ESP32): düz metin komutlar —
`LAMBA_AC`, `LAMBA_KAPAT`, `AUTO`, `RESET`, `RESET_LEARNING`.

## 🧠 Adaptif Eşik Mantığı

Sistem "yapay zeka" değil, kural tabanlı basit bir online öğrenmedir:
kullanıcı lambayı manuel açıp kapattığında o anki LDR değeri örnek olarak
alınır ve öğrenilen eşik, tüm örneklerin ortalamasına güncellenir. Zamanla
kullanıcının gerçek ışık tercihine yakınsayan bir eşik elde edilir.

## 🚧 Geliştirilebilecek Noktalar

- Public broker yerine kimlik doğrulamalı private broker / TLS.
- `sensor_id` sabit yerine cihaz MAC adresinden ya da config'ten türetilebilir,
  çoklu oda desteğine ölçeklenebilir.
- Öğrenme algoritması basit ortalama yerine ağırlıklı/üstel hareketli ortalama
  (EMA) ile daha güncel örneklere ağırlık verecek şekilde geliştirilebilir.

## 🛠️ Kullanılan Teknolojiler

`ESP32 (C++/Arduino)` · `MQTT (PubSubClient)` · `ArduinoJson` ·
`HC-SR04` · `LDR` · `HTML/CSS/JavaScript` · `MQTT.js (WebSocket)`
