# Smartwatch - Schemă Bloc Sistem

## 1. Arhitectură Generală

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                          ATmega2560 (Arduino Mega 2560)                      │
│                              @ 16 MHz, 8KB RAM, 256KB Flash                  │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                      APPLICATION LAYER (main.c)                      │   │
│  │                    - 18 linii, doar apeluri functii                  │   │
│  └───────────────────────────────────┬─────────────────────────────────┘   │
│                                      │                                       │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │              BUSINESS LOGIC LAYER (system_init.c, menu.c)            │   │
│  │  - Inițializare sistem                                               │   │
│  │  - Main loop (50ms cycle)                                            │   │
│  │  - Gestionare meniu (5 ecrane)                                       │   │
│  │  - Logică alarmă, stopwatch, motion detection                        │   │
│  └───────────────────────────────────┬─────────────────────────────────┘   │
│                                      │                                       │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │                    HARDWARE ABSTRACTION LAYER (HAL)                  │   │
│  │                         Drivere hardware (9 fișiere)                  │   │
│  └───────────────────────────────────┬─────────────────────────────────┘   │
│                                      │                                       │
│  ┌──────────────┬──────────────┬────────────┬──────────────┬──────────┐   │
│  │   Timer0     │    TWI       │   Timer1   │    UART0     │  GPIO    │   │
│  │  (8-bit)     │  (I2C HW)    │  (16-bit)  │  (9600bps)   │  Ports   │   │
│  │  1ms tick    │  100kHz      │   PWM      │   Debug      │  I/O     │   │
│  └──────┬───────┴──────┬───────┴─────┬──────┴──────┬───────┴─────┬────┘   │
│         │              │             │             │             │          │
└─────────┼──────────────┼─────────────┼─────────────┼─────────────┼──────────┘
          │              │             │             │             │
          ▼              ▼             ▼             ▼             ▼
```

---

## 2. Comunicații și Protocoale

### **I2C Bus (TWI Hardware @ 100kHz)**
**Pinuri:** SCL=Pin 21 (PD0), SDA=Pin 20 (PD1)

```
ATmega2560 (Master)
    │
    │ I2C (TWI Protocol)
    ├───────────────────────────────────────────────────────────┐
    │                                                             │
    ├──[0x27]─► LCD 16x2 (PCF8574 I2C Backpack)                 │
    │           • Display text (2 linii × 16 caractere)          │
    │           • Comenzi: Clear, Cursor, Print, Backlight       │
    │           • Transmisie: 4-bit mode, EN pulse               │
    │                                                             │
    ├──[0x68]─► DS3231 RTC (Real-Time Clock)                    │
    │           • Citire timp: 7 bytes (sec, min, ora, etc.)     │
    │           • Citire temperatură internă: 2 bytes (16-bit)   │
    │           • Scriere timp: set_time(), adjust_time()        │
    │           • Registre: 0x00-0x06 (time), 0x11-0x12 (temp)   │
    │                                                             │
    ├──[0x76]─► BME280 (Temp/Humidity/Pressure)                 │
    │           • Citire burst: 8 bytes (press + temp + hum)     │
    │           • Calibrare: 26 bytes coeficienți (0x88-0xA1)    │
    │           • Transmisie: request + read + compensare        │
    │           • Output: temperatura×100, umiditate×1024        │
    │                                                             │
    ├──[0x69]─► MPU6050 (Accelerometru/Giroscop)               │
    │           • Adresă modificată: AD0 pin → 3.3V (nu 0x68!)  │
    │           • Citire burst: 14 bytes (accel+temp+gyro)       │
    │           • Config: ±2g range, ±250°/s, 125Hz sample rate │
    │           • Motion detect: threshold=200, exclude Z-axis   │
    │           • Registre: 0x3B-0x48 (date senzori)             │
    │                                                             │
    └──[0x57]─► EEPROM 24C32 (4KB External Memory)             │
                • Stocare persistentă (neimplementat complet)     │
                • Potențial: setări alarmă, calibrări senzori    │
