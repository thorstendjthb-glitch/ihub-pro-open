// climate_config.c — Klima-Teilmodul: Konfiguration + Persistenz.
// Besitzt Sollwerte, Phasen-/Kammer-/Sensor-Zuordnung, globale Einstellungen,
// Grow-Zyklus und die manuellen Overrides (iFan/Befeuchter/Clip-Fan) inkl. NVS.
// Die Regelung selbst liegt in climate_control.c und liest alles über die
// öffentliche API (climate_setpoints, climate_global, climate_get_* …).
#include "climate_control.h"
#include "climate_internal.h"
#include "nvsutil.h"
#include "esp_log.h"
#include <string.h>
#include <time.h>

static const char *TAG = "climate";

// Default-Sollwerte je Phase (aus docs/GROW_FEATURES.md). Editierbar.
// Felder: light_on_h, light_start_h, vpd, vpd_db, t_day, t_night, t_db,
//         rh_day, rh_night, co2, co2_only_daylight, light_pct, ramp_min,
//         temp_alarm(°C,0=aus), rh_alarm(%,0=aus), temp_min_alarm(°C,0=aus), co2_max_alarm(ppm,0=aus)
// Recherchierte, INTERN KONSISTENTE Cannabis-Sollwerte (2026-06-14): rh_day/rh_night sind so
// gewählt, dass VPD(temp_day, rh_day) ≈ vpd_target — sonst meldet das Dashboard „zu trocken",
// obwohl Temp+rH grün sind (VPD kombiniert beides nichtlinear). Quellen: VPD-/PPFD-/DLI-Charts.
//   Sämlinge VPD 0.65 (0.4–0.8), rH ~78 % · Stecklinge 0.55, rH ~82 % (Wurzeln fehlen → feucht)
//   Wuchs 1.0 (0.8–1.2), rH ~70 % · Blüte 1.4 (1.2–1.6), rH ~56 %/40 % (trockene Nächte = Schimmelschutz)
//   Automatics 1.1 (0.8–1.4), rH ~65 % · Trocknen ~0.85 → rH ~60 % bei 19 °C (60/60-Regel)
// Felder: light_on_h, light_start_h, vpd, vpd_db, t_day, t_night, t_db, rh_day, rh_night, co2,
//         co2_only_daylight, light_pct, ramp_min, temp_alarm, rh_alarm, temp_min_alarm, co2_max_alarm
static phase_setpoints_t sp[PHASE_MAX] = {
    [PHASE_SEEDS]   = {18, 6, 0.65f, 0.20f, 24, 22, 1.0f, 78, 75,    0, 1, 30, 15, 30, 90, 16, 0},
    [PHASE_CLONES]  = {18, 6, 0.55f, 0.20f, 24, 22, 1.0f, 82, 79,    0, 1, 25, 15, 30, 92, 16, 0},
    [PHASE_VEG]     = {18, 6, 1.00f, 0.20f, 26, 22, 1.0f, 70, 62, 1000, 1, 80, 15, 31, 80, 15, 1800},
    [PHASE_FLOWER]  = {12, 8, 1.40f, 0.20f, 25, 20, 1.0f, 56, 40, 1200, 1, 100, 20, 30, 68, 15, 2000},
    [PHASE_AUTO]    = {20, 5, 1.10f, 0.30f, 25, 22, 1.0f, 65, 58,  900, 1, 90, 15, 31, 75, 15, 1800},
    [PHASE_DRY]     = { 0, 0, 0.85f, 0.20f, 19, 19, 2.0f, 61, 61,    0, 0, 0, 0, 25, 70, 10, 0},
};

// Globale Defaults (profil-übergreifend).
static grow_global_t g_cfg = {
    .buzzer_enable = 1, .alarm_repeat_s = 60, .fan_min_cycle_s = 60,
    .lockout_dim = 1, .lockout_fan = 1, .sensor_alarm_en = 1,
    .fan_base = 10, .fan_max = 100, .light_fault_lux = 100,
    .water_max_min = 30,    // Bewässerung: Sicherheitsabschaltung nach 30 min Dauerlauf
    .hist_save_min = 60,    // Verlauf+DLI stündlich in den Flash sichern (0 = aus)
    .dli_floor_pct = 30,    // DLI-Ziel erreicht → Licht auf 30 % drosseln
    // Wasserwert-Alarme: Default AUS (User aktiviert, wenn echte Nährlösung läuft —
    // sonst Fehlalarm bei Testwasser). Schwellen = RDWC-Korridore (docs/RDWC_KNOWLEDGE.md).
    .water_alarm_en = 0,
    .water_ph_min = 5.8f, .water_ph_max = 6.2f,
    .water_temp_max = 22.0f, .water_temp_min = 0.0f,   // temp_min 0 = aus
    .water_orp_min = 0,                                // 0 = aus (ORP-Korridor setup-abhängig)
    .ac_delay_min = 15,    // 15 min Free-Cooling-Vorrang, dann erst Klimaanlage anfordern
    .co2_baseline = 420,   // CO2-Frischluft-Baseline (FRC): Reg10 + 420 ppm
    .ac_chamber = 0,       // Klimaanlage in Kammer A
    .par_chamber = 0,      // PAR/PPFD-Sensor in Kammer A
};

// DLI-Tagesziele je Phase (mol/m², 0 = aus) — separater Blob, siehe climate_control.h.
// DLI-Tagesziele je Phase (mol/m²/Tag), recherchiert: Sämling 12, Steckling 10, Wuchs 30,
// Blüte 40, Auto 30, Trocknen 0. Greift nur mit PAR-Sensor; bei Erreichen → Licht auf dli_floor.
static float s_dli_tgt[PHASE_MAX] = { 12, 10, 30, 40, 30, 0 };

float climate_dli_target(grow_phase_t p) { return p < PHASE_MAX ? s_dli_tgt[p] : 0; }

void climate_set_dli_target(grow_phase_t p, float mol)
{
    if (p >= PHASE_MAX) return;
    if (mol < 0) mol = 0;
    if (mol > 100) mol = 100;
    s_dli_tgt[p] = mol;
}

void climate_save_dli_targets(void)
{
    if (nvsu_save("grow", "dlitgt", s_dli_tgt, sizeof(s_dli_tgt)))
        ESP_LOGI(TAG, "DLI-Ziele gespeichert");
}

// PPFD-Lichtregelung je Phase — separate Blobs (wie DLI), siehe climate_control.h.
// light_mode: 0 = feste Helligkeit (light_pct), 1 = PPFD-Zielregelung (regelt Helligkeit,
// bis der PPFD-Sensor den Zielwert misst). ppfd_tgt = Ziel in µmol/m²/s.
// Defaults: sinnvolle Cannabis-Werte je Phase (Keimling niedrig → Blüte hoch).
static uint8_t  s_light_mode[PHASE_MAX] = { 0, 0, 0, 0, 0, 0 };
static uint16_t s_ppfd_tgt[PHASE_MAX]   = { 200, 150, 500, 800, 500, 0 };
//                                          Seed Clone Veg Flower Auto Dry
// (recherchiert: Sämling 100–300, Steckling 100–200, Wuchs 400–600, Blüte 700–900, Auto <700)

uint8_t  climate_light_mode(grow_phase_t p)  { return p < PHASE_MAX ? s_light_mode[p] : 0; }
uint16_t climate_ppfd_target(grow_phase_t p) { return p < PHASE_MAX ? s_ppfd_tgt[p]   : 0; }

void climate_set_light_mode(grow_phase_t p, uint8_t mode)
{
    if (p < PHASE_MAX) s_light_mode[p] = mode ? 1 : 0;
}

void climate_set_ppfd_target(grow_phase_t p, uint16_t ppfd)
{
    if (p >= PHASE_MAX) return;
    if (ppfd > 3000) ppfd = 3000;   // Plausi-Obergrenze (sehr hell)
    s_ppfd_tgt[p] = ppfd;
}

