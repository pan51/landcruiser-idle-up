/*
 * Idle-up-Modul GRJ78 – Firmware fuer STM32G431KB
 *
 * Pedal VPA/VPA2 -> Puffer -> ADC -> max(Pedal, Untergrenze) -> DAC -> x1,56 -> K1 NO -> ECU
 * Relais K1 zieht nur an, solange PA8 in der Hauptschleife umgeschaltet wird
 * (Ladungspumpe). Absturz, Reset, Fehler -> Relais faellt ab -> Pedal direkt am ECU.
 *
 * Pins (Platine Rev. E):
 *   PA0 ADC1_IN1  VPA_IN       PA4 DAC1_OUT1  DAC_VPA     PA8  PUMP (Relais)
 *   PA1 ADC1_IN2  VPA2_IN      PA5 DAC1_OUT2  DAC_VPA2    PB4  SWITCH_IN (low = an)
 *   PA6 ADC2_IN3  VCPA_MON     PB0 ADC1_IN15  OUT1_FB     PB5  STATUS_LED
 *   PA7 ADC2_IN4  VCP2_MON     PA3 ADC1_IN4   OUT2_FB     PB3  USART2_TX (Debug, J2-6)
 *   PA2 ADC1_IN3  EPA (Sensormasse, 100k/100k gegen +3V3)
 *   PB6 HANDBREMSE (low = angezogen; Q2 sperrt das Relais zusaetzlich in Hardware)
 *   PA9, PA10 liegen auf der Platine an Masse und bleiben analog (nie als Ausgang schalten).
 *
 * Takt: HSI16, keine PLL. ADC asynchron am Systemtakt, 16x Oversampling.
 */
#include "stm32g4xx.h"
#include "config.h"
#include "logic.h"
#include <stdint.h>
#include <stdbool.h>

/* ------------------------------------------------------------------------ */
/* Zeitbasis                                                                 */
/* ------------------------------------------------------------------------ */
static volatile uint32_t g_ms;
static volatile bool g_tick;

void SysTick_Handler(void)
{
    g_ms++;
    g_tick = true;
}

/* ------------------------------------------------------------------------ */
/* Pins                                                                      */
/* ------------------------------------------------------------------------ */
#define PUMP_PORT   GPIOA
#define PUMP_PIN    8u
#define SW_PORT     GPIOB
#define SW_PIN      4u
#define LED_PORT    GPIOB
#define LED_PIN     5u

static inline void pin_set(GPIO_TypeDef *p, uint32_t n, bool on)
{
    p->BSRR = on ? (1u << n) : (1u << (n + 16u));
}

static void gpio_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN;
    (void)RCC->AHB2ENR;

    /* PA8 Ausgang push-pull, zuerst low */
    pin_set(PUMP_PORT, PUMP_PIN, false);
    PUMP_PORT->MODER = (PUMP_PORT->MODER & ~(3u << (PUMP_PIN * 2))) | (1u << (PUMP_PIN * 2));

    /* PB5 LED Ausgang */
    pin_set(LED_PORT, LED_PIN, false);
    LED_PORT->MODER = (LED_PORT->MODER & ~(3u << (LED_PIN * 2))) | (1u << (LED_PIN * 2));

    /* PB4 Eingang. Rev. E: extern 10k nach +12 V, Teiler 100k/39k, Klemmung -> kein interner Pull.
       Nucleo: interner Pull-up, Schalter direkt gegen Masse. */
    SW_PORT->MODER &= ~(3u << (SW_PIN * 2));
    SW_PORT->PUPDR = (SW_PORT->PUPDR & ~(3u << (SW_PIN * 2))) | ((BOARD_NUCLEO ? 1u : 0u) << (SW_PIN * 2));

    /* PB6 Eingang Handbremse (extern: Teiler 100k/33k, 10k, Klemmdioden), kein Pull */
    GPIOB->MODER &= ~(3u << (6 * 2));
    GPIOB->PUPDR &= ~(3u << (6 * 2));

    /* PB8 (BOOT0, extern 10k nach GND) als Eingang statt analog (DS12589, Fussnote 7) */
    GPIOB->MODER &= ~(3u << (8 * 2));

    /* PA0..PA7, PB0 sowie PA9/PA10 bleiben im Reset-Zustand "analog" */
}