```

### **UART (Serial @ 9600 baud)**
**Pinuri:** TX=Pin 1, RX=Pin 0

```
ATmega2560 ──[UART0]──► USB-to-Serial ──► Computer
              9600 bps
              8N1 (8 data, no parity, 1 stop)

Transmisie:
  • Log-uri inițializare: "[INFO] Initializing..."
  • Debug alarma: "[DEBUG] ALARM TRIGGERED!"
  • Scan I2C: "Device found at 0x27"
  • Unidirecțional (doar TX folosit)
```

### **PWM (Pulse Width Modulation)**
**Pin:** 11 (PB5 = OC1A)

```
Timer1 (16-bit) ──[Fast PWM Mode 14]──► PB5 ──► Buzzer Pasiv
    │
    ├─ ICR1: TOP value (determină frecvența)
    ├─ OCR1A: Compare value (50% duty cycle)
    ├─ Prescaler: 8
    └─ Formula: f_PWM = 16MHz / (8 × ICR1)

Tonuri:
  • 1000 Hz: beep-beep alarma (300ms on/off)
  • 2000 Hz: ton inițial trigger (nefolosit acum)
```

### **GPIO (General Purpose I/O)**
**Protocol:** Digital Input cu Pull-up

```
┌──────────────┬─────────────┬──────────────────────────────────┐
│   Buton      │     Pin     │         Funcție                  │
├──────────────┼─────────────┼──────────────────────────────────┤
│  BUTTON_NEXT │  PD2 (Pin2) │  Navigate next screen            │
│              │             │  Snooze alarm (când sună)        │
├──────────────┼─────────────┼──────────────────────────────────┤
│  BUTTON_PREV │  PD3 (Pin3) │  Navigate previous screen        │
│              │             │  Snooze alarm (când sună)        │
├──────────────┼─────────────┼──────────────────────────────────┤
│  BUTTON_OK   │  PE4 (Pin2) │  Toggle stopwatch (start/stop)   │
│              │             │  Toggle alarm (ON/OFF)           │
│              │             │  Stop alarm (când sună)          │
│              │             │  Long press: Edit alarm time     │
└──────────────┴─────────────┴──────────────────────────────────┘

Implementare:
  • Pull-up intern activat: PORTx |= (1 << PINx)
  • Citire: !(PINx & (1 << PINx))  [0=pressed, 1=released]
  • Debounce: 50ms software (timer_millis())
  • Long press detect: 2000ms hold time
```

---

## 3. Fluxul de Date

### **I2C Read Transaction (exemplu: BME280)**

```
Step 1: WRITE Register Address
┌──────────────────────────────────────────────────────────┐
│ START │ SLA+W (0xEC) │ ACK │ REG (0xF7) │ ACK │ STOP    │
└──────────────────────────────────────────────────────────┘
         └─ 0x76 << 1 | 0x00

Step 2: READ Data Burst
┌──────────────────────────────────────────────────────────────┐
│ START │ SLA+R (0xED) │ ACK │ DATA[0] │ ACK │ ... │ NACK │ STOP │
└──────────────────────────────────────────────────────────────┘
         └─ 0x76 << 1 | 0x01    └─ 8 bytes (press+temp+hum)

Status Codes (TWSR):
  • 0x08: START transmitted
  • 0x18: SLA+W transmitted, ACK received
  • 0x28: DATA transmitted, ACK received
  • 0x40: SLA+R transmitted, ACK received
  • 0x50: DATA received, ACK returned
  • 0x58: DATA received, NACK returned (last byte)

Timing:
  • SCL clock: 100kHz (10μs per bit)
  • Timeout: 100ms per operation
```

### **Timer0 Interrupt (Timebase)**

```
Timer0 (8-bit) Configuration:
  • Mode: CTC (Clear Timer on Compare Match)
  • Prescaler: 64
  • OCR0A: 249
  • Frequency: 16MHz / (64 × 250) = 1000Hz → 1ms tick

ISR(TIMER0_COMPA_vect):
  ├─ Increment millis_counter
  ├─ Button debounce tracking
  └─ Used by: timer_millis(), _delay_ms(), alarm timing
