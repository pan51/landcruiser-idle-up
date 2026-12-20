/* Idle-up-Modul GRJ78 – Steuerlogik, Aufruf jede Millisekunde */
#include "logic.h"
#include "config.h"

static float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

static void fault_check(bool cond, uint16_t *cnt, uint8_t code, uint8_t *fault)
{
    if (cond) {
        if (*cnt < 0xFFFF) (*cnt)++;
        if (*cnt >= FAULT_DEBOUNCE_MS && *fault == F_NONE) *fault = code;
    } else if (*cnt) {
        (*cnt)--;
    }
}

void logic_init(logic_t *L, bool calibrated, float l1, float l2, cal_save_fn save)
{
    *L = (logic_t){0};
    L->st = ST_OFF;
    L->pmin[0] = L->pmin[1] = 1.0f;
    L->armed = !REQUIRE_SWITCH_CYCLE;
    L->calibrated = calibrated;
    L->lift[0] = calibrated ? l1 : DEFAULT_LIFT;
    L->lift[1] = calibrated ? l2 : DEFAULT_LIFT;
    L->save = save;
}

void logic_step(logic_t *L, const lin_t *in0, lout_t *out)
{
    /* Massebezug: Das Steuergeraet misst gegen EPA, das Modul gegen Karosseriemasse. Mit dem
       gemessenen Versatz c werden alle Eingaenge auf EPA umgerechnet und die Ausgabe zurueck.
       Im Durchreichbetrieb hebt sich c exakt auf (Ausgabe = Messwert). */
    const float c_raw = (EPA_SENSE && in0->vepa > -EPA_MAX && in0->vepa < EPA_MAX) ? in0->vepa : 0.0f;
    L->epa += 0.5f * (c_raw - L->epa);                   /* ca. 2 ms, wie die Eingangsfilter */
    const float c = L->epa;
    const bool epa_settled = (c_raw - c) < 0.01f && (c - c_raw) < 0.01f;   /* waehrend eines Massesprungs nichts lernen */
    lin_t inl = *in0;
    inl.vpa -= c; inl.vpa2 -= c; inl.vcpa -= c; inl.vcp2 -= c;
    const lin_t *in = &inl;
    const uint32_t now = in->now;
    if (!in->adc_ok && L->fault == F_NONE) L->fault = F_ADC;

    /* Zeitfenster gelatcht: ein Ueberlauf von now (nach 49,7 Tagen) oeffnet
       weder das Kalibrierfenster noch die Startphase erneut. */
    if (now > STARTUP_MS) L->started = true;
    if (now > CAL_WINDOW_MS) L->win_closed = true;
    const bool started = L->started;

    /* ---------- Schalter entprellen (50 ms) ---------- */
    if (in->sw_raw != L->sw_raw_last) { L->sw_cnt = 0; L->sw_raw_last = in->sw_raw; }
    else if (L->sw_cnt < 50 && ++L->sw_cnt == 50 && L->sw != in->sw_raw) {
        L->sw = in->sw_raw;
        if (!L->win_closed) L->cal_edges++;
        if (L->st == ST_CAL && now - L->st_t0 >= 3000u) {
            /* aktuelle Pedalstellung als Anhebung uebernehmen */
            float l1 = L->pf[0] - L->pmin[0], l2 = L->pf[1] - L->pmin[1];
            bool ok = l1 >= LIFT_MIN && l1 <= LIFT_MAX && l2 >= LIFT_MIN && l2 <= LIFT_MAX &&
                      (l2 - l1 < 0.05f + 0.3f * l1) && (l1 - l2 < 0.05f + 0.3f * l1) &&
                      L->idle_ok && L->fault == F_NONE;
            if (ok && L->save) ok = L->save(l1, l2);
            if (ok) { L->lift[0] = l1; L->lift[1] = l2; L->calibrated = true; L->st = ST_OFF; L->armed = false; }
            L->cal_result = ok ? 1 : 2;
            L->cal_result_t = now;
        }
    }
    /* Handbremse entprellen; geloest wirkt sofort, angezogen erst nach HB_DEBOUNCE_MS */
    if (!REQUIRE_HANDBRAKE) L->hb = true;
    else if (!in->hb_raw) { L->hb = false; L->hb_cnt = 0; }
    else if (L->hb_cnt < HB_DEBOUNCE_MS) { if (++L->hb_cnt == HB_DEBOUNCE_MS) L->hb = true; }

    /* Freigabe: S1 muss nach dem Einschalten einmal stabil "aus" gewesen sein */
    if (L->sw_cnt >= 50 && !L->sw) L->armed = true;
    if (L->st == ST_OFF && !L->win_closed && L->cal_edges >= CAL_EDGES) {
        L->st = ST_CAL;
        L->st_t0 = now;
    }

    /* ---------- Verhaeltnisse, Leerlaufwerte lernen ---------- */
    const bool ref_ok = in->vcpa > VREF_MIN && in->vcpa < VREF_MAX && in->vcp2 > VREF_MIN && in->vcp2 < VREF_MAX;
    float p[2] = { 0, 0 };
    if (ref_ok) { p[0] = in->vpa / in->vcpa; p[1] = in->vpa2 / in->vcp2; }
    const float a = 0.05f;                       /* ca. 20 ms */
    L->pf[0] += a * (p[0] - L->pf[0]);
    L->pf[1] += a * (p[1] - L->pf[1]);

    const bool in_ok = ref_ok && in->vpa > VPA_MIN && in->vpa < VPA_MAX && in->vpa2 > VPA2_MIN && in->vpa2 < VPA2_MAX;
    if (started && in_ok && epa_settled) {
        if (L->pf[0] < L->pmin[0]) L->pmin[0] = L->pf[0];
        if (L->pf[1] < L->pmin[1]) L->pmin[1] = L->pf[1];
        if (L->pf[0] < L->pmin[0] + 0.01f) {     /* Pedal losgelassen */
            float d = in->vpa2 - in->vpa;
            if (L->delta_n < 200) L->delta += (d - L->delta) / (float)(++L->delta_n);
            else L->delta += 0.002f * (d - L->delta);
        }
    }
    /* Gelernter Leerlauf plausibel? War das Pedal seit dem Start nie losgelassen,
       liegt pmin zu hoch und die Untergrenze waere Pedalstellung + Anhebung. */
    if (ref_ok) {
        const float i1 = L->pmin[0] * in->vcpa, i2 = L->pmin[1] * in->vcp2;
        L->idle_ok = L->delta_n >= 200 && i1 >= IDLE_VPA_MIN && i1 <= IDLE_VPA_MAX &&
                     i2 >= IDLE_VPA2_MIN && i2 <= IDLE_VPA2_MAX;
    } else {
        L->idle_ok = false;
    }

    /* ---------- Plausibilitaet ---------- */
    if (started) {
        fault_check(!ref_ok, &L->fc[0], F_VREF, &L->fault);
        fault_check(in->vpa <= VPA_MIN || in->vpa >= VPA_MAX, &L->fc[1], F_VPA, &L->fault);
        fault_check(in->vpa2 <= VPA2_MIN || in->vpa2 >= VPA2_MAX, &L->fc[2], F_VPA2, &L->fault);
        float dd = (in->vpa2 - in->vpa) - L->delta;
        bool corr_bad = L->delta_n >= 200 && in->vpa2 < CORR_CHECK_BELOW && (dd > CORR_TOL || -dd > CORR_TOL);
        fault_check(corr_bad, &L->fc[3], F_CORR, &L->fault);
    }

    /* ---------- Sollwerte und DAC ---------- */
    const float vref[2] = { in->vcpa, in->vcp2 }, fb[2] = { in->fb1, in->fb2 }, raw[2] = { in->vpa, in->vpa2 };
    float oe[2];                                         /* Ausgabe bezogen auf EPA */
    const float out_lo = DAC_VMIN * OUT_GAIN + 0.05f;    /* darunter kann die Stufe nicht */
    for (int i = 0; i < 2; i++) {
        float floor_p = L->pmin[i] + clampf(L->lift[i], 0.0f, LIFT_MAX) * L->r;
        float o = p[i] > floor_p ? p[i] : floor_p;           /* max(Pedal, Untergrenze) */
        oe[i] = ref_ok ? o * vref[i] : raw[i];
        out->out_v[i] = oe[i] + c;                       /* gegen Modulmasse */
        float err = out->out_v[i] - fb[i];
        if (started && out->out_v[i] < 4.7f && out->out_v[i] > out_lo)
            L->corr[i] = clampf(L->corr[i] + 0.002f * err, -0.2f, 0.2f);
        out->dac_v[i] = clampf((out->out_v[i] + L->corr[i]) / OUT_GAIN, DAC_VMIN, DAC_VMAX);
    }
    if (FB_CHECK && now > STARTUP_MS + 100u && started) {
        bool fb_bad = false, fb_gross = false;
        for (int i = 0; i < 2; i++) {
            float e = out->out_v[i] - fb[i];
            if (out->out_v[i] < 4.7f && out->out_v[i] > out_lo && (e > FB_TOL || -e > FB_TOL)) fb_bad = true;
            if (-e > FB_FAST_TOL) fb_gross = true;       /* Ausgang deutlich zu hoch */
        }
        fault_check(fb_bad, &L->fc[4], F_FB, &L->fault);
        /* Ausgang viel hoeher als gewollt (Opamp/DAC defekt): nicht 50 ms warten */
        if (fb_gross) { if (++L->fbfast >= FB_FAST_MS && L->fault == F_NONE) L->fault = F_FB; }
        else L->fbfast = 0;
    }
    /* Was das ECU bei angezogenem Relais sieht, muss im Korrelationsfenster bleiben */
    {
        float od = oe[1] - oe[0];
        bool oc_bad = (L->st == ST_ENGAGE || L->st == ST_ACTIVE) && oe[1] < CORR_CHECK_BELOW &&
                      (od < OUTCORR_MIN || od > OUTCORR_MAX);
        fault_check(oc_bad, &L->fc[6], F_OUTCORR, &L->fault);
    }

    /* ---------- Zustandsautomat ---------- */
    const float dr = 1.0f / (float)RAMP_MS;
    bool pump = false;
    if (L->fault != F_NONE && L->st != ST_OFF) { L->st = ST_OFF; L->r = 0.0f; }
    /* Handbremse geloest: sofort aus (ohne Rampe), danach S1 erst aus und wieder an */
    if (!L->hb && (L->st == ST_ENGAGE || L->st == ST_ACTIVE)) {
        L->st = ST_RELEASE; L->st_t0 = now; L->r = 0.0f; L->armed = false;
    }
    switch (L->st) {
    case ST_OFF:
        L->r = 0.0f;
        if (L->sw && L->armed && L->hb && L->idle_ok && L->fault == F_NONE && L->win_closed) { L->st = ST_ENGAGE; L->st_t0 = now; }
        break;
    case ST_ENGAGE:                              /* Ausgang = Pedal, Relais schliesst */
        pump = true; L->r = 0.0f;
        if (!L->sw) { L->st = ST_RELEASE; L->st_t0 = now; }
        else if (now - L->st_t0 >= RELAY_SETTLE_MS) L->st = ST_ACTIVE;
        break;
    case ST_ACTIVE:
        pump = true;
        if (L->sw) { L->r += dr; if (L->r > 1.0f) L->r = 1.0f; }
        else { L->r -= dr; if (L->r <= 0.0f) { L->r = 0.0f; L->st = ST_RELEASE; L->st_t0 = now; } }
        break;
    case ST_RELEASE:                             /* Ausgang = Pedal, Relais oeffnet */
        L->r = 0.0f;
        if (now - L->st_t0 >= RELAY_SETTLE_MS) L->st = ST_OFF;
        break;
    case ST_CAL:
        L->r = 0.0f;
        break;
    }
    out->pump = pump && L->fault == F_NONE;

    /* ---------- Status-LED ---------- */
    bool led;
    if (L->cal_result && now - L->cal_result_t < 2000u) {
        led = L->cal_result == 1 ? true : ((now - L->cal_result_t) % 400u < 200u);
    } else if (L->fault != F_NONE) {
        uint32_t t = now % (L->fault * 400u + 1500u);
        led = t < L->fault * 400u && (t % 400u) < 200u;
    } else if (L->st == ST_CAL) {
        led = (now % 200u) < 100u;
    } else if (L->st == ST_OFF && L->sw && L->armed && (!L->hb || !L->idle_ok)) {
        uint32_t t = now % 1500u;                    /* Doppelblitz: wartet auf Handbremse
                                                        bzw. losgelassenes Pedal */
        led = t < 100u || (t >= 250u && t < 350u);
    } else if (L->st == ST_ACTIVE || L->st == ST_ENGAGE) {
        led = L->r >= 1.0f ? true : ((now % 500u) < 250u);
    } else {
        led = L->calibrated ? false : ((now % 3000u) < 50u);
    }
    out->led = led;
}