/* USB-C-"Dead-Battery"-Pull-down (5,1 kOhm) an PB4 (UCPD1_CC2) und PB6 (UCPD1_CC1)
 * abschalten. Er wird ueber PA9/PA10 aktiviert, die hier offen sind; ohne diese
 * Zeile koennen Schalter- und Handbremseneingang dauerhaft "low" lesen
 * (DS12589 Tab. 12 Fussnote 6, RM0440 PWR_CR3.UCPD_DBDIS). */
static void ucpd_deadbattery_off(void)
{
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
    (void)RCC->APB1ENR1;
    PWR->CR3 |= PWR_CR3_UCPD_DBDIS;
}

/* ------------------------------------------------------------------------ */
/* ADC                                                                       */
/* ------------------------------------------------------------------------ */
static void delay_cycles(uint32_t n) { while (n--) __NOP(); }

static void adc_setup(ADC_TypeDef *adc, const uint8_t *ch, uint32_t n)
{
    adc->CR &= ~ADC_CR_DEEPPWD;
    adc->CR |= ADC_CR_ADVREGEN;
    delay_cycles(16 * 30);                       /* > 20 us bei 16 MHz         */

    adc->CR &= ~ADC_CR_ADCALDIF;                 /* Kalibrierung single-ended  */
    adc->CR |= ADC_CR_ADCAL;
    while (adc->CR & ADC_CR_ADCAL) { }
    delay_cycles(64);

    adc->ISR = ADC_ISR_ADRDY;
    adc->CR |= ADC_CR_ADEN;
    while (!(adc->ISR & ADC_ISR_ADRDY)) { }

    /* 47,5 Takte Abtastzeit auf allen Kanaelen */
    adc->SMPR1 = 0x24924924u;
    adc->SMPR2 = 0x24924924u & 0x07FFFFFFu;

    /* Einzelne Sequenz, Software-Start, 12 Bit, rechtsbuendig */
    adc->CFGR = ADC_CFGR_JQDIS | ADC_CFGR_OVRMOD;
    /* 16x Oversampling, 4 Bit schieben -> 12 Bit gemittelt */
    adc->CFGR2 = ADC_CFGR2_ROVSE | (3u << ADC_CFGR2_OVSR_Pos) | (4u << ADC_CFGR2_OVSS_Pos);

    uint32_t sqr1 = (n - 1u) << ADC_SQR1_L_Pos;
    for (uint32_t i = 0; i < n; i++)
        sqr1 |= (uint32_t)ch[i] << (ADC_SQR1_SQ1_Pos + 6u * i);
    adc->SQR1 = sqr1;
}

#define ADC1_N (EPA_SENSE ? 5 : 4)
static const uint8_t ADC1_CH[5] = { 1, 2, 15, 4, 3 };   /* VPA, VPA2, OUT1_FB, OUT2_FB, EPA */
static const uint8_t ADC2_CH[2] = { 3, 4 };          /* VCPA, VCP2                  */

static void adc_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_ADC12EN;
    (void)RCC->AHB2ENR;
    /* ADC-Takt asynchron vom Systemtakt (16 MHz). Der synchrone Modus HCLK/1 verlangt laut
       ST einen Takt mit 50 % Tastgrad und ist deshalb hier nicht gewaehlt. */
    RCC->CCIPR = (RCC->CCIPR & ~RCC_CCIPR_ADC12SEL_Msk) | RCC_CCIPR_ADC12SEL_1;
    ADC12_COMMON->CCR = 0;                           /* CKMODE = 00, Vorteiler 1 */
    adc_setup(ADC1, ADC1_CH, ADC1_N);
    adc_setup(ADC2, ADC2_CH, 2);
}

/* Liest alle 6 Kanaele, liefert Spannungen an den Steckern (V) */
typedef struct {
    float vpa, vpa2, fb1, fb2, vcpa, vcp2, vepa;
} meas_t;