void climate_save_light_ppfd(void)
{
    nvsu_save("grow", "lmode", s_light_mode, sizeof(s_light_mode));
    if (nvsu_save("grow", "ppfdtgt", s_ppfd_tgt, sizeof(s_ppfd_tgt)))
        ESP_LOGI(TAG, "PPFD-Lichtregelung gespeichert");
}

// ── Sensor-Kalibrier-Offsets je Slot (0/1 = Kammer A/B, 2 = Dachboden) ──
// Additive Korrektur der (driftenden) RJ12-Sensoren VOR der VPD-Berechnung. Default 0.
static float s_temp_off[N_SENS] = { 0 };   // °C
static float s_rh_off[N_SENS]   = { 0 };   // %rH

float climate_temp_offset(int slot) { return (slot >= 0 && slot < N_SENS) ? s_temp_off[slot] : 0.0f; }
float climate_rh_offset(int slot)   { return (slot >= 0 && slot < N_SENS) ? s_rh_off[slot]   : 0.0f; }

void climate_set_offsets(int slot, float temp_off, float rh_off)
{
    if (slot < 0 || slot >= N_SENS) return;
    if (temp_off < -10.0f) temp_off = -10.0f; if (temp_off > 10.0f) temp_off = 10.0f;   // Plausi
    if (rh_off   < -20.0f) rh_off   = -20.0f; if (rh_off   > 20.0f) rh_off   = 20.0f;
    s_temp_off[slot] = temp_off; s_rh_off[slot] = rh_off;
}

void climate_save_offsets(void)
{
    nvsu_save("grow", "tempoff", s_temp_off, sizeof(s_temp_off));
    if (nvsu_save("grow", "rhoff", s_rh_off, sizeof(s_rh_off)))
        ESP_LOGI(TAG, "Sensor-Offsets gespeichert");
}

static const char *k_names[PHASE_MAX] = {
    "Seeds", "Stecklinge", "Wuchs", "Bluete", "Automatics", "Trocknen"
};

// ── 2 Kammern: je eigene Phase + eigene Klimasensor-Quelle ──
// Default: Kammer A = Sensor-Bus-TH3in1 (wie bisher), Kammer B = AUS + Fan-Bus-TH3in1.
// Kammer B greift bei AUS auf nichts zu; zusätzlich besitzt B per Default keine
// Aktoren (alle Steckdosen/Dimmer/iFan = Kammer A) → Verhalten exakt wie vorher.
typedef struct { uint8_t src; uint8_t mac[6]; } csens_t;   // src = sensor_src_t

static grow_phase_t s_phase[N_CHAMBERS]   = { PHASE_VEG, PHASE_OFF };
// Klima-Automatik je Kammer ein/aus. AUS = nur Messwerte zeigen, KEINE Aktoren regeln
// (Lichter/Relais/iFan/Befeuchter bleiben auf manuell/letztem Wert). Default: an.
static bool s_chamber_auto[N_CHAMBERS]     = { true, true };
// Sensor-Quellen: Index 0/1 = Kammer A/B, Index N_CHAMBERS = Dachboden/Quellluft (Free-Cooling).
static csens_t      s_csens[N_SENS]       = {
    { SRC_TH_SENSOR, {0} },   // Kammer A
    { SRC_TH_FAN,    {0} },   // Kammer B
    { SRC_TH_FAN,    {0} },   // Dachboden (Default Fan-Bus wie bisher)
};

// Persistenz der manuellen Overrides (iFan/Humid/Clip) — NUR bei manueller Änderung
// geschrieben (nicht in der Regelschleife → kein Flash-Wear), beim Boot wiederhergestellt.
static void manual_save(void);

// Manueller Abluft-iFan-Override (-1 = Automatik). Wird am Ende jedes Regel-Zyklus angewandt.
static volatile int s_ifan_manual = -1;
void climate_set_ifan_manual(int pct) {
    int v = (pct < 0) ? -1 : (pct > 100 ? 100 : pct);
    if (v == s_ifan_manual) return;            // nur bei echter Änderung persistieren
    s_ifan_manual = v; manual_save();
}
int  climate_get_ifan_manual(void)    { return s_ifan_manual; }

// Manueller Luftbefeuchter-Override (-1 = Automatik/VPD).
static volatile int s_humid_manual = -1;
void climate_set_humid_manual(int level) {
    int v = (level < 0) ? -1 : (level > 4 ? 4 : level);
    if (v == s_humid_manual) return;           // nur bei echter Änderung persistieren
    s_humid_manual = v; manual_save();
}
int  climate_get_humid_manual(void)      { return s_humid_manual; }

// Clip-Fan: reine Direktsteuerung (nicht geregelt). Wird bei Änderung im Regel-Task
// gesetzt (kein RS-485-Konflikt mit dem Poll). s_clip_dirty triggert den Schreibvorgang.
static volatile int  s_clip_stufe = 0, s_clip_schwenk = 0;
static volatile bool s_clip_natural = false, s_clip_dirty = false;
void climate_set_clipfan(int stufe, int schwenk, bool natural)
{
    int st = stufe   < 0 ? 0 : (stufe   > 10 ? 10 : stufe);
    int sw = schwenk < 0 ? 0 : (schwenk > 10 ? 10 : schwenk);   // 0/5/10; auf 0..10 begrenzt (uint8_t-sicher)
    bool changed = (st != s_clip_stufe) || (sw != s_clip_schwenk) || (natural != s_clip_natural);
    s_clip_stufe   = st;
    s_clip_schwenk = sw;
    s_clip_natural = natural;
    s_clip_dirty   = true;          // Direktbefehl: immer neu anwenden (RS-485, kein Flash)
    if (changed) manual_save();     // aber nur bei echter Änderung persistieren
}
void climate_get_clipfan(int *stufe, int *schwenk, bool *natural)
{
    if (stufe)   *stufe   = s_clip_stufe;
    if (schwenk) *schwenk = s_clip_schwenk;
    if (natural) *natural = s_clip_natural;
}

bool climate_clipfan_consume_dirty(void)
{
    if (!s_clip_dirty) return false;
    s_clip_dirty = false;
    return true;
}

// Manuelle Overrides als EIN gepacktes Blob in NVS (Namespace "grow", Key "manual").
// i8 für iFan/Humid (-1 = Auto darstellbar). Ein Blob = ein Commit.
typedef struct {
    int8_t  ifan;          // -1 = Auto, sonst 0..100
    int8_t  humid;         // -1 = Auto, sonst 0..4
    uint8_t clip_stufe;    // 0..10
    uint8_t clip_schwenk;  // 0/5/10
    uint8_t clip_natural;  // 0/1
} manual_blob_t;

static void manual_save(void)
{
    manual_blob_t m = {
        .ifan         = (int8_t)s_ifan_manual,
        .humid        = (int8_t)s_humid_manual,
        .clip_stufe   = (uint8_t)s_clip_stufe,
        .clip_schwenk = (uint8_t)s_clip_schwenk,
        .clip_natural = s_clip_natural ? 1 : 0,
    };
    nvsu_save("grow", "manual", &m, sizeof(m));
}
static void manual_load(void)
{
    manual_blob_t m;
    if (!nvsu_load("grow", "manual", &m, sizeof(m))) return;
    s_ifan_manual  = m.ifan;
    s_humid_manual = m.humid;
    s_clip_stufe   = m.clip_stufe;
    s_clip_schwenk = m.clip_schwenk;
    s_clip_natural = (m.clip_natural != 0);
    // Clip-Fan beim Boot einmal anwenden (iFan/Befeuchter macht der Regel-Task ohnehin).
    if (s_clip_stufe || s_clip_schwenk || s_clip_natural) s_clip_dirty = true;
}

