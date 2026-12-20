/*
 * Idle-up-Modul GRJ78 – Firmware-Konfiguration
 * Alle Spannungen in Volt am Pedal- bzw. ECU-Stecker (vor den Teilern).
 */
#ifndef CONFIG_H
#define CONFIG_H

#define FW_VERSION          "1.1.0"

/* --- Hardware (Schaltplan Rev. A / Platine Rev. B) --- */
#define VDDA_NOM            3.300f      /* ADC/DAC-Referenz                      */
#define DIV_IN              1.500f      /* Teiler 10k/20k an allen ADC-Eingaengen */
#define OUT_GAIN            1.5556f     /* Ausgangsverstaerker 1 + 10k/18k        */

/* --- Verhalten --- */
#define LOOP_HZ             1000        /* Hauptschleife                          */
#define RAMP_MS             1000        /* Rampe Ein/Aus                          */
#define RELAY_SETTLE_MS     20          /* Wartezeit nach Relais an/aus           */
#define REQUIRE_SWITCH_CYCLE 1          /* 1 = nach Zuendung ist Idle-up aus, bis
                                           S1 einmal aus und wieder an war        */
#define REQUIRE_HANDBRAKE   1           /* 1 = nur mit angezogener Handbremse (PB6 low).
                                           Zusaetzlich sperrt Q2 das Relais in Hardware. */
#define HB_DEBOUNCE_MS      100         /* Handbremse muss so lange stabil anliegen   */
#define DEFAULT_LIFT        0.060f      /* Anhebung ohne Kalibrierung, Anteil von
                                           VCPA (0,06 x 5 V = 0,30 V)             */
#define LIFT_MIN            0.010f      /* gueltiger Bereich fuer Kalibrierung    */
#define LIFT_MAX            0.300f

/* --- Kalibriermodus: S1 so oft umschalten innerhalb der ersten Sekunden --- */
#define CAL_WINDOW_MS       5000
#define CAL_EDGES           10          /* 5x ein + 5x aus                        */

/* --- Plausibilitaet (Beispielwerte, am Fahrzeug anpassen) --- */
#define VREF_MIN            4.50f       /* VCPA / VCP2                            */
#define VREF_MAX            5.50f
#define VPA_MIN             0.25f
#define VPA_MAX             4.95f
#define VPA2_MIN            0.90f
#define VPA2_MAX            5.15f
#define CORR_TOL            0.40f       /* |(VPA2-VPA) - Delta_gelernt|           */
#define CORR_CHECK_BELOW    4.50f       /* nur pruefen, solange VPA2 darunter     */
#define FB_TOL              0.15f       /* Ruecklesen Ausgang vs. Sollwert        */
#define FB_CHECK            1           /* 0 nur fuer Labortest auf dem Nucleo (PA3 = VCP-RX) */
#define FAULT_DEBOUNCE_MS   50          /* Fehler muss so lange anstehen          */
#define STARTUP_MS          200         /* Einschwingzeit nach Reset              */

/* --- Debug-Ausgabe auf PA2 (USART2 TX, 115200 Bd) --- */
#define DEBUG_UART          1
#define DEBUG_PERIOD_MS     100

#endif