```

### **PWM Generation (Timer1)**

```
Timer1 (16-bit) Configuration:
  • Mode: Fast PWM Mode 14 (ICR1 as TOP)
  • Prescaler: 8
  • ICR1: calculated from frequency
  • OCR1A: ICR1 / 2 (50% duty cycle)

Example for 1000Hz:
  ICR1 = (16MHz / (8 × 1000Hz)) - 1 = 1999
  OCR1A = 1999 / 2 = 999

Waveform:
     ┌──┐  ┌──┐  ┌──┐
  ───┘  └──┘  └──┘  └───
     500μs  500μs
```

---

## 4. Structura Software (Layered Architecture)

```
┌─────────────────────────────────────────────────────────────┐
│  LAYER 1: APPLICATION (main.c - 18 lines)                   │
│  ┌──────────────────────────────────────────────────────┐   │
│  │  int main(void) {                                     │   │
│  │    system_init_peripherals();                         │   │
│  │    system_init_display();                             │   │
│  │    system_init_rtc();                                 │   │
│  │    system_apply_rtc_correction_once();                │   │
│  │    system_scan_and_report_devices();                  │   │
│  │    system_main_loop();  // Never returns              │   │
│  │  }                                                     │   │
│  └──────────────────────────────────────────────────────┘   │
└───────────────────────────┬─────────────────────────────────┘
                            │
┌───────────────────────────▼─────────────────────────────────┐
│  LAYER 2: BUSINESS LOGIC                                     │
│  ┌──────────────────────────────────────────────────────┐   │
│  │  system_init.c - System initialization & main loop   │   │
│  │    • button_update() - 50ms cycle                    │   │
│  │    • menu_next/prev/ok handlers                      │   │
│  │    • menu_update_display() - render current screen   │   │
│  └──────────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────────┐   │
│  │  menu.c - Screen rendering & state management        │   │
│  │    ├─ display_datetime_screen()                      │   │
│  │    ├─ display_stopwatch_screen()                     │   │
│  │    ├─ display_alarm_screen()                         │   │
│  │    ├─ display_environment_screen()                   │   │
│  │    ├─ display_motion_screen()                        │   │
│  │    └─ alarm_check_and_update() [called every cycle]  │   │
│  └──────────────────────────────────────────────────────┘   │
└───────────────────────────┬─────────────────────────────────┘
                            │
┌───────────────────────────▼─────────────────────────────────┐
│  LAYER 3: HARDWARE ABSTRACTION LAYER (HAL)                  │
│  ┌──────────────────────────────────────────────────────┐   │
│  │  Sensor Drivers:                                      │   │
│  │    • ds3231.c    - RTC time/date/temp                │   │
│  │    • bme280.c    - Environment sensor                │   │
│  │    • mpu6050.c   - Motion sensor                     │   │
│  └──────────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────────┐   │
│  │  Output Drivers:                                      │   │
│  │    • lcd_i2c.c   - Display interface                 │   │
│  │    • buzzer.c    - Audio output (PWM)                │   │
│  │    • uart.c      - Debug logging                     │   │
│  └──────────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────────┐   │
│  │  Input Drivers:                                       │   │
│  │    • button.c    - Button debouncing & state         │   │
│  └──────────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────────┐   │
│  │  Low-Level Drivers:                                   │   │
│  │    • i2c.c       - TWI hardware protocol             │   │
│  │    • timer.c     - Millisecond timebase              │   │
│  └──────────────────────────────────────────────────────┘   │
└───────────────────────────┬─────────────────────────────────┘
                            │
