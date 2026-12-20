/* PC-Test der Steuerlogik (19 Szenarien): gcc -Isrc test/test_logic.c src/logic.c -lm */
#include <stdio.h>
#include <math.h>
#include "logic.h"
#include "config.h"

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FEHLER %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* Pedalmodell: Winkel 0..1 -> VPA, VPA2 (Toyota-typisch, VPA2 = VPA + 0,8 V) */
static float ped = 0.0f;
static float vpa(void)  { return 0.80f + ped * 3.2f; }
static float vpa2(void) { float v = vpa() + 0.80f; return v > 4.98f ? 4.98f : v; }

/* Ausgangsstufe: DAC x Verstaerkung (mit 1 % Fehler + 20 mV Offset), Saettigung 4,97 V */
static float fb_state[2];
static bool broken = false;
static float saved_l1 = -1, saved_l2 = -1;
static bool save_cb(float a, float b) { saved_l1 = a; saved_l2 = b; return true; }

static logic_t L;
static lout_t o;
static uint32_t t = 0;
static bool sw = false;
static bool hb = true;
static int pump_toggles = 0;
static float gofs = 0.0f;        /* Masseversatz: EPA liegt um gofs ueber der Modulmasse */
static float vepa_meas = 0.0f;   /* was das Modul an J1-5 misst (offen: +3,3 V)           */
static bool epa_open = false;

static void step(int ms)
{
    for (int k = 0; k < ms; k++) {
        vepa_meas = epa_open ? 3.3f : gofs;
        lin_t in = { .now = t, .adc_ok = true, .vpa = vpa() + gofs, .vpa2 = vpa2() + gofs, .vcpa = 5.0f + gofs, .vcp2 = 4.98f + gofs,
                     .fb1 = fb_state[0], .fb2 = fb_state[1], .sw_raw = sw, .hb_raw = hb, .vepa = vepa_meas };
        logic_step(&L, &in, &o);
        for (int i = 0; i < 2; i++) {
            float v = o.dac_v[i] * OUT_GAIN * 1.01f + 0.02f;
            if (v > 4.97f) v = 4.97f;
            if (broken && i == 1) v = 0.0f;
            fb_state[i] += 0.5f * (v - fb_state[i]);
        }
        if (o.pump) pump_toggles++;
        t++;
    }
}

