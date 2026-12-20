/* Idle-up-Modul GRJ78 – Steuerlogik (hardwareunabhaengig, auf dem PC testbar) */
#ifndef LOGIC_H
#define LOGIC_H
#include <stdint.h>
#include <stdbool.h>

typedef enum { ST_OFF, ST_ENGAGE, ST_ACTIVE, ST_RELEASE, ST_CAL } state_t;
/* Fehlercodes = Anzahl Blinkimpulse der Status-LED */
enum { F_NONE = 0, F_VREF = 1, F_VPA = 2, F_VPA2 = 3, F_CORR = 4, F_FB = 5, F_ADC = 6, F_OUTCORR = 7 };

typedef struct {
    uint32_t now;                        /* ms seit Reset                         */
    bool adc_ok;
    float vpa, vpa2, vcpa, vcp2;         /* Volt am Stecker                       */
    float fb1, fb2;                      /* Ruecklesen Ausgang (Volt am Stecker)  */
    bool sw_raw;                         /* Schalter S1 (true = an)               */
    bool hb_raw;                         /* Handbremse (true = angezogen)         */
    float vepa;                          /* EPA gegen Modulmasse (V); ohne Messung 0 */
} lin_t;

typedef struct {
    float dac_v[2];                      /* Volt am DAC-Pin (0..VDDA)             */
    float out_v[2];                      /* Sollspannung am Ausgang               */
    bool pump;                           /* Ladungspumpe takten                   */
    bool led;
} lout_t;

typedef bool (*cal_save_fn)(float l1, float l2);

typedef struct {
    state_t st;
    uint32_t st_t0;
    float r;
    float pmin[2], pf[2];
    float delta; uint32_t delta_n;
    float corr[2];
    uint8_t fault;
    uint16_t fc[7]; uint16_t fbfast;
    float epa;                           /* gefilterter Masseversatz (0, wenn ungueltig) */
    bool sw, sw_raw_last; uint16_t sw_cnt;
    bool armed;
    bool hb; uint16_t hb_cnt; bool hb_raw_last;
    uint32_t cal_edges;
    uint8_t cal_result; uint32_t cal_result_t;
    float lift[2];
    bool calibrated;
    bool started, win_closed;           /* gelatcht: kein Rueckfall nach Ueberlauf von now */
    bool idle_ok;                       /* gelernter Leerlauf plausibel           */
    cal_save_fn save;
} logic_t;

void logic_init(logic_t *L, bool calibrated, float l1, float l2, cal_save_fn save);
void logic_step(logic_t *L, const lin_t *in, lout_t *out);

#endif
