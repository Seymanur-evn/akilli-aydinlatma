#ifndef SECRETS_H
#define SECRETS_H

// ====== ORNEK DOSYA ======
// Bu dosyayi "secrets.h" olarak kopyalayip kendi bilgilerinizi girin.
// secrets.h dosyasi .gitignore ile repoya dahil edilmez.

const char* WIFI_SSID     = "WIFI_ADINIZ";
const char* WIFI_PASSWORD = "WIFI_SIFRENIZ";

const char* MQTT_SERVER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;

// Baskalariyla cakismamasi icin kendinize ozel bir topic secin
const char* TOPIC_STATUS = "ev_isik/GRUP_NO/telemetry";
const char* TOPIC_CMD    = "ev_isik/GRUP_NO/command";

#endif
