// ble_sensors.c — passiver BLE-Scanner (NimBLE Observer) für Funk-Klimasensoren.
// Hört nur Advertisements mit (kein Pairing/Connect) und hält eine Tabelle der
// zuletzt gesehenen Geräte inkl. Roh-Advertisement (zum Dekodieren z.B. TP357).
#include "ble_sensors.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "esp_timer.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "ble";

#define MAXDEV 40
typedef struct {
    bool     used;
    uint8_t  mac[6];
    char     name[24];
    int8_t   rssi;
    uint8_t  raw[40];
    uint8_t  raw_len;
    bool     th;        // erkannter Temp/Feuchte-Sensor (TP357)
    float    temp;      // °C
    float    hum;       // %
    int64_t  last_us;   // esp_timer_get_time() beim letzten Empfang (Aging gegen stale Werte)
} dev_t;

static dev_t s_dev[MAXDEV];
static SemaphoreHandle_t s_mtx;
static uint8_t s_own_addr_type;

static void store_adv(const struct ble_gap_disc_desc *d)
{
    xSemaphoreTake(s_mtx, portMAX_DELAY);
    int slot = -1, freeslot = -1, weakest = -1, weakest_nonth = -1;
    bool matched = false;
    for (int i = 0; i < MAXDEV; i++) {
        if (s_dev[i].used && memcmp(s_dev[i].mac, d->addr.val, 6) == 0) { slot = i; matched = true; break; }
        if (!s_dev[i].used && freeslot < 0) freeslot = i;
        if (s_dev[i].used) {
            if (weakest < 0 || s_dev[i].rssi < s_dev[weakest].rssi) weakest = i;
            // erkannte TH-Sensoren (Klimaquellen!) NICHT als Verdrängungsopfer betrachten — sonst
            // wirft ein zufälliges Fremdgerät (Handy/Watch) den wichtigen, oft schwachen Sensor raus.
            if (!s_dev[i].th && (weakest_nonth < 0 || s_dev[i].rssi < s_dev[weakest_nonth].rssi)) weakest_nonth = i;
        }
    }
    if (!matched) {
        int victim = (weakest_nonth >= 0) ? weakest_nonth : weakest;   // TH-Sensoren schonen
        if (freeslot >= 0) slot = freeslot;
        else if (victim >= 0 && d->rssi > s_dev[victim].rssi) slot = victim;  // volle Tabelle: schwächstes Nicht-TH verdrängen
        if (slot < 0) { xSemaphoreGive(s_mtx); return; }
        memset(&s_dev[slot], 0, sizeof(s_dev[slot]));   // frischer Eintrag
    }

    dev_t *e = &s_dev[slot];
    e->used = true;
    memcpy(e->mac, d->addr.val, 6);
    e->rssi = d->rssi;
    // Roh-Adv (mit Temp/Feuchte) NUR aus echten Advertisements übernehmen, nicht
    // aus Scan-Responses (die tragen meist nur den Namen).
    if (d->event_type != BLE_HCI_ADV_RPT_EVTYPE_SCAN_RSP) {
        int n = d->length_data; if (n > (int)sizeof(e->raw)) n = sizeof(e->raw);
        memcpy(e->raw, d->data, n);
        e->raw_len = (uint8_t)n;
    }

    struct ble_hs_adv_fields f;
    if (ble_hs_adv_parse_fields(&f, d->data, d->length_data) == 0) {
        if (f.name && f.name_len) {
            int nl = f.name_len; if (nl > 23) nl = 23;
            memcpy(e->name, f.name, nl); e->name[nl] = 0;
        }
        // TP357: Hersteller-Daten, Temp = Bytes[1..2] LE ÷10, Feuchte = Byte[3]
        if (f.mfg_data && f.mfg_data_len >= 4) {
            int16_t t = (int16_t)(f.mfg_data[1] | (f.mfg_data[2] << 8));
            e->temp = t / 10.0f;
            e->hum  = f.mfg_data[3];
        }
    }
    e->th = (strncmp(e->name, "TP35", 4) == 0);   // als Klimasensor erkannt
    e->last_us = esp_timer_get_time();            // Empfangszeit für Aging
    xSemaphoreGive(s_mtx);
}

static int gap_event(struct ble_gap_event *event, void *arg)
{
    if (event->type == BLE_GAP_EVENT_DISC) store_adv(&event->disc);
    return 0;
}