static void load_phase_nvs(void)
{
    uint8_t p;
    // Rückwärtskompatibel: alter Einzelschlüssel "phase" → Kammer A
    if (nvsu_get_u8("grow", "phase", &p) && p <= PHASE_OFF) s_phase[0] = p;
    if (nvsu_get_u8("grow", "ph0",   &p) && p <= PHASE_OFF) s_phase[0] = p;
    if (nvsu_get_u8("grow", "ph1",   &p) && p <= PHASE_OFF) s_phase[1] = p;
    uint8_t a;
    if (nvsu_get_u8("grow", "auto0", &a)) s_chamber_auto[0] = (a != 0);
    if (nvsu_get_u8("grow", "auto1", &a)) s_chamber_auto[1] = (a != 0);
    // Sensor-Zuordnung (still, falls fehlt); Teil-Laden für ältere, kürzere Blobs.
    nvsu_load_partial("grow", "csens", s_csens, sizeof(s_csens), NULL);
}

void climate_save_setpoints(void)
{
    if (nvsu_save("grow", "setpoints", sp, sizeof(sp)))
        ESP_LOGI(TAG, "Sollwerte gespeichert");
}

void climate_load_setpoints(void)
{
    // nvsu_load lädt NUR bei exakter Größen-Übereinstimmung — sonst würde ein alter,
    // kleinerer Blob die größere Struktur korrumpieren. Bei Mismatch greifen Defaults.
    if (nvsu_load("grow", "setpoints", sp, sizeof(sp))) {
        ESP_LOGI(TAG, "Sollwerte aus NVS geladen");
    } else {
        size_t sz = nvsu_blob_size("grow", "setpoints");
        if (sz) ESP_LOGW(TAG, "NVS-Sollwerte verworfen (Größe %u != %u) → Defaults",
                         (unsigned)sz, (unsigned)sizeof(sp));
    }
}

grow_global_t *climate_global(void) { return &g_cfg; }

void climate_save_global(void)
{
    if (nvsu_save("grow", "global", &g_cfg, sizeof(g_cfg)))
        ESP_LOGI(TAG, "Globale Config gespeichert");
}

static void load_global_nvs(void)
{
    // Vorwärtskompatibel: einen ÄLTEREN (kürzeren) Blob teilweise laden — neue Felder
    // am Ende behalten ihren Default. So gehen bei FW-Updates, die grow_global_t
    // erweitern, NICHT alle globalen Einstellungen verloren.
    size_t sz = 0;
    if (nvsu_load_partial("grow", "global", &g_cfg, sizeof(g_cfg), &sz)) {
        ESP_LOGI(TAG, "Globale Config aus NVS geladen (%u/%u Bytes)",
                 (unsigned)sz, (unsigned)sizeof(g_cfg));
        // Tail-Padding-Falle: ac_delay_min liegt im früheren Padding (Offset 38). Ein alter,
        // kürzerer Blob ist größengleich genug, dass das 0-Padding ac_delay_min überschreibt
        // → würde "AC sofort" bedeuten. Älteren Blob an der Größe erkennen und Default setzen.
        if (sz < sizeof(g_cfg) && g_cfg.ac_delay_min == 0) g_cfg.ac_delay_min = 15;
    }
}

// ── Grow-Zyklus (Ernte-Timer/Kalender) — PRO KAMMER ──
static uint32_t s_grow_start[N_CHAMBERS] = {0, 0};   // Unix-Epoch (0 = nicht gesetzt)
static uint16_t s_grow_days[N_CHAMBERS]  = {90, 90}; // erwartete Gesamtdauer in Tagen

// ── Grow-Plan je Kammer (separate NVS-Blobs) ──
// Default = Photoperioden-Grow entlang der 7 TA-TriPart-Stadien (Summe 96 Tage):
// je 1 Woche Keimung/erste Blätter, 3 Wochen Wuchs, dann Blüte als Vorblüte (2 Wo) →
// Blüte (5 Wo) → Reifung (Final Part) → Spülen (Flash Clean, TA: ~2 Tage).
// Felder: {phase, stage, days}.
static growplan_step_t s_growplan[N_CHAMBERS][GROWPLAN_STEPS] = {
    { {PHASE_SEEDS,1,7}, {PHASE_SEEDS,2,7}, {PHASE_VEG,3,21}, {PHASE_FLOWER,4,14},
      {PHASE_FLOWER,5,35}, {PHASE_FLOWER,6,10}, {PHASE_FLOWER,7,2}, {0,0,0} },
    { {PHASE_SEEDS,1,7}, {PHASE_SEEDS,2,7}, {PHASE_VEG,3,21}, {PHASE_FLOWER,4,14},
      {PHASE_FLOWER,5,35}, {PHASE_FLOWER,6,10}, {PHASE_FLOWER,7,2}, {0,0,0} },
};
static uint8_t s_plan_en[N_CHAMBERS] = {0, 0};   // Default: Plan aus → manuelle Phasenwahl

// ── Autoflower-Modus (Photoperiode-Lock) je Kammer ──
static uint8_t s_af_mode[N_CHAMBERS]   = {0, 0};    // 0 = aus (Licht je Phase), 1 = fester Lichtplan
static uint8_t s_af_lon[N_CHAMBERS]    = {20, 20};  // Licht-Stunden/Tag (Default 20/4)
static uint8_t s_af_lstart[N_CHAMBERS] = {6, 6};    // Start-Stunde

// Migration: alter 6-Schritt-Plan ("growplan", 48 B) → v2 mit TA-Stadium ("growplan2").
// Byte-genau parsen statt Struct-Cast: das alte growplan_step_t {u8 phase; u16 days;}
// hat 1 Byte Padding zwischen phase und days — ein Cast aufs neue Layout {u8,u8,u16}
// würde das (undefinierte) Pad-Byte als Stadium interpretieren (NVS-Padding-Falle!).
// Läuft nur einmal: sobald "growplan2" existiert, ist nichts mehr zu tun. Das alte
// "growplan" bleibt stehen (OTA-Rollback auf ältere FW findet seinen Plan wieder).
static void migrate_growplan_v1(void)
{
    if (nvsu_blob_size("grow", "growplan2") != 0) return;   // v2 existiert schon
    uint8_t old[N_CHAMBERS * 6 * 4];                        // 2 Kammern × 6 Schritte × 4 B
    if (nvsu_blob_size("grow", "growplan") != sizeof(old)) return;
    if (!nvsu_load("grow", "growplan", old, sizeof(old))) return;
    // Stadium aus der Phase ableiten: Seeds/Clones→Erste Wurzeln, Veg/Auto→Wachstum,
    // Flower→Blüte, Dry→kein Stadium (beim Trocknen wird nicht gedüngt).
    static const uint8_t ph2stage[PHASE_MAX] = { 1, 1, 3, 5, 3, 0 };
    for (int ch = 0; ch < N_CHAMBERS; ch++) {
        for (int i = 0; i < 6; i++) {
            const uint8_t *b = &old[(ch * 6 + i) * 4];      // b[1] = altes Pad-Byte: ignorieren!
            uint8_t  phase = b[0];
            uint16_t days  = (uint16_t)(b[2] | (b[3] << 8));
            growplan_step_t *s = &s_growplan[ch][i];
            s->phase = (phase < PHASE_MAX) ? phase : (PHASE_MAX - 1);
            s->days  = days;
            s->stage = (days > 0) ? ph2stage[s->phase] : 0;
        }
        s_growplan[ch][6] = (growplan_step_t){0, 0, 0};     // neue Schritte 7+8: ungenutzt
        s_growplan[ch][7] = (growplan_step_t){0, 0, 0};
    }
    if (nvsu_save("grow", "growplan2", s_growplan, sizeof(s_growplan)))
        ESP_LOGI(TAG, "Grow-Plan auf v2 migriert (TA-Stadien aus Phasen abgeleitet)");
}