static bool adc_seq(ADC_TypeDef *adc, uint16_t *r, int n)
{
    adc->ISR = ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR;
    adc->CR |= ADC_CR_ADSTART;
    for (int i = 0; i < n; i++) {
        uint32_t t = 0;
        while (!(adc->ISR & ADC_ISR_EOC)) { if (++t > 20000u) return false; }
        r[i] = (uint16_t)adc->DR;
    }
    return true;
}

static bool adc_read(meas_t *m)
{
    uint16_t r1[5] = { 0 }, r2[2];
    if (!adc_seq(ADC1, r1, ADC1_N)) return false; /* je Kanal ca. 60 us */
    if (!adc_seq(ADC2, r2, 2)) return false;
    const float k = VDDA_NOM / 4095.0f * DIV_IN;    /* 15k/20k -> 1,75 */
    m->vpa  = r1[0] * k;
    m->vpa2 = r1[1] * k;
    m->fb1  = r1[2] * k;
    m->fb2  = r1[3] * k;
    m->vcpa = r2[0] * k;
    m->vcp2 = r2[1] * k;
    /* EPA ueber 100k an J1-5 und 100k an +3V3: U_Pin = (U_EPA + VDDA) / 2 */
    m->vepa = EPA_SENSE ? VDDA_NOM * (2.0f * r1[4] / 4095.0f - 1.0f) : 0.0f;
    return true;
}

/* ------------------------------------------------------------------------ */
/* DAC                                                                       */
/* ------------------------------------------------------------------------ */
static void dac_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_DAC1EN;
    (void)RCC->AHB2ENR;
    DAC1->MCR = 0;                                   /* normal, Puffer an, Pin */
    DAC1->DHR12R1 = 0;
    DAC1->DHR12R2 = 0;
    DAC1->CR = DAC_CR_EN1 | DAC_CR_EN2;
    /* Einschaltzeit abwarten (begrenzt; ST-HAL wartet hier nur eine feste Zeit) */
    for (uint32_t t = 0; t < 20000u && (DAC1->SR & (DAC_SR_DAC1RDY | DAC_SR_DAC2RDY)) != (DAC_SR_DAC1RDY | DAC_SR_DAC2RDY); t++) { }
}

/* Spannung am DAC-Pin -> DAC-Code */
static void dac_write(int ch, float v_dac)
{
    float c = v_dac / VDDA_NOM * 4095.0f + 0.5f;
    uint32_t code = c <= 0.0f ? 0u : (c >= 4095.0f ? 4095u : (uint32_t)c);
    if (ch == 0) DAC1->DHR12R1 = code; else DAC1->DHR12R2 = code;
}

/* ------------------------------------------------------------------------ */
/* Watchdog                                                                  */
/* ------------------------------------------------------------------------ */
static void iwdg_init(void)
{
    IWDG->KR = 0xCCCCu;                 /* Start (LSI ~32 kHz)                 */
    IWDG->KR = 0x5555u;
    IWDG->PR = 2u;                      /* /16 -> 2 kHz                        */
    IWDG->RLR = 256u;                   /* 128 ms (lang genug fuer Flash-Loeschen;
                                           das Relais faellt ueber die Ladungs-
                                           pumpe ohnehin nach ~15 ms ab)       */
    while (IWDG->SR) { }
    IWDG->KR = 0xAAAAu;
}
static inline void iwdg_kick(void) { IWDG->KR = 0xAAAAu; }

/* ------------------------------------------------------------------------ */
/* Kalibrierdaten im letzten Flash-Sektor (Page 63, 0x0801F800)              */
/* ------------------------------------------------------------------------ */
#define CAL_ADDR   0x0801F800u
#define CAL_PAGE   63u
#define CAL_MAGIC  0x1D1E0B78u

typedef struct {
    uint32_t magic;
    float lift1;
    float lift2;
    uint32_t check;
} cal_t;

static uint32_t cal_sum(const cal_t *c)
{
    const uint32_t *w = (const uint32_t *)c;
    return (w[0] ^ w[1] ^ w[2]) + 0x5A5A5A5Au;
}