int main(void)
{
    logic_init(&L, false, 0, 0, save_cb);

    /* 1) Start, Schalter aus: Durchreichen, kein Relais */
    step(1500);
    CHECK(!o.pump, "Relais darf nicht anziehen");
    CHECK(fabsf(o.out_v[0] - vpa()) < 0.01f, "out1 %.3f != VPA %.3f", o.out_v[0], vpa());
    CHECK(fabsf(fb_state[1] - vpa2()) < 0.02f, "Ruecklese-Regelung %.3f vs %.3f", fb_state[1], vpa2());
    CHECK(L.fault == F_NONE, "Fehler %d", L.fault);

    /* 2) innerhalb der ersten 5 s eingeschaltet -> noch nicht aktiv */
    sw = true; step(1000);
    CHECK(L.st == ST_OFF, "vor Ablauf des Kalibrierfensters aktiv (st=%d)", L.st);
    step(3000);                               /* t = 5,5 s */
    CHECK(L.st != ST_OFF && o.pump, "Idle-up sollte jetzt aktiv sein (st=%d)", L.st);
    step(1100);
    float floor1 = L.pmin[0] + DEFAULT_LIFT;
    CHECK(L.r >= 1.0f, "Rampe nicht fertig r=%.2f", L.r);
    CHECK(fabsf(o.out_v[0] / 5.0f - floor1) < 0.002f, "Untergrenze falsch: %.3f V", o.out_v[0]);
    CHECK(fabsf(o.out_v[0] - (vpa() + DEFAULT_LIFT * 5.0f)) < 0.01f, "Anhebung sollte %.2f V sein: %.3f / %.3f", DEFAULT_LIFT * 5.0f, o.out_v[0], vpa());
    CHECK(fabsf((o.out_v[1] - o.out_v[0]) - (vpa2() - vpa())) < 0.01f, "Kanalabstand veraendert");
    CHECK(L.fault == F_NONE, "Fehler %d nach Anhebung", L.fault);

    /* 3) Pedal ueber die Anhebung -> Originalsignal */
    ped = 0.5f; step(200);
    CHECK(fabsf(o.out_v[0] - vpa()) < 0.01f && fabsf(o.out_v[1] - vpa2()) < 0.01f, "Pedal oberhalb nicht durchgereicht");
    ped = 1.0f; step(200);
    CHECK(fabsf(o.out_v[0] - vpa()) < 0.01f, "Vollgas nicht durchgereicht");
    CHECK(L.fault == F_NONE, "Fehler %d bei Vollgas", L.fault);
    ped = 0.0f; step(300);

    /* 4) Ausschalten -> Rampe runter, Relais ab */
    sw = false; step(500);
    CHECK(o.pump && L.r < 0.6f && L.r > 0.3f, "Rampe runter laeuft nicht (r=%.2f)", L.r);
    step(700);
    CHECK(!o.pump && L.st == ST_OFF, "Relais nicht abgefallen (st=%d)", L.st);
    CHECK(fabsf(o.out_v[0] - vpa()) < 0.01f, "nach Aus nicht Durchreichen");

    /* 5) Korrelationsfehler waehrend aktiv -> sofort Bypass */
    sw = true; step(1200);
    CHECK(o.pump, "wieder aktiv erwartet");
    { float save = ped; (void)save; }
    /* VPA2 kurz verfaelscht: Modell umgehen durch Fehlertest mit eigener Eingabe */
    int pumped = 0;
    for (int k = 0; k < 100; k++) {
        lin_t in = { .now = t++, .adc_ok = true, .vpa = vpa(), .vpa2 = vpa() + 1.3f, .vcpa = 5.0f, .vcp2 = 4.98f,
                     .fb1 = fb_state[0], .fb2 = fb_state[1], .sw_raw = sw, .hb_raw = hb };
        logic_step(&L, &in, &o);
        if (o.pump) pumped++;
    }
    CHECK(L.fault == F_CORR, "Korrelationsfehler nicht erkannt (fault=%d)", L.fault);
    CHECK(!o.pump && pumped <= FAULT_DEBOUNCE_MS + 1, "Relais nicht schnell genug ab (%d ms)", pumped);

    /* 6) Ausgangsstufe defekt -> Fehler 5 */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; broken = true;
    step(1000);
    CHECK(L.fault == F_FB, "Ausgangsfehler nicht erkannt (fault=%d)", L.fault);
    broken = false;

    /* 7) Kalibrierung: 5x ein/aus in den ersten 5 s, dann Pedalstellung uebernehmen */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; ped = 0.0f;
    for (int i = 0; i < 300; i++) step(1);
    for (int i = 0; i < 5; i++) { sw = true; step(150); sw = false; step(150); }
    step(100);
    CHECK(L.st == ST_CAL, "Kalibriermodus nicht erreicht (st=%d, edges=%u)", L.st, L.cal_edges);
    CHECK(!o.pump, "im Kalibriermodus kein Relais");
    step(8000);
    ped = 0.10f; step(500);                    /* Pedal auf Wunschdrehzahl */
    sw = true; step(100);
    CHECK(saved_l1 > 0.0f, "Kalibrierwert nicht gespeichert");
    CHECK(fabsf(saved_l1 - 0.10f * 3.2f / 5.0f) < 0.003f, "Lift1 %.4f", saved_l1);
    CHECK(L.st == ST_OFF && L.calibrated, "nach Kalibrierung nicht im Normalbetrieb");
    ped = 0.0f; step(200);
    sw = false; step(200); sw = true; step(1500);   /* aus/an -> aktiv mit neuer Anhebung */
    CHECK(o.pump && fabsf(o.out_v[0] - (0.80f + 0.32f)) < 0.01f, "kalibrierte Anhebung %.3f V", o.out_v[0]);

    /* 8) Referenz fehlt (Stecker ab) -> Fehler, kein Relais */
    for (int k = 0; k < 100; k++) {
        lin_t in = { .now = t++, .adc_ok = true, .vpa = 0, .vpa2 = 0, .vcpa = 0, .vcp2 = 0,
                     .fb1 = fb_state[0], .fb2 = fb_state[1], .sw_raw = true, .hb_raw = hb };
        logic_step(&L, &in, &o);
    }
    CHECK(L.fault != F_NONE && !o.pump, "fehlende Referenz nicht erkannt");

    /* 9) Schalter schon bei Zuendung an -> erst nach Aus/An aktiv */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = true; ped = 0.0f;
    step(8000);
    CHECK(!o.pump && L.st == ST_OFF, "darf ohne Aus/An nicht aktiv werden");
    sw = false; step(200); sw = true; step(200);
    CHECK(o.pump, "nach Aus/An sollte Idle-up aktiv sein");

    /* 10) Handbremse: ohne Handbremse kein Idle-up, Loesen schaltet sofort ab */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; hb = false; ped = 0.0f; broken = false;
    step(6000);
    sw = true; step(500);
    CHECK(!o.pump && L.st == ST_OFF, "ohne Handbremse aktiv geworden");
    hb = true; step(1300);
    CHECK(o.pump && L.r >= 1.0f, "mit Handbremse nicht aktiv (st=%d r=%.2f)", L.st, L.r);
    hb = false; step(2);
    CHECK(L.r == 0.0f && L.st == ST_RELEASE, "Loesen der Handbremse nicht sofort wirksam (st=%d)", L.st);
    step(30);
    CHECK(!o.pump && L.st == ST_OFF, "Relais nach Loesen nicht ab");
    hb = true; step(500);
    CHECK(!o.pump, "darf nach erneutem Anziehen ohne S1-Aus/An nicht wieder aktiv werden");
    sw = false; step(200); sw = true; step(300);
    CHECK(o.pump, "nach S1-Aus/An mit Handbremse wieder aktiv erwartet");
    hb = true;

    /* 11) Pedal schon beim Start getreten -> kein Idle-up, bis es einmal losgelassen war */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; hb = true; ped = 0.30f;
    step(6000);
    sw = true; step(1000);
    CHECK(!o.pump && L.st == ST_OFF, "mit dauernd getretenem Pedal aktiv geworden (Untergrenze waere Pedal + Anhebung)");
    ped = 0.0f; step(1500);
    CHECK(o.pump && L.r >= 1.0f, "nach Loslassen nicht aktiv (st=%d idle_ok=%d)", L.st, L.idle_ok);
    CHECK(fabsf(o.out_v[0] - (vpa() + DEFAULT_LIFT * 5.0f)) < 0.01f, "Untergrenze nicht am echten Leerlauf: %.3f V", o.out_v[0]);

    /* 12) Kanaele ungleich angehoben -> ECU-Korrelationsfenster verletzt -> Fehler 7 */
    logic_init(&L, true, 0.010f, 0.100f, save_cb); t = 0; sw = false; hb = true; ped = 0.0f;
    step(6000); sw = true; step(1500);
    CHECK(L.fault == F_OUTCORR && !o.pump, "Ausgangskorrelation nicht erkannt (fault=%d pump=%d)", L.fault, o.pump);

    /* 13) Kalibrierwert zu gross (Pedal weit getreten) -> verworfen */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; ped = 0.0f; saved_l1 = -1;
    step(300);
    for (int i = 0; i < 5; i++) { sw = true; step(150); sw = false; step(150); }
    step(4000); ped = 0.30f; step(500); sw = true; step(100);
    CHECK(saved_l1 < 0.0f && L.cal_result == 2 && L.st == ST_CAL, "zu grosse Anhebung uebernommen (%.3f)", saved_l1);

    /* 14) Ueberlauf von now: Kalibrierfenster darf sich nicht wieder oeffnen */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; ped = 0.0f;
    step(6000);
    t = 0xFFFFFFFFu - 500u;
    for (int i = 0; i < 5; i++) { sw = true; step(150); sw = false; step(150); }
    step(200);
    CHECK(L.st != ST_CAL, "Kalibriermodus nach Zeitueberlauf erreicht");

    /* 15) Handbremse prellt (50 ms an/aus) -> nie aktiv */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; ped = 0.0f; hb = false;
    step(6000); sw = true;
    int any = 0;
    for (int i = 0; i < 40; i++) { hb = (i & 1); step(50); if (o.pump) any++; }
    CHECK(!any, "Relais bei prellender Handbremse angezogen");
    hb = true;

    /* 17) Masseversatz springt bei aktivem Idle-up (Windenstrom): Anhebung gegen EPA bleibt gleich */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; hb = true; ped = 0.0f; gofs = 0.02f;
    step(6000); sw = true; step(1500);
    CHECK(o.pump && fabsf((o.out_v[0] - gofs) - (vpa() + DEFAULT_LIFT * 5.0f)) < 0.01f, "Anhebung vor dem Sprung: %.3f", o.out_v[0] - gofs);
    gofs = 0.12f; step(400);
    CHECK(L.fault == F_NONE && o.pump, "Fehler %d nach Massesprung", L.fault);
    CHECK(fabsf((o.out_v[0] - gofs) - (vpa() + DEFAULT_LIFT * 5.0f)) < 0.01f, "Anhebung gegen EPA nach dem Sprung: %.3f statt %.3f", o.out_v[0] - gofs, vpa() + DEFAULT_LIFT * 5.0f);
    CHECK(fabsf((o.out_v[1] - o.out_v[0]) - (vpa2() - vpa())) < 0.01f, "Kanalabstand nach Massesprung");
    gofs = 0.0f; step(400);
    CHECK(fabsf(o.out_v[0] - (vpa() + DEFAULT_LIFT * 5.0f)) < 0.01f && L.fault == F_NONE, "Ruecksprung");

    /* 18) EPA-Leitung offen (Pin liest +3,3 V): kein Ausgleich, kein Fehler, Durchreichen exakt */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; hb = true; ped = 0.0f; gofs = 0.05f; epa_open = true;
    step(6000);
    CHECK(L.fault == F_NONE && fabsf(o.out_v[0] - (vpa() + gofs)) < 0.01f, "Durchreichen ohne EPA: %.3f", o.out_v[0]);
    sw = true; step(1500);
    CHECK(o.pump && L.fault == F_NONE, "ohne EPA-Leitung nicht aktiv (fault=%d)", L.fault);
    epa_open = false; gofs = 0.0f;

    /* 19) Ausgang springt weit nach oben (Opamp defekt): Abschaltung nach hoechstens FB_FAST_MS + 1 */
    logic_init(&L, false, 0, 0, save_cb); t = 0; sw = false; hb = true; ped = 0.0f;
    step(6000); sw = true; step(1500);
    CHECK(o.pump, "aktiv erwartet");
    { int n = 0;
      for (int k = 0; k < 40; k++) {
          lin_t in = { .now = t++, .adc_ok = true, .vpa = vpa(), .vpa2 = vpa2(), .vcpa = 5.0f, .vcp2 = 4.98f,
                       .fb1 = 4.9f, .fb2 = 4.9f, .sw_raw = sw, .hb_raw = hb, .vepa = 0 };
          logic_step(&L, &in, &o); if (o.pump) n++;
      }
      CHECK(L.fault == F_FB && n <= FB_FAST_MS, "grobe Abweichung zu langsam erkannt (%d ms, fault=%d)", n, L.fault); }

    /* 16) Ausgang mit hochohmigem DAC: Sollwert bleibt im DAC-Bereich */
    CHECK(o.dac_v[0] >= DAC_VMIN && o.dac_v[0] <= DAC_VMAX, "DAC-Sollwert ausserhalb 0,2..3,1 V");

    printf(fails ? "%d Test(s) fehlgeschlagen\n" : "Alle Tests bestanden\n", fails);
    return fails != 0;
}