static void load_grow_nvs(void)
{
    // rückwärtskompatibel: alter Einzel-Key gstart/gdays → Kammer A
    nvsu_get_u32("grow", "gstart", &s_grow_start[0]);
    nvsu_get_u16("grow", "gdays",  &s_grow_days[0]);
    nvsu_get_u32("grow", "gstart0", &s_grow_start[0]); nvsu_get_u16("grow", "gdays0", &s_grow_days[0]);
    nvsu_get_u32("grow", "gstart1", &s_grow_start[1]); nvsu_get_u16("grow", "gdays1", &s_grow_days[1]);
    nvsu_load_partial("grow", "plan_en",  s_plan_en,  sizeof(s_plan_en),  NULL);
    migrate_growplan_v1();   // einmalig: altes "growplan" → "growplan2" (schreibt s_growplan + NVS)
    nvsu_load_partial("grow", "growplan2", s_growplan, sizeof(s_growplan), NULL);
    // Sanitisieren (alte/fremde Blobs): Phase klemmen, unbekanntes Stadium auf 0.
    for (int ch = 0; ch < N_CHAMBERS; ch++)
        for (int i = 0; i < GROWPLAN_STEPS; i++) {
            if (s_growplan[ch][i].phase >= PHASE_MAX) s_growplan[ch][i].phase = PHASE_MAX - 1;
            if (s_growplan[ch][i].stage > TA_STAGES)  s_growplan[ch][i].stage = 0;
        }
    nvsu_load_partial("grow", "af_mode",  s_af_mode,  sizeof(s_af_mode),  NULL);
    nvsu_load_partial("grow", "af_lon",   s_af_lon,   sizeof(s_af_lon),   NULL);
    nvsu_load_partial("grow", "af_lst",   s_af_lstart, sizeof(s_af_lstart), NULL);
}

static grow_phase_t planned_phase(int ch);   // Forward-Decl (climate_plan_info nutzt sie)

bool    climate_af_mode(int ch)        { return (ch >= 0 && ch < N_CHAMBERS) ? s_af_mode[ch] != 0 : false; }
uint8_t climate_af_light_on(int ch)    { return (ch >= 0 && ch < N_CHAMBERS) ? s_af_lon[ch]   : 20; }
uint8_t climate_af_light_start(int ch) { return (ch >= 0 && ch < N_CHAMBERS) ? s_af_lstart[ch]: 6; }

void climate_set_af(int ch, uint8_t mode, uint8_t on, uint8_t start)
{
    if (ch < 0 || ch >= N_CHAMBERS) return;
    s_af_mode[ch] = mode ? 1 : 0;
    if (on <= 24)    s_af_lon[ch]    = on;
    if (start <= 23) s_af_lstart[ch] = start;
}

// Plan-Übersicht (Dashboard): aktueller Tag, Gesamtdauer, aktuelle/nächste Phase, Tage bis Wechsel.
void climate_plan_info(int ch, int *day, int *total, int *cur, int *next, int *next_in)
{
    if (day) *day = 0; if (total) *total = 0;
    if (cur) *cur = PHASE_OFF; if (next) *next = -1; if (next_in) *next_in = 0;
    if (ch < 0 || ch >= N_CHAMBERS) return;
    int tot = 0;
    for (int i = 0; i < GROWPLAN_STEPS; i++) { if (s_growplan[ch][i].days == 0) break; tot += s_growplan[ch][i].days; }
    if (total) *total = tot;
    if (!s_plan_en[ch] || s_grow_start[ch] == 0) return;
    time_t now = time(NULL);
    int d0 = (now < (time_t)s_grow_start[ch]) ? 0 : (int)((now - (time_t)s_grow_start[ch]) / 86400);  // 0-basiert
    if (day) *day = d0 + 1;
    if (cur) *cur = planned_phase(ch);
    int acc = 0;
    for (int i = 0; i < GROWPLAN_STEPS; i++) {
        if (s_growplan[ch][i].days == 0) break;
        int end = acc + s_growplan[ch][i].days;
        if (d0 < end) {
            if (next_in) *next_in = end - d0;
            if (i + 1 < GROWPLAN_STEPS && s_growplan[ch][i + 1].days > 0 && next) *next = s_growplan[ch][i + 1].phase;
            return;
        }
        acc = end;
    }
    // jenseits des Plan-Endes: keine nächste Phase
}

// Plan-Phase aus (heute − Grow-Start) gegen die Schritt-Dauern. Vor Start → erster Schritt;
// nach Plan-Ende → letzte definierte Phase halten (z.B. Trocknen, wenn als letzter Schritt).
static grow_phase_t planned_phase(int ch)
{
    if (s_grow_start[ch] == 0) return s_phase[ch];
    time_t now = time(NULL);
    if (now < (time_t)s_grow_start[ch]) return (grow_phase_t)s_growplan[ch][0].phase;
    int day = (int)((now - (time_t)s_grow_start[ch]) / 86400);   // 0-basiert
    int acc = 0; grow_phase_t last = s_phase[ch];
    for (int i = 0; i < GROWPLAN_STEPS; i++) {
        if (s_growplan[ch][i].days == 0) break;
        last = (grow_phase_t)s_growplan[ch][i].phase;
        acc += s_growplan[ch][i].days;
        if (day < acc) return last;
    }
    return last;
}

bool climate_plan_enabled(int ch) { return (ch >= 0 && ch < N_CHAMBERS) ? s_plan_en[ch] != 0 : false; }

void climate_set_plan_enabled(int ch, bool on)
{
    if (ch >= 0 && ch < N_CHAMBERS) s_plan_en[ch] = on ? 1 : 0;
}

void climate_get_growplan(int ch, growplan_step_t out[GROWPLAN_STEPS])
{
    if (ch < 0 || ch >= N_CHAMBERS) { memset(out, 0, sizeof(growplan_step_t) * GROWPLAN_STEPS); return; }
    memcpy(out, s_growplan[ch], sizeof(growplan_step_t) * GROWPLAN_STEPS);
}

void climate_set_growplan(int ch, const growplan_step_t in[GROWPLAN_STEPS])
{
    if (ch < 0 || ch >= N_CHAMBERS) return;
    for (int i = 0; i < GROWPLAN_STEPS; i++) {
        growplan_step_t s = in[i];
        if (s.phase >= PHASE_MAX) s.phase = 0;
        if (s.stage > TA_STAGES)  s.stage = 0;
        if (s.days > 365) s.days = 365;
        s_growplan[ch][i] = s;
    }
}

void climate_save_growplan(void)
{
    nvsu_save("grow", "plan_en", s_plan_en, sizeof(s_plan_en));
    nvsu_save("grow", "af_mode", s_af_mode, sizeof(s_af_mode));
    nvsu_save("grow", "af_lon",  s_af_lon,  sizeof(s_af_lon));
    nvsu_save("grow", "af_lst",  s_af_lstart, sizeof(s_af_lstart));
    if (nvsu_save("grow", "growplan2", s_growplan, sizeof(s_growplan)))
        ESP_LOGI(TAG, "Grow-Plan gespeichert");
}

int climate_plan_day(int ch)
{
    if (ch < 0 || ch >= N_CHAMBERS || !s_plan_en[ch] || s_grow_start[ch] == 0) return 0;
    time_t now = time(NULL);
    if (now < (time_t)s_grow_start[ch]) return 0;
    return (int)((now - (time_t)s_grow_start[ch]) / 86400) + 1;   // 1-basiert
}

// ── TA-TriPart-Düngeschema: Stadien-Namen, Dosierung + Ziel-EC, globaler pH ──
// Defaults = offizielle Terra-Aquatica-TriPart-Tabellen (verifiziert 2026-07).
// Zwei Tabellen: [0] Hydro/Coco, [1] Erde (TA dosiert in Erde durchgehend niedriger,
// Final Part 4 statt 5 ml/L). extra_ml = Final Part (Reifung) bzw. Flash Clean (Spülen).
static const char *k_stage_names[TA_STAGES + 1] = {
    "", "Erste Wurzeln", "Erste echte Blätter", "Wachstum", "Vorblüte", "Blüte",
    "Reifung", "Spülen"
};