┌───────────────────────────▼─────────────────────────────────┐
│  LAYER 4: HARDWARE REGISTERS (avr/io.h)                     │
│    • TWCR, TWDR, TWSR, TWBR  (I2C/TWI)                      │
│    • TCCR0A/B, OCR0A, TCNT0  (Timer0)                       │
│    • TCCR1A/B, ICR1, OCR1A   (Timer1)                       │
│    • UCSR0A/B/C, UDR0, UBRR0 (UART)                         │
│    • DDRx, PORTx, PINx       (GPIO)                         │
└─────────────────────────────────────────────────────────────┘
```

---

## 5. Ecrane (Screen Navigation)

```
         ┌─────────────────┐
         │   SCREEN_DATETIME│ ◄────┐
         │   (ora, dată)    │      │
         └────────┬─────────┘      │
                  │ NEXT            │
         ┌────────▼─────────┐      │
         │ SCREEN_STOPWATCH │      │
         │  (cronometru)    │      │
         └────────┬─────────┘      │
                  │ NEXT            │
         ┌────────▼─────────┐      │
         │  SCREEN_ALARM    │      │ Navigare
         │  (alarmă)        │      │ ciclică
         └────────┬─────────┘      │
                  │ NEXT            │
         ┌────────▼─────────┐      │
         │SCREEN_ENVIRONMENT│      │
         │ (BME280 data)    │      │
         └────────┬─────────┘      │
                  │ NEXT            │
         ┌────────▼─────────┐      │
         │  SCREEN_MOTION   │      │
         │ (MPU6050 data)   │      │
         └────────┬─────────┘      │
                  │ NEXT            │
                  └─────────────────┘
```

---

## 6. State Machines

### **Alarm State Machine**

```
                    ┌───────────┐
                    │   IDLE    │
                    │ enabled=0 │
                    └─────┬─────┘
                          │ SELECT: toggle ON
                    ┌─────▼─────┐
          ┌─────────│  ARMED    │◄─────────────┐
          │         │ enabled=1 │              │
          │         └─────┬─────┘              │
          │               │ time match         │
          │         ┌─────▼─────┐              │
          │         │ TRIGGERED │              │
          │         │ buzzing   │              │
          │         └─────┬─────┘              │
          │               │                    │
          │     ┌─────────┼─────────┐          │
          │     │         │         │          │
          │  SELECT   NEXT/PREV  minute++     │
          │     │         │         │          │
  ┌───────▼─────▼─┐  ┌────▼─────┐  │          │
  │  DISMISSED    │  │ SNOOZED  │  │          │
  │ (this minute) │  │ (5 sec)  │  │          │
  └───────┬───────┘  └────┬─────┘  │          │
          │               │         │          │
          │ minute++   5sec elapsed │          │
          └───────────────┴─────────┴──────────┘

Flags:
  • alarm_enabled: 0/1
  • alarm_triggered: 0/1
  • alarm_snoozed: 0/1
  • alarm_dismissed: 0/1 (prevent re-trigger în același minut)
```

### **Button State (Debouncing)**

```
     ┌─────────┐
     │ RELEASED│
     │  (1)    │
     └────┬────┘
          │ pin=0 detected
     ┌────▼────┐
     │ PRESSED │───────────────┐
     │  (0)    │               │
     └────┬────┘               │
          │                    │
          │ hold > 2000ms      │ release before 2000ms
     ┌────▼────┐          ┌────▼────┐
     │  LONG   │          │  SHORT  │
     │  PRESS  │          │  PRESS  │
     └────┬────┘          └────┬────┘
          │                    │
          └────────┬───────────┘
                   │
              ┌────▼────┐
              │ RELEASED│
              └─────────┘

Debounce: 50ms digital filter
```

---

## 7. Memory Map

```
┌────────────────────────────────────────────────────────┐
│  Flash (Program Memory): 256KB                         │
│  ┌──────────────────────────────────────────────────┐  │
│  │  Firmware: 11,016 bytes (4.3%)                   │  │
│  │    ├─ Drivers: ~6KB                              │  │
│  │    ├─ Business logic: ~3KB                       │  │
│  │    ├─ String literals (UART logs): ~2KB         │  │
│  │    └─ Framework (Arduino core): minimal          │  │
│  └──────────────────────────────────────────────────┘  │
└────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────┐
│  SRAM (Data Memory): 8KB                               │
│  ┌──────────────────────────────────────────────────┐  │
│  │  Used: 1,105 bytes (13.5%)                       │  │
│  │    ├─ Stack: ~300 bytes                          │  │
│  │    ├─ Static variables: ~400 bytes               │  │
│  │    │    • alarm state (8 bytes)                  │  │
│  │    │    • stopwatch state (6 bytes)              │  │
│  │    │    • button state (12 bytes)                │  │
│  │    │    • screen buffers (64 bytes)              │  │
│  │    └─ Heap: ~400 bytes (sensor data buffers)    │  │
│  └──────────────────────────────────────────────────┘  │
└────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────┐
│  EEPROM (Non-volatile): 4KB                            │
│  └─ Unused (available for persistent settings)        │
└────────────────────────────────────────────────────────┘
```

---

## 8. Timing Diagram (Main Loop)

```
Time (ms):  0    50   100  150  200  250  300  350  400
            │    │    │    │    │    │    │    │    │