static bool cal_load(float *l1, float *l2)
{
    const cal_t *c = (const cal_t *)CAL_ADDR;
    if (c->magic != CAL_MAGIC || c->check != cal_sum(c)) return false;
    if (!(c->lift1 >= LIFT_MIN && c->lift1 <= LIFT_MAX)) return false;
    if (!(c->lift2 >= LIFT_MIN && c->lift2 <= LIFT_MAX)) return false;
    *l1 = c->lift1;
    *l2 = c->lift2;
    return true;
}

static bool flash_wait(void)
{
    while (FLASH->SR & FLASH_SR_BSY) { }
    bool ok = !(FLASH->SR & (FLASH_SR_PROGERR | FLASH_SR_WRPERR | FLASH_SR_PGAERR |
                             FLASH_SR_SIZERR | FLASH_SR_PGSERR | FLASH_SR_MISERR |
                             FLASH_SR_FASTERR | FLASH_SR_OPERR));
    FLASH->SR = FLASH->SR;              /* Flags loeschen */
    return ok;
}

static bool cal_save(float l1, float l2)
{
    cal_t c = { CAL_MAGIC, l1, l2, 0 };
    c.check = cal_sum(&c);
    const uint32_t *w = (const uint32_t *)&c;
    bool ok;

    iwdg_kick();
    __disable_irq();
    if (FLASH->CR & FLASH_CR_LOCK) {
        FLASH->KEYR = 0x45670123u;
        FLASH->KEYR = 0xCDEF89ABu;
    }
    FLASH->SR = FLASH->SR;
    FLASH->CR = FLASH_CR_PER | (CAL_PAGE << FLASH_CR_PNB_Pos);
    FLASH->CR |= FLASH_CR_STRT;
    ok = flash_wait();
    FLASH->CR = 0;
    iwdg_kick();

    for (int i = 0; ok && i < 4; i += 2) {
        FLASH->CR = FLASH_CR_PG;
        *(volatile uint32_t *)(CAL_ADDR + 4u * i) = w[i];
        __ISB();
        *(volatile uint32_t *)(CAL_ADDR + 4u * (i + 1)) = w[i + 1];
        ok = flash_wait();
        FLASH->CR = 0;
    }
    FLASH->CR = FLASH_CR_LOCK;

    /* Daten-Cache verwerfen, sonst liest die Kontrolle unten u. U. den alten
       Inhalt aus dem Cache statt aus dem Flash (RM0440, FLASH_ACR DCRST/ICRST:
       nur bei abgeschaltetem Cache schreiben). */
    FLASH->ACR &= ~(FLASH_ACR_DCEN | FLASH_ACR_ICEN);
    FLASH->ACR |= FLASH_ACR_DCRST | FLASH_ACR_ICRST;
    FLASH->ACR &= ~(FLASH_ACR_DCRST | FLASH_ACR_ICRST);
    FLASH->ACR |= FLASH_ACR_DCEN | FLASH_ACR_ICEN;
    __DSB(); __ISB();

    __enable_irq();
    iwdg_kick();

    float a, b;
    return ok && cal_load(&a, &b) && a == l1 && b == l2;
}

/* ------------------------------------------------------------------------ */
/* Debug-UART (nur senden, ein Byte pro Schleifendurchlauf)                  */
/* ------------------------------------------------------------------------ */
#if DEBUG_UART
static char tx_buf[160];
static uint32_t tx_len, tx_pos;

static void uart_init(void)
{
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
    (void)RCC->APB1ENR1;
#if BOARD_NUCLEO
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xFu << (2 * 4))) | (7u << (2 * 4));      /* PA2 AF7 */
    GPIOA->MODER = (GPIOA->MODER & ~(3u << (2 * 2))) | (2u << (2 * 2));
#else
    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~(0xFu << (3 * 4))) | (7u << (3 * 4));      /* PB3 AF7 = USART2_TX */
    GPIOB->MODER = (GPIOB->MODER & ~(3u << (3 * 2))) | (2u << (3 * 2));