static ta_dose_t s_ta_dose[2][TA_STAGES] = {
    {   // [0] Hydro/Coco
        /* 1 Erste Wurzeln */ { 0.5f, 0.5f, 0.5f, 0.0f, 0.3f, 0.6f },
        /* 2 Erste Blätter */ { 1.0f, 1.0f, 1.0f, 0.0f, 0.8f, 1.2f },
        /* 3 Wachstum      */ { 1.8f, 1.2f, 0.6f, 0.0f, 1.3f, 1.8f },
        /* 4 Vorblüte      */ { 2.0f, 2.0f, 1.5f, 0.0f, 1.8f, 2.0f },
        /* 5 Blüte         */ { 0.8f, 1.6f, 2.4f, 0.0f, 1.4f, 2.2f },
        /* 6 Reifung       */ { 0.0f, 0.0f, 0.0f, 5.0f, 1.4f, 2.6f },   // Final Part 5 ml/L
        /* 7 Spülen        */ { 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f },   // Flash Clean 2 ml/L
    },
    {   // [1] Erde
        /* 1 Erste Wurzeln */ { 0.2f, 0.2f, 0.2f, 0.0f, 0.2f, 0.5f },
        /* 2 Erste Blätter */ { 0.6f, 0.6f, 0.6f, 0.0f, 0.6f, 1.0f },
        /* 3 Wachstum      */ { 1.5f, 1.0f, 0.5f, 0.0f, 1.1f, 1.6f },
        /* 4 Vorblüte      */ { 1.5f, 1.5f, 1.0f, 0.0f, 1.4f, 1.8f },
        /* 5 Blüte         */ { 0.7f, 1.4f, 2.1f, 0.0f, 1.3f, 1.7f },
        /* 6 Reifung       */ { 0.0f, 0.0f, 0.0f, 4.0f, 1.3f, 2.0f },   // Final Part 4 ml/L (Erde!)
        /* 7 Spülen        */ { 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f },   // Flash Clean 2 ml/L
    },
};
static float s_ta_ph[2] = { 5.5f, 6.5f };   // pH-Korridor lo/hi (global, alle Stadien)

// Substrat (0=Hydro 1=Coco 2=Erde) + Ansatzmenge (L) je Kammer — Dosier-Kalkulator.
static uint8_t s_medium[N_CHAMBERS]     = { 0, 0 };
static float   s_res_liters[N_CHAMBERS] = { 0, 0 };   // 0 = nicht gesetzt (kein ml-Umrechnen)
static uint8_t s_stg_override[N_CHAMBERS] = { 0, 0 }; // 0 = kein Override (Plan gilt)

// TA-Klimaprofile je Stadium — recherchierte Cannabis-Optimalwerte (VPD-Leiter).
// Überlagern die Phasen-Sollwerte im Regelkern wenn stg > 0.
// light_on_h = 0 bedeutet: Lichtzyklus aus der Phase übernehmen (Sentinel).
static ta_climate_t s_ta_climate[TA_STAGES] = {
    // Stg 1: Erste Wurzeln  (vpd_tgt, vpd_db, t_day, t_night, t_db, rh_day, rh_night, co2, pct, h)
    { 0.5f, 0.10f, 23.0f, 20.0f, 0.5f, 75.0f, 80.0f,  800, 30,  0 },
    // Stg 2: Erste Blätter
    { 0.6f, 0.10f, 24.0f, 21.0f, 0.5f, 70.0f, 75.0f,  800, 40,  0 },
    // Stg 3: Wachstum
    { 1.0f, 0.15f, 25.0f, 21.0f, 0.5f, 60.0f, 65.0f, 1000, 75,  0 },
    // Stg 4: Vorblüte (12/12 beginnt)
    { 1.1f, 0.15f, 25.0f, 20.0f, 0.5f, 55.0f, 60.0f, 1000, 85, 12 },
    // Stg 5: Blüte
    { 1.4f, 0.20f, 24.0f, 19.0f, 0.5f, 50.0f, 55.0f, 1200,100, 12 },
    // Stg 6: Reifung (niedrige rH — Schimmelschutz!)
    { 1.7f, 0.20f, 23.0f, 18.0f, 0.5f, 45.0f, 48.0f,  800, 90, 12 },
    // Stg 7: Spülen (kein CO₂, Trockenstress)
    { 1.8f, 0.20f, 22.0f, 18.0f, 0.5f, 45.0f, 48.0f,    0, 75, 12 },
};

const char *climate_stage_name(int stage)
{
    return (stage >= 1 && stage <= TA_STAGES) ? k_stage_names[stage] : "";
}

// Stadium → Alt-Phase (fuer Anzeige/Alt-Schnittstellen) und umgekehrt.
static const int8_t k_stg2ph[TA_STAGES + 1] = { -1, PHASE_SEEDS, PHASE_SEEDS, PHASE_VEG,
                                                PHASE_FLOWER, PHASE_FLOWER, PHASE_FLOWER, PHASE_FLOWER };

int climate_stage_from_phase(int phase)
{
    switch (phase) {
        case PHASE_SEEDS:  return 1;
        case PHASE_CLONES: return 1;            // Stecklinge = „Erste Wurzeln"
        case PHASE_VEG:    return 3;
        case PHASE_FLOWER: return 5;
        case PHASE_AUTO:   return 3;            // Automatics = Wachstum + Autoflower-Schalter
        case PHASE_DRY:    return PROFILE_DRY;
        default:           return PROFILE_OFF;
    }
}

const char *climate_profile_name(int prof)
{
    if (prof >= 1 && prof <= TA_STAGES) return k_stage_names[prof];
    if (prof == PROFILE_DRY) return "Trocknen";
    if (prof == PROFILE_OFF) return "Aus";
    return "";
}

// Index des heute geltenden Plan-Schritts (-1 = Plan inaktiv/leer). Vor dem Start gilt der
// erste Schritt, nach Plan-Ende bleibt der letzte definierte.
static int plan_step(int ch)
{
    if (!s_plan_en[ch] || s_grow_start[ch] == 0 || s_growplan[ch][0].days == 0) return -1;
    time_t now = time(NULL);
    // Uhrzeit ungueltig (RTC leer, noch kein SNTP → Jahr < 2024): NICHT auf Schritt 1 zurueckfallen
    // (haette in der Bluete das Anzucht-Klima mit hoher Feuchte gefahren), sondern den zuletzt
    // gueltig ermittelten Schritt halten (in NVS gemerkt, wechselt nur alle paar Tage).
    static int8_t s_step_last[N_CHAMBERS] = { -2, -2 };   // -2 = noch nicht aus NVS geladen
    if (s_step_last[ch] == -2) {
        uint8_t v = 0xFF;
        s_step_last[ch] = (nvsu_get_u8("grow", ch == 0 ? "pstep0" : "pstep1", &v) && v < GROWPLAN_STEPS) ? (int8_t)v : -1;
    }
    if (now < 1704067200) {                               // 2024-01-01
        int k = s_step_last[ch];
        return (k >= 0 && s_growplan[ch][k].days > 0) ? k : 0;
    }
    int res = -1;
    if (now < (time_t)s_grow_start[ch]) res = 0;
    else {
        int day = (int)((now - (time_t)s_grow_start[ch]) / 86400);
        int acc = 0, last = 0;
        for (int i = 0; i < GROWPLAN_STEPS; i++) {
            if (s_growplan[ch][i].days == 0) break;
            last = i;
            acc += s_growplan[ch][i].days;
            if (day < acc) { res = i; break; }
        }
        if (res < 0) res = last;
    }
    if (res != s_step_last[ch]) {                         // Schrittwechsel merken (selten → kein Flash-Verschleiss)
        s_step_last[ch] = (int8_t)res;
        nvsu_set_u8("grow", ch == 0 ? "pstep0" : "pstep1", (uint8_t)res);
    }
    return res;
}