static void start_scan(void)
{
    struct ble_gap_disc_params dp = {0};
    dp.passive = 0;            // aktiv → Scan-Responses (Gerätenamen) werden geholt
    dp.filter_duplicates = 0;
    int rc = ble_gap_disc(s_own_addr_type, BLE_HS_FOREVER, &dp, gap_event, NULL);
    if (rc != 0) ESP_LOGE(TAG, "ble_gap_disc rc=%d", rc);
}

static void on_sync(void)
{
    ble_hs_id_infer_auto(0, &s_own_addr_type);
    start_scan();
    ESP_LOGI(TAG, "BLE-Scan läuft (passiv)");
}

static void host_task(void *param)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void ble_sensors_start(void)
{
    s_mtx = xSemaphoreCreateMutex();
    nimble_port_init();
    ble_hs_cfg.sync_cb = on_sync;
    nimble_port_freertos_init(host_task);
}

bool ble_get_th(const uint8_t mac[6], float *temp, float *hum)
{
    bool ok = false;
    const int64_t TTL_US = 300LL * 1000000;   // 5 min: ältere Werte gelten als veraltet (Aging)
    int64_t now = esp_timer_get_time();
    xSemaphoreTake(s_mtx, portMAX_DELAY);
    for (int i = 0; i < MAXDEV; i++) {
        if (s_dev[i].used && s_dev[i].th && memcmp(s_dev[i].mac, mac, 6) == 0) {
            if (now - s_dev[i].last_us > TTL_US) break;   // zu alt → wie "kein Wert" (Failsafe statt stale)
            // Plausibilitaet: ein fremdes/kaputtes Advertisement darf nie als Klimawert in die Regelung
            if (s_dev[i].temp < -40.0f || s_dev[i].temp > 85.0f || s_dev[i].hum < 0.0f || s_dev[i].hum > 100.0f) break;
            if (temp) *temp = s_dev[i].temp;
            if (hum)  *hum  = s_dev[i].hum;
            ok = true; break;
        }
    }
    xSemaphoreGive(s_mtx);
    return ok;
}

int ble_sensors_list(char *out, int outlen)
{
    // Jeder Eintrag wird erst in einen lokalen Puffer gebaut und nur angehaengt, wenn er
    // KOMPLETT passt -> kein Schreiben hinter outlen, immer gueltiges JSON (frueher konnte p
    // ueber outlen hinauslaufen und das abschliessende "]" hinter den Puffer schreiben).
    int p = 0, cnt = 0;
    if (outlen < 3) { if (outlen > 0) out[0] = 0; return 0; }
    out[p++] = '[';
    xSemaphoreTake(s_mtx, portMAX_DELAY);
    for (int i = 0; i < MAXDEV; i++) {
        if (!s_dev[i].used) continue;
        dev_t *e = &s_dev[i];
        char name[sizeof(e->name)];
        size_t k = 0;
        for (; k < sizeof(name) - 1 && e->name[k]; k++) {   // Name kommt roh aus dem Advertisement
            unsigned char c = (unsigned char)e->name[k];
            name[k] = (c < 0x20 || c == '"' || c == '\\') ? '?' : (char)c;
        }
        name[k] = 0;
        char item[280];
        int n = snprintf(item, sizeof(item),
            "%s{\"mac\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"name\":\"%s\",\"rssi\":%d,\"raw\":\"",
            cnt ? "," : "", e->mac[5], e->mac[4], e->mac[3], e->mac[2], e->mac[1], e->mac[0],
            name, e->rssi);
        for (int j = 0; j < e->raw_len && n < (int)sizeof(item) - 48; j++)
            n += snprintf(item + n, sizeof(item) - n, "%02X", e->raw[j]);
        n += snprintf(item + n, sizeof(item) - n, "\",\"th\":%s,\"temp\":%.1f,\"hum\":%.0f}",
                      e->th ? "true" : "false", e->temp, e->hum);
        if (n >= (int)sizeof(item) || p + n > outlen - 2) break;   // passt nicht mehr -> Liste hier beenden
        memcpy(out + p, item, n); p += n;
        cnt++;
    }
    xSemaphoreGive(s_mtx);
    out[p++] = ']'; out[p] = 0;
    return cnt;
}
