/*
 * Idle-up-Modul GRJ78 – Firmware-Konfiguration
 * Alle Spannungen in Volt am Pedal- bzw. ECU-Stecker (vor den Teilern).
 */
#ifndef CONFIG_H
#define CONFIG_H

#define FW_VERSION          "1.3.0"

/* --- Hardware: Platine Rev. E (Teiler 15k/20k, Verstaerkung 1 + 10k/15k, EPA-Messung an PA2,
       Debug-TX an PB3, S1 mit Pull-up nach +12 V und Teiler 100k/39k) --- */
#ifndef BOARD_NUCLEO
#define BOARD_NUCLEO        0           /* 1 = Labortest auf NUCLEO-G431KB: Debug-TX auf PA2 (VCP),
                                           keine EPA-Messung, kein Ruecklesen (PA3 = VCP-RX),
                                           PB4 mit internem Pull-up                    */
#endif
#define VDDA_NOM            3.300f      /* ADC/DAC-Referenz                      */
#define DIV_IN              1.750f      /* Teiler 15k/20k an allen ADC-Eingaengen:
                                           Messbereich 0..5,77 V (Rev. D: 10k/20k
                                           saettigte bei 4,95 V, VCPA = 5 V lag
                                           schon darueber)                        */
#define OUT_GAIN            1.6667f     /* Ausgangsverstaerker 1 + 10k/15k        */
#define DAC_VMIN            0.20f       /* DAC mit Puffer: 0,2 V .. VREF+ - 0,2 V */
#define DAC_VMAX            (VDDA_NOM - 0.20f) /* (Datenblatt DS12589, DAC-Tabelle) */

/* --- Verhalten --- */
#define LOOP_HZ             1000        /* Hauptschleife                          */
#define RAMP_MS             1000        /* Rampe Ein/Aus                          */
#define RELAY_SETTLE_MS     20          /* Wartezeit nach Relais an/aus           */
#define REQUIRE_SWITCH_CYCLE 1          /* 1 = nach Zuendung ist Idle-up aus, bis
                                           S1 einmal aus und wieder an war        */
#define REQUIRE_HANDBRAKE   1           /* 1 = nur mit angezogener Handbremse (PB6 low).
                                           Zusaetzlich sperrt Q2 das Relais in Hardware. */
#define HB_DEBOUNCE_MS      100         /* Handbremse muss so lange stabil anliegen   */
#define DEFAULT_LIFT        0.030f      /* Anhebung ohne Kalibrierung, Anteil von
                                           VCPA (0,03 x 5 V = 0,15 V)             */
#define LIFT_MIN            0.010f      /* gueltiger Bereich fuer Kalibrierung    */
#define LIFT_MAX            0.100f      /* max. 0,5 V ueber Leerlauf (vorher 30 % =
                                           1,5 V, etwa 40 % Pedalweg)             */

/* --- Kalibriermodus: S1 so oft umschalten innerhalb der ersten Sekunden --- */
#define CAL_WINDOW_MS       5000
#define CAL_EDGES           10          /* 5x ein + 5x aus                        */

/* --- Plausibilitaet ---
 * Quelle: Toyota-Reparaturhandbuch FJ Cruiser 2007, 1GR-FE (gleicher Motor, nicht
 * GRJ78): VPA losgelassen 0,5-1,1 V, Vollgas 2,6-4,5 V; VPA2 1,2-2,0 V / 3,4-5,0 V;
 * P2121: |VPA2-VPA| < 0,4 V oder > 1,2 V fuer 0,5 s. Am GRJ78 nachmessen.        */
#define VREF_MIN            4.50f       /* VCPA / VCP2                            */
#define VREF_MAX            5.50f
#define VPA_MIN             0.40f       /* ECU: P2122 bei <= 0,4 V                 */
#define VPA_MAX             4.80f       /* ECU: P2123 bei >= 4,8 V                 */
#define VPA2_MIN            1.15f       /* ECU: P2127 bei <= 1,2 V (losgelassen)   */
#define VPA2_MAX            5.15f
#define IDLE_VPA_MIN        0.45f       /* gelernter Leerlauf muss hier liegen,    */
#define IDLE_VPA_MAX        1.20f       /* sonst kein Einschalten (Pedal beim     */
#define IDLE_VPA2_MIN       1.15f       /* Start getreten, falsche Messung)       */
#define IDLE_VPA2_MAX       2.10f
#define CORR_TOL            0.40f       /* |(VPA2-VPA) - Delta_gelernt|           */
#define CORR_CHECK_BELOW    4.50f       /* nur pruefen, solange VPA2 darunter     */
#define OUTCORR_MIN         0.45f       /* Ausgang an das ECU: VPA2-VPA muss im   */
#define OUTCORR_MAX         1.15f       /* ECU-Fenster 0,4..1,2 V bleiben (P2121)  */
#define FB_TOL              0.15f       /* Ruecklesen Ausgang vs. Sollwert        */
#define FB_FAST_TOL         0.50f       /* grobe Abweichung: schnelle Abschaltung  */
#define FB_FAST_MS          10
#define FB_CHECK            (!BOARD_NUCLEO)
/* --- Massebezug: EPA (Sensormasse des Steuergeraets) an J1-5, 100k/100k gegen +3V3 an PA2 --- */
#define EPA_SENSE           (!BOARD_NUCLEO)
#define EPA_MAX             0.30f       /* |EPA - Modulmasse| darueber: Messung ungueltig
                                           (Leitung offen = +3,3 V), dann ohne Ausgleich */
#define FAULT_DEBOUNCE_MS   50          /* Fehler muss so lange anstehen          */
#define STARTUP_MS          200         /* Einschwingzeit nach Reset              */

/* --- Debug-Ausgabe auf PA2 (USART2 TX, 115200 Bd) --- */
#define DEBUG_UART          1
#define DEBUG_PERIOD_MS     100

#endif