// Das EINE Profil der Kammer: 1..7 Stadium, 8 Trocknen, 9 Aus.
// Manueller Override > aktiver Grow-Plan > zuletzt gesetzte Phase. Liefert nie 0 — eine Kammer
// hat immer genau ein Profil (frueher gab es „kein Stadium", dann griff ein Roh-Phasenprofil).
int climate_profile(int ch)
{
    if (ch < 0 || ch >= N_CHAMBERS) return PROFILE_OFF;
    uint8_t ov = s_stg_override[ch];
    if (ov >= 1 && ov <= PROFILE_OFF) return ov;
    int i = plan_step(ch);
    if (i >= 0) {
        const growplan_step_t *st = &s_growplan[ch][i];
        if (st->stage >= 1 && st->stage <= TA_STAGES) return st->stage;
        return climate_stage_from_phase(st->phase);   // Alt-Plan ohne Stadium
    }
    return climate_stage_from_phase(s_phase[ch]);
}

// Aktives TA-Stadium 1..7 (fuer Duengung/Anzeige); 0 bei Trocknen/Aus.
int climate_current_stage(int ch)
{
    int p = climate_profile(ch);
    return (p >= 1 && p <= TA_STAGES) ? p : 0;
}

void climate_set_stage_override(int ch, int stg)
{
    if (ch < 0 || ch >= N_CHAMBERS) return;
    if (stg < 0 || stg > PROFILE_OFF) stg = 0;
    if (s_stg_override[ch] == (uint8_t)stg) return;
    s_stg_override[ch] = (uint8_t)stg;
    nvsu_save("grow", "stgov", s_stg_override, sizeof(s_stg_override));
    ESP_LOGI(TAG, "Kammer %c Profil-Override → %d (%s)", 'A' + ch, stg, stg ? climate_profile_name(stg) : "Plan/Basis");
}

// Profil waehlen (WebUI/HA/Taster). Die Alt-Phase wird passend mitgezogen, damit
// Alt-Schnittstellen und ein spaeteres „Override aufheben" beim gleichen Abschnitt bleiben.
void climate_set_profile(int ch, int prof)
{
    if (ch < 0 || ch >= N_CHAMBERS) return;
    if (prof >= 1 && prof <= TA_STAGES)  climate_set_phase(ch, (grow_phase_t)k_stg2ph[prof]);
    else if (prof == PROFILE_DRY)        climate_set_phase(ch, PHASE_DRY);
    else if (prof == PROFILE_OFF)        climate_set_phase(ch, PHASE_OFF);
    else prof = 0;
    climate_set_stage_override(ch, prof);
}

int climate_get_stage_override(int ch)
{
    if (ch < 0 || ch >= N_CHAMBERS) return 0;
    return s_stg_override[ch];
}

static float ta_clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

void climate_ta_dose_get(int medium, int stage, ta_dose_t *out)
{
    if (!out) return;
    if (medium < 0 || medium > 1 || stage < 1 || stage > TA_STAGES) { memset(out, 0, sizeof(*out)); return; }
    *out = s_ta_dose[medium][stage - 1];
}

void climate_ta_dose_set(int medium, int stage, const ta_dose_t *d)
{
    if (medium < 0 || medium > 1 || stage < 1 || stage > TA_STAGES || !d) return;
    ta_dose_t v = *d;
    v.grow_ml  = ta_clampf(v.grow_ml,  0, 20);   // Plausi: ml/L-Tippfehler nicht übernehmen
    v.micro_ml = ta_clampf(v.micro_ml, 0, 20);
    v.bloom_ml = ta_clampf(v.bloom_ml, 0, 20);
    v.extra_ml = ta_clampf(v.extra_ml, 0, 20);
    v.ec_lo    = ta_clampf(v.ec_lo,    0, 5);
    v.ec_hi    = ta_clampf(v.ec_hi,    0, 5);
    if (v.ec_hi < v.ec_lo) v.ec_hi = v.ec_lo;
    if (memcmp(&s_ta_dose[medium][stage - 1], &v, sizeof(v)) == 0) return;   // nur echte Änderung persistieren
    s_ta_dose[medium][stage - 1] = v;
    if (nvsu_save("grow", medium ? "tadose2" : "tadose", s_ta_dose[medium], sizeof(s_ta_dose[medium])))
        ESP_LOGI(TAG, "TA-Dosierung %s Stadium %d gespeichert", medium ? "Erde" : "Hydro/Coco", stage);
}

int climate_medium(int ch) { return (ch >= 0 && ch < N_CHAMBERS) ? s_medium[ch] : 0; }

void climate_set_medium(int ch, int m)
{
    if (ch < 0 || ch >= N_CHAMBERS || m < 0 || m > 2) return;
    if (s_medium[ch] == (uint8_t)m) return;              // nur echte Änderung persistieren
    s_medium[ch] = (uint8_t)m;
    nvsu_save("grow", "medium", s_medium, sizeof(s_medium));
    ESP_LOGI(TAG, "Kammer %c Substrat → %d", 'A' + ch, m);
}

float climate_res_liters(int ch) { return (ch >= 0 && ch < N_CHAMBERS) ? s_res_liters[ch] : 0; }

void climate_set_res_liters(int ch, float l)
{
    if (ch < 0 || ch >= N_CHAMBERS) return;
    l = ta_clampf(l, 0, 1000);                           // Plausi: 0..1000 L
    if (l == s_res_liters[ch]) return;                   // nur echte Änderung persistieren
    s_res_liters[ch] = l;
    nvsu_save("grow", "resl", s_res_liters, sizeof(s_res_liters));
    ESP_LOGI(TAG, "Kammer %c Ansatzmenge → %.1f L", 'A' + ch, l);
}

void climate_ta_climate_get(int stage, ta_climate_t *out)
{
    if (!out) return;
    if (stage < 1 || stage > TA_STAGES) { memset(out, 0, sizeof(*out)); return; }
    *out = s_ta_climate[stage - 1];
}

void climate_ta_climate_set(int stage, const ta_climate_t *c)
{
    if (!c || stage < 1 || stage > TA_STAGES) return;
    ta_climate_t v = *c;
    v.vpd_target   = ta_clampf(v.vpd_target,   0, 5);
    v.vpd_deadband = ta_clampf(v.vpd_deadband,  0, 2);
    v.temp_day     = ta_clampf(v.temp_day,      0, 50);
    v.temp_night   = ta_clampf(v.temp_night,    0, 50);
    v.temp_deadband= ta_clampf(v.temp_deadband, 0, 5);
    v.rh_day       = ta_clampf(v.rh_day,        0, 100);
    v.rh_night     = ta_clampf(v.rh_night,      0, 100);
    if (v.co2_target > 5000) v.co2_target = 5000;
    if (v.light_pct  > 100)  v.light_pct  = 100;
    if (v.light_on_h > 24)   v.light_on_h = 24;
    if (memcmp(&s_ta_climate[stage - 1], &v, sizeof(v)) == 0) return;
    s_ta_climate[stage - 1] = v;
    if (nvsu_save("grow", "taclimate", s_ta_climate, sizeof(s_ta_climate)))
        ESP_LOGI(TAG, "TA-Klimaprofil Stadium %d gespeichert", stage);
}