Main Loop:  ├────┼────┼────┼────┼────┼────┼────┼────┤
            │    │    │    │    │    │    │    │    │
button_     ▓▓   ▓▓   ▓▓   ▓▓   ▓▓   ▓▓   ▓▓   ▓▓   ▓▓
update()    │    │    │    │    │    │    │    │    │
            │    │    │    │    │    │    │    │    │
menu_       ▓▓▓▓ ▓▓▓▓ ▓▓▓▓ ▓▓▓▓ ▓▓▓▓ ▓▓▓▓ ▓▓▓▓ ▓▓▓▓ ▓▓▓▓
update_     │    │    │    │    │    │    │    │    │
display()   │    │    │    │    │    │    │    │    │
            │    │    │    │    │    │    │    │    │
I2C reads:  ────>────────>────────>────────────>─────
            DS    BME   MPU    DS    BME   MPU   DS
            │    │    │    │    │    │    │    │    │
Alarm       ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░
check       (runs every cycle, checks time match)
            │    │    │    │    │    │    │    │    │
Buzzer      ══════╤══════╤══════╤══════╤══════╤══════
beep-beep   (if alarm triggered: 300ms ON, 300ms OFF)
            │    │    │    │    │    │    │    │    │
Delay       ─────┴────┴────┴────┴────┴────┴────┴────┴─
_delay_ms   50ms  50ms 50ms 50ms 50ms 50ms 50ms 50ms
            (ensures consistent 50ms loop period)

Legend:
  ▓ = Function execution
  ░ = Background check
  ═ = PWM output
  ─ = Idle/delay
  > = I2C transaction
```

---

## 9. Power Consumption (estimate)

```
Component         Current      Note
────────────────────────────────────────────────────
ATmega2560        15-20 mA     Active @ 16MHz
LCD Backlight     20-30 mA     Constant (I2C backpack)
DS3231            < 1 mA       Ultra-low power
BME280            < 1 mA       Sleep mode between reads
MPU6050           3-5 mA       Normal mode
Buzzer (active)   20-30 mA     Only when alarming
Pull-up resistors < 1 mA       3 buttons

Total (idle):     ~40 mA       @ 5V = 200mW
Total (alarm):    ~70 mA       @ 5V = 350mW
────────────────────────────────────────────────────
Battery estimate: 2000mAh → ~50 hours continuous
```

---

## 10. Configurare Compilare

```
Framework:     Arduino (AVR)
Platform:      Atmel AVR 5.1.0
Toolchain:     avr-gcc 7.3.0
Programmer:    wiring (115200 baud)
Upload port:   COM5

Flags:
  -mmcu=atmega2560
  -DF_CPU=16000000UL
  -Os (optimize for size)
  -fno-exceptions
  -fno-threadsafe-statics

Build output:
  Flash: 10,892-11,016 bytes (4.3%)
  RAM:   986-1,105 bytes (12-13.5%)
```

---

## Concluzie

Sistem **bare-metal** cu arhitectură **layered**, folosind:
- ✅ **I2C hardware** pentru 5 dispozitive
- ✅ **PWM hardware** pentru buzzer
- ✅ **Timer interrupt** pentru timebase
- ✅ **UART** pentru debug
- ✅ **GPIO** pentru butoane
- ✅ **Zero Arduino libraries** (doar framework base)
- ✅ **Acces direct la registre** via avr/io.h