#endif
    USART2->BRR = 16000000u / 115200u;
    USART2->CR1 = USART_CR1_TE | USART_CR1_UE;
}

static void uart_poll(void)
{
    if (tx_pos < tx_len && (USART2->ISR & USART_ISR_TXE_TXFNF))
        USART2->TDR = (uint8_t)tx_buf[tx_pos++];
}

static void put_str(const char *s) { while (*s && tx_len < sizeof tx_buf - 1) tx_buf[tx_len++] = *s++; }
static void put_int(int32_t v)
{
    char t[12]; int n = 0;
    if (v < 0) { put_str("-"); v = -v; }
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 11);
    while (n && tx_len < sizeof tx_buf - 1) tx_buf[tx_len++] = t[--n];
}
static void put_mv(float v) { put_int((int32_t)(v * 1000.0f + (v >= 0 ? 0.5f : -0.5f))); put_str(","); }
#endif

/* ------------------------------------------------------------------------ */
/* Hauptprogramm                                                             */
/* ------------------------------------------------------------------------ */
int main(void)
{
    gpio_init();                /* PA8 sofort low -> Relais bleibt aus */
    ucpd_deadbattery_off();
    iwdg_init();                /* zuerst: haengende Init-Schleifen fuehren zum Reset */
    SysTick_Config(16000000u / LOOP_HZ);
    adc_init();
    iwdg_kick();
    dac_init();
#if DEBUG_UART
    uart_init();
#endif

    float l1 = 0, l2 = 0;
    bool cal = cal_load(&l1, &l2);
    static logic_t L;
    logic_init(&L, cal, l1, l2, cal_save);

    bool pump_level = false;
    uint32_t dbg_t = 0;
    meas_t m = { 0 };
    lin_t in;
    lout_t out;

    for (;;) {
        while (!g_tick) { }
        g_tick = false;

        in.now = g_ms;
        in.adc_ok = adc_read(&m);
        in.vpa = m.vpa; in.vpa2 = m.vpa2; in.vcpa = m.vcpa; in.vcp2 = m.vcp2;
        in.fb1 = m.fb1; in.fb2 = m.fb2; in.vepa = m.vepa;
        in.sw_raw = !(SW_PORT->IDR & (1u << SW_PIN));
        in.hb_raw = !(GPIOB->IDR & (1u << 6));       /* low = Handbremse angezogen */

        logic_step(&L, &in, &out);

        dac_write(0, out.dac_v[0]);
        dac_write(1, out.dac_v[1]);

        /* Ladungspumpe: nur takten, wenn die Schleife komplett durchlaufen wurde */
        if (out.pump) { pump_level = !pump_level; pin_set(PUMP_PORT, PUMP_PIN, pump_level); }
        else { pump_level = false; pin_set(PUMP_PORT, PUMP_PIN, false); }
        pin_set(LED_PORT, LED_PIN, out.led);

#if DEBUG_UART
        /* CSV: ms,Zustand,Handbremse,Fehler,Rampe%,VPA,VPA2,VCPA,VCP2,OUT1,OUT2,FB1,FB2,Delta,EPA (mV),Lift1,Lift2 (x1e4) */
        if (in.now - dbg_t >= DEBUG_PERIOD_MS && tx_pos >= tx_len) {
            dbg_t = in.now;
            tx_len = tx_pos = 0;
            put_int((int32_t)in.now); put_str(",");
            put_int(L.st); put_str(",");
            put_int(L.hb); put_str(",");
            put_int(L.fault); put_str(",");
            put_int((int32_t)(L.r * 100.0f)); put_str(",");
            put_mv(m.vpa); put_mv(m.vpa2); put_mv(m.vcpa); put_mv(m.vcp2);
            put_mv(out.out_v[0]); put_mv(out.out_v[1]); put_mv(m.fb1); put_mv(m.fb2);
            put_mv(L.delta); put_mv(m.vepa);
            put_int((int32_t)(L.lift[0] * 10000.0f)); put_str(",");
            put_int((int32_t)(L.lift[1] * 10000.0f)); put_str("\r\n");
        }
        uart_poll();
#endif
        iwdg_kick();
    }
}