// ── Licht-/Alarm-Teil der Stadien-Profile (ta_profile_t) ───────────────────────────────────
// Defaults = Werte der frueheren Phasenprofile (Seeds/Wuchs/Bluete). Auf einem Geraet mit
// vorhandener Konfiguration ersetzt migrate_ta_profiles() sie einmalig durch dessen echte Werte.
static ta_profile_t s_ta_prof[TA_STAGES] = {
    //  dli   Tmax  rHmax Tmin  ramp ppfd co2max  -  start co2day lmode -
    { 12.0f, 30.0f, 90.0f, 16.0f, 15, 200,    0, 0,  6, 1, 0, 0 },   // 1 Erste Wurzeln
    { 12.0f, 30.0f, 90.0f, 16.0f, 15, 200,    0, 0,  6, 1, 0, 0 },   // 2 Erste echte Blätter
    { 30.0f, 31.0f, 80.0f, 15.0f, 15, 500, 1800, 0,  6, 1, 0, 0 },   // 3 Wachstum
    { 40.0f, 30.0f, 68.0f, 15.0f, 20, 800, 2000, 0,  8, 1, 0, 0 },   // 4 Vorblüte
    { 40.0f, 30.0f, 68.0f, 15.0f, 20, 800, 2000, 0,  8, 1, 0, 0 },   // 5 Blüte
    { 40.0f, 30.0f, 68.0f, 15.0f, 20, 800, 2000, 0,  8, 1, 0, 0 },   // 6 Reifung
    { 40.0f, 30.0f, 68.0f, 15.0f, 20, 800, 2000, 0,  8, 1, 0, 0 },   // 7 Spülen
};

void climate_ta_profile_get(int stage, ta_profile_t *out)
{
    if (!out) return;
    if (stage < 1 || stage > TA_STAGES) { memset(out, 0, sizeof(*out)); return; }
    *out = s_ta_prof[stage - 1];
}

void climate_ta_profile_set(int stage, const ta_profile_t *p)
{
    if (!p || stage < 1 || stage > TA_STAGES) return;
    ta_profile_t v = *p;
    v.dli_target     = ta_clampf(v.dli_target,     0, 80);
    v.temp_alarm     = ta_clampf(v.temp_alarm,     0, 60);
    v.rh_alarm       = ta_clampf(v.rh_alarm,       0, 100);
    v.temp_min_alarm = ta_clampf(v.temp_min_alarm, 0, 40);
    if (v.ramp_min > 240)        v.ramp_min = 240;
    if (v.ppfd_target > 2500)    v.ppfd_target = 2500;
    if (v.co2_max_alarm > 10000) v.co2_max_alarm = 10000;
    if (v.light_start_h > 23)    v.light_start_h = 23;
    v.co2_only_daylight = v.co2_only_daylight ? 1 : 0;
    v.light_mode        = v.light_mode ? 1 : 0;
    v._rsv = 0; v._rsv2 = 0;
    if (memcmp(&s_ta_prof[stage - 1], &v, sizeof(v)) == 0) return;
    s_ta_prof[stage - 1] = v;
    if (nvsu_save("grow", "taprof", s_ta_prof, sizeof(s_ta_prof)))
        ESP_LOGI(TAG, "Stadien-Profil %d (Licht/Alarme) gespeichert", stage);
}

// Einmalige Uebernahme beim ersten Start mit dieser Firmware (Blob "taprof" fehlt noch):
// jedes Stadium erbt Licht-Start, Rampe, DLI/PPFD und Alarme von der Phase, aus der es sie
// BISHER bezog → das Regelverhalten aendert sich durch das Update nicht. Laeuft eine Kammer
// gerade mit einem Stadium auf einer ANDEREN Phase als der Standard-Zuordnung (z.B. „Erste
// Wurzeln" auf Stecklinge statt Seeds), gewinnt deren tatsaechliche Phase (Kammer A zuletzt).
static void migrate_ta_profiles(void)
{
    int src[TA_STAGES + 1];
    for (int st = 1; st <= TA_STAGES; st++) src[st] = k_stg2ph[st];
    for (int ch = N_CHAMBERS - 1; ch >= 0; ch--) {
        int ov = s_stg_override[ch];
        if (ov >= 1 && ov <= TA_STAGES && s_phase[ch] < PHASE_DRY) src[ov] = s_phase[ch];
    }
    bool clim_changed = false;
    for (int st = 1; st <= TA_STAGES; st++) {
        const phase_setpoints_t *p = &sp[src[st]];
        ta_profile_t *t = &s_ta_prof[st - 1];
        memset(t, 0, sizeof(*t));
        t->dli_target        = s_dli_tgt[src[st]];
        t->temp_alarm        = p->temp_alarm;
        t->rh_alarm          = p->rh_alarm;
        t->temp_min_alarm    = p->temp_min_alarm;
        t->ramp_min          = p->ramp_min;
        t->ppfd_target       = s_ppfd_tgt[src[st]];
        t->co2_max_alarm     = p->co2_max_alarm;
        t->light_start_h     = p->light_start_h;
        t->co2_only_daylight = p->co2_only_daylight;
        t->light_mode        = s_light_mode[src[st]];
        // „Licht h = 0" hiess bisher „aus der Phase uebernehmen" → jetzt ausschreiben
        if (s_ta_climate[st - 1].light_on_h == 0) { s_ta_climate[st - 1].light_on_h = p->light_on_h; clim_changed = true; }
    }
    nvsu_save("grow", "taprof", s_ta_prof, sizeof(s_ta_prof));
    if (clim_changed) nvsu_save("grow", "taclimate", s_ta_climate, sizeof(s_ta_climate));
    ESP_LOGW(TAG, "Stadien-Profile: Licht/Alarme einmalig aus den Phasenprofilen uebernommen");
}

// Wirksame Sollwerte der Kammer — siehe climate_control.h.
bool climate_effective_profile(int ch, eff_profile_t *out)
{
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    int prof = climate_profile(ch);
    out->profile = (uint8_t)prof;
    if (prof == PROFILE_OFF) return false;
    if (prof == PROFILE_DRY) {                       // Trocknen = Phasenprofil PHASE_DRY, nie Licht-Lock
        out->sp          = sp[PHASE_DRY];
        out->dli_target  = s_dli_tgt[PHASE_DRY];
        out->ppfd_target = s_ppfd_tgt[PHASE_DRY];
        out->light_mode  = s_light_mode[PHASE_DRY];
        return true;
    }
    const ta_climate_t *c = &s_ta_climate[prof - 1];
    const ta_profile_t *t = &s_ta_prof[prof - 1];
    phase_setpoints_t *s = &out->sp;
    *s = sp[k_stg2ph[prof]];                         // Grundlage (alle Felder werden unten ersetzt)
    s->vpd_target = c->vpd_target;   s->vpd_deadband  = c->vpd_deadband;
    s->temp_day   = c->temp_day;     s->temp_night    = c->temp_night;   s->temp_deadband = c->temp_deadband;
    s->rh_day     = c->rh_day;       s->rh_night      = c->rh_night;
    s->co2_target = c->co2_target;   s->light_pct     = c->light_pct;
    if (c->light_on_h > 0) s->light_on_h = c->light_on_h;
    s->light_start_h     = t->light_start_h;
    s->ramp_min          = t->ramp_min;
    s->co2_only_daylight = t->co2_only_daylight;
    s->temp_alarm        = t->temp_alarm;
    s->rh_alarm          = t->rh_alarm;
    s->temp_min_alarm    = t->temp_min_alarm;
    s->co2_max_alarm     = t->co2_max_alarm;
    out->dli_target  = t->dli_target;
    out->ppfd_target = t->ppfd_target;
    out->light_mode  = t->light_mode;
    if (climate_af_mode(ch)) {                       // Autoflower: fester Lichtplan hat Vorrang
        s->light_on_h    = climate_af_light_on(ch);
        s->light_start_h = climate_af_light_start(ch);
    }
    return true;
}

void climate_ta_ph_get(float *lo, float *hi)
{
    if (lo) *lo = s_ta_ph[0];
    if (hi) *hi = s_ta_ph[1];
}

void climate_ta_ph_set(float lo, float hi)
{
    lo = ta_clampf(lo, 0, 14); hi = ta_clampf(hi, 0, 14);
    if (hi < lo) hi = lo;
    if (lo == s_ta_ph[0] && hi == s_ta_ph[1]) return;   // nur echte Änderung persistieren
    s_ta_ph[0] = lo; s_ta_ph[1] = hi;
    if (nvsu_save("grow", "taph", s_ta_ph, sizeof(s_ta_ph)))
        ESP_LOGI(TAG, "TA-pH-Korridor %.1f–%.1f gespeichert", s_ta_ph[0], s_ta_ph[1]);
}

void climate_get_grow(int ch, uint32_t *start_epoch, uint16_t *total_days)
{
    if (ch < 0 || ch >= N_CHAMBERS) ch = 0;
    if (start_epoch) *start_epoch = s_grow_start[ch];
    if (total_days)  *total_days  = s_grow_days[ch];
}

void climate_set_grow(int ch, uint32_t start_epoch, uint16_t total_days)
{
    if (ch < 0 || ch >= N_CHAMBERS) return;
    s_grow_start[ch] = start_epoch;
    if (total_days > 0) s_grow_days[ch] = total_days;
    bool ok = nvsu_set_u32("grow", ch == 0 ? "gstart0" : "gstart1", s_grow_start[ch]);
    ok &= nvsu_set_u16("grow", ch == 0 ? "gdays0" : "gdays1", s_grow_days[ch]);
    if (ok) ESP_LOGI(TAG, "Grow Kammer %c: start=%lu, %u Tage", 'A' + ch,
                     (unsigned long)s_grow_start[ch], s_grow_days[ch]);
}

esp_err_t climate_config_init(void)
{
    load_phase_nvs();
    climate_load_setpoints();      // überschreibt Defaults falls in NVS vorhanden
    load_global_nvs();             // globale Config (Buzzer/Lüfter/Lockout)
    load_grow_nvs();               // Grow-Start/Dauer (Ernte-Timer)
    manual_load();                 // manuelle Overrides iFan/Humid/Clip (überleben Reboot)
    nvsu_load_partial("grow", "dlitgt", s_dli_tgt, sizeof(s_dli_tgt), NULL);  // DLI-Ziele
    nvsu_load_partial("grow", "lmode",   s_light_mode, sizeof(s_light_mode), NULL); // %/PPFD
    nvsu_load_partial("grow", "ppfdtgt", s_ppfd_tgt,   sizeof(s_ppfd_tgt),   NULL); // PPFD-Ziele
    nvsu_load_partial("grow", "tempoff", s_temp_off,   sizeof(s_temp_off),   NULL); // Temp-Offsets
    nvsu_load_partial("grow", "rhoff",   s_rh_off,     sizeof(s_rh_off),     NULL); // rH-Offsets
    // TA-Düngeschema: exakte Größenprüfung (wie "setpoints") — ändert sich ta_dose_t
    // in einer künftigen FW, greifen sicher die Defaults statt verschobener Felder.
    nvsu_load("grow", "tadose",    s_ta_dose[0],    sizeof(s_ta_dose[0]));    // Dosen Hydro/Coco
    nvsu_load("grow", "tadose2",   s_ta_dose[1],    sizeof(s_ta_dose[1]));    // Dosen Erde
    nvsu_load("grow", "taph",      s_ta_ph,         sizeof(s_ta_ph));         // pH-Korridor
    nvsu_load("grow", "taclimate", s_ta_climate,    sizeof(s_ta_climate));    // Klimaprofile je Stadium
    nvsu_load("grow", "stgov",     s_stg_override,  sizeof(s_stg_override));  // Profil-Override je Kammer
    for (int ch = 0; ch < N_CHAMBERS; ch++) {
        if (s_stg_override[ch] > PROFILE_OFF) s_stg_override[ch] = 0;
        // Alt-Zustand: Stadium-Override gesetzt, Kammer stand aber auf Trocknen/Aus (das gewann
        // bisher) → als Override uebernehmen, damit die Kammer nach dem Update nicht anspringt.
        if (s_stg_override[ch] >= 1 && s_stg_override[ch] <= TA_STAGES && !s_plan_en[ch]) {
            if (s_phase[ch] == PHASE_DRY) s_stg_override[ch] = PROFILE_DRY;
            if (s_phase[ch] == PHASE_OFF) s_stg_override[ch] = PROFILE_OFF;
        }
    }
    // Licht-/Alarm-Teil der Stadien-Profile; fehlt der Blob → einmalig aus den Phasen uebernehmen
    if (!nvsu_load("grow", "taprof", s_ta_prof, sizeof(s_ta_prof))) migrate_ta_profiles();
    nvsu_load_partial("grow", "medium", s_medium,     sizeof(s_medium),     NULL); // Substrat je Kammer
    nvsu_load_partial("grow", "resl",   s_res_liters, sizeof(s_res_liters), NULL); // Ansatzmenge je Kammer
    // Sanitisieren: unbekanntes Substrat → Hydro (alte/fremde Blobs).
    for (int ch = 0; ch < N_CHAMBERS; ch++)
        if (s_medium[ch] > 2) s_medium[ch] = 0;
    return ESP_OK;
}

void climate_set_phase(int chamber, grow_phase_t p)
{
    if (chamber < 0 || chamber >= N_CHAMBERS || p > PHASE_OFF) return;
    s_phase[chamber] = p;
    nvsu_set_u8("grow", chamber == 0 ? "ph0" : "ph1", p);
    ESP_LOGI(TAG, "Kammer %c Phase → %s", 'A' + chamber, climate_phase_name(p));
}

grow_phase_t climate_get_phase(int chamber)
{
    if (chamber < 0 || chamber >= N_CHAMBERS) return PHASE_OFF;
    // Abgeleitet aus dem EINEN Profil der Kammer (Override > Plan > Basis), damit Phase und
    // Stadium nie auseinanderlaufen.
    int p = climate_profile(chamber);
    if (p == PROFILE_OFF) return PHASE_OFF;
    if (p == PROFILE_DRY) return PHASE_DRY;
    return (grow_phase_t)k_stg2ph[p];
}

void climate_set_chamber_auto(int chamber, bool on)
{
    if (chamber < 0 || chamber >= N_CHAMBERS) return;
    s_chamber_auto[chamber] = on;
    nvsu_set_u8("grow", chamber == 0 ? "auto0" : "auto1", on ? 1 : 0);
    ESP_LOGI(TAG, "Kammer %c Automatik → %s", 'A' + chamber, on ? "AN" : "AUS");
}

bool climate_get_chamber_auto(int chamber)
{
    return (chamber >= 0 && chamber < N_CHAMBERS) ? s_chamber_auto[chamber] : false;
}

void climate_set_sensor(int chamber, sensor_src_t src, const uint8_t mac[6])
{
    if (chamber < 0 || chamber >= N_SENS) return;   // inkl. Dachboden-Slot
    s_csens[chamber].src = (uint8_t)src;
    if (mac) memcpy(s_csens[chamber].mac, mac, 6);
    nvsu_save("grow", "csens", s_csens, sizeof(s_csens));
    ESP_LOGI(TAG, "Kammer %c Sensor-Quelle → %d", 'A' + chamber, src);
}

void climate_get_sensor(int chamber, sensor_src_t *src, uint8_t mac[6])
{
    if (chamber < 0 || chamber >= N_SENS) return;   // inkl. Dachboden-Slot
    if (src) *src = (sensor_src_t)s_csens[chamber].src;
    if (mac) memcpy(mac, s_csens[chamber].mac, 6);
}

const char  *climate_phase_name(grow_phase_t p) { return p == PHASE_OFF ? "Aus" : (p < PHASE_MAX ? k_names[p] : "?"); }
phase_setpoints_t *climate_setpoints(grow_phase_t p) { return p < PHASE_MAX ? &sp[p] : NULL; }
