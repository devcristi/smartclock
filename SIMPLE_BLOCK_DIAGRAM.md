# Smartwatch - Schemă Bloc Simplificată (pentru PPT)

## System Block Diagram - Flux de Date

```
                    ┌─────────────────────────────────────┐
                    │      ATmega2560 Microcontroller     │
                    │         @ 16MHz, 8KB RAM            │
                    └──────────────┬──────────────────────┘
                                   │
        ┌──────────────────────────┼──────────────────────────┐
        │                          │                          │
        │                          │                          │
    ┌───▼───┐                  ┌───▼───┐                 ┌───▼───┐
    │INPUTS │                  │  I2C  │                 │OUTPUTS│
    │       │                  │  BUS  │                 │       │
    └───┬───┘                  │100kHz │                 └───┬───┘
        │                      └───┬───┘                     │
        │                          │                         │
┌───────┴────────┐        ┌────────┴────────┐         ┌─────┴──────┐
│                │        │                 │         │            │
│  3 × BUTOANE   │        │  5 × I2C DEVICES│         │ LCD 16x2   │
│  (GPIO)        │        │                 │         │ (I2C 0x27) │
│                │        │ [0x68] DS3231   │         │            │
│ • NEXT (PD2)   │        │   RTC           │         │ Display:   │
│ • PREV (PD3)   │        │   ↓ time/date   │         │ • Time     │
│ • SELECT(PE4)  │        │                 │         │ • Alarms   │
│                │        │ [0x76] BME280   │         │ • Sensors  │
│ Actions:       │        │   Env. Sensor   │         │ • Motion   │
│ • Navigate     │        │   ↓ temp/hum    │         │            │
│ • Edit alarm   │        │                 │         └─────┬──────┘
│ • Start/Stop   │        │ [0x69] MPU6050  │               │
│                │        │   Motion        │               │
└────────────────┘        │   ↓ accel/gyro  │         ┌─────▼──────┐
                          │                 │         │            │
                          │ [0x57] EEPROM   │         │  BUZZER    │
                          │   Storage       │         │  (PWM Pin11)│
                          │   (unused)      │         │            │
                          │                 │         │ • 1kHz tone│
                          └─────────────────┘         │ • Alarm    │
                                                      │ • Beep-beep│
                                                      │            │
                                                      └────────────┘
```

---

## Fluxuri de Date Principale

### 1️⃣ **DateTime Screen (Ecran Principal)**
```
DS3231 (RTC)  ──[I2C Read]──►  ATmega2560  ──[I2C Write]──►  LCD Display
   0x68                             │                           0x27
   │                                │
   └─ Transmite:                    └─ Procesează:              └─ Afișează:
      • Seconds (0x00)                 • Formatare HH:MM:SS       "12:45:30"
      • Minutes (0x01)                 • Formatare DD/MM/YY       "08/11/25"
      • Hours   (0x02)
      • Date    (0x04-0x06)
```

### 2️⃣ **Environment Screen (Senzori Mediu)**
```
BME280        ──[I2C Burst Read]──►  ATmega2560  ──[I2C Write]──►  LCD Display
  0x76              8 bytes              │                           0x27
  │                                      │
  └─ Transmite:                          └─ Procesează:              └─ Afișează:
     • Press (0xF7-0xF9)                   • Compensare calibrare     "T:22.5C H:45%"
     • Temp  (0xFA-0xFC)                   • Conversie unități        "P:1013hPa"
     • Hum   (0xFD-0xFE)                   • Împărțire la 100
```

### 3️⃣ **Motion Screen (Detectare Mișcare)**
```
MPU6050       ──[I2C Burst Read]──►  ATmega2560  ──[I2C Write]──►  LCD Display
  0x69             14 bytes              │                           0x27
  │                                      │
  └─ Transmite:                          └─ Procesează:              └─ Afișează:
     • Accel X/Y/Z (0x3B-0x40)            • Comparare cu prev        "MOTION!"
     • Temp        (0x41-0x42)            • Threshold = 200          "X:0.5 Y:-0.2"
     • Gyro  X/Y/Z (0x43-0x48)            • Exclude Z-axis           "T:25C"
```

### 4️⃣ **Alarm System (Alarmă)**
```
┌──────────────┐     ┌──────────────┐     ┌──────────────┐
│   DS3231     │────►│  ATmega2560  │────►│    BUZZER    │
│   (0x68)     │ I2C │              │ PWM │   (Pin 11)   │
└──────────────┘     └───────┬──────┘     └──────────────┘
       │                     │                     │
       │                     │                     │
   Read time            Compare with          Generate
   every 50ms           alarm_hour/min        1kHz tone
       │                     │                     │
       └─► 12:45:00          │                     │
                             │                     │
                        Match? ──────────► ON (300ms)
                             │             OFF (300ms)
                             │             Repeat...
                        NEXT/PREV ───────► SNOOZE (5s)
                        SELECT ──────────► STOP
```

### 5️⃣ **Button Input (Intrări)**
```
BUTTON_NEXT (PD2) ──┐
                    │
BUTTON_PREV (PD3) ──┼──► ATmega2560 ──► menu_next()      ──► Schimbă ecranul
                    │       GPIO           menu_prev()         0→1→2→3→4→0
BUTTON_OK   (PE4) ──┘                      menu_handle_ok()    Toggle/Start/Stop
                                                                
Hardware:                Software:           Result:
• Pull-up active         • Debounce 50ms     • Navigate screens
• Read: ~(PINx)          • Long press 2s     • Edit settings
• 0 = pressed            • State machine     • Control functions
```

---

## Protocoale de Comunicație

### **I2C (TWI Hardware)**
```
Configurare:
  • Viteză: 100 kHz (SCL frequency)
  • Pinuri: SCL=Pin21, SDA=Pin20
  • Mode: Master (ATmega2560 controlează)

Transaction Example (citire DS3231):
  ┌──────────────────────────────────────────┐
  │ 1. START                                 │
  │ 2. SLA+W (0xD0 = 0x68<<1|0)             │
  │ 3. REG_ADDR (0x00 = seconds register)   │
  │ 4. REPEATED START                        │
  │ 5. SLA+R (0xD1 = 0x68<<1|1)             │
  │ 6. READ 7 bytes (sec,min,hour,day...)   │
  │ 7. STOP                                  │
  └──────────────────────────────────────────┘
  Duration: ~1ms per transaction
```

### **PWM (Timer1)**
```
Configurare:
  • Timer: 16-bit Timer1
  • Pin: OC1A (PB5 = Pin 11)
  • Mode: Fast PWM Mode 14
  • Prescaler: 8

Generare ton 1000Hz:
  ICR1 = (16MHz / (8 × 1000Hz)) - 1 = 1999
  OCR1A = ICR1 / 2 = 999  (50% duty cycle)
  
  Waveform:  ┌──┐  ┌──┐  ┌──┐
          ───┘  └──┘  └──┘  └───
             500μs  500μs
```

### **GPIO (Digital Input)**
```
Configurare:
  • DDRx = 0 (input mode)
  • PORTx = 1 (enable pull-up)
  • Read: value = !(PINx & (1<<bit))

Debounce Algorithm:
  if (button_pressed && time_elapsed > 50ms) {
      confirm_press = true;
  }
```

---

## Arhitectură Software (3 Layere)

```
┌────────────────────────────────────────────┐
│  APPLICATION LAYER                         │
│  main.c: 18 linii                          │
│  • Init + Main Loop                        │
└──────────────────┬─────────────────────────┘
                   │
┌──────────────────▼─────────────────────────┐
│  BUSINESS LOGIC LAYER                      │
│  • menu.c: 5 ecrane, navigare              │
│  • system_init.c: button handling          │
│  • Logică alarmă, stopwatch, motion detect │
└──────────────────┬─────────────────────────┘
                   │
┌──────────────────▼─────────────────────────┐
│  HARDWARE ABSTRACTION LAYER (HAL)          │
│  9 drivere:                                │
│  • i2c.c, timer.c, uart.c, button.c       │
│  • lcd_i2c.c, buzzer.c                     │
│  • ds3231.c, bme280.c, mpu6050.c           │
└────────────────────────────────────────────┘
```

---

## Timing (Main Loop @ 50ms)

```
Time:    0ms   50ms  100ms  150ms  200ms  250ms
         │     │     │      │      │      │
Loop:    ├─────┼─────┼──────┼──────┼──────┤
         │     │     │      │      │      │
Actions: │     │     │      │      │      │
         │     │     │      │      │      │
Button   ▓▓    ▓▓    ▓▓     ▓▓     ▓▓     ▓▓  ← Check & debounce
Update                                         
         │     │     │      │      │      │
Display  ▓▓▓▓▓ ▓▓▓▓▓ ▓▓▓▓▓  ▓▓▓▓▓  ▓▓▓▓▓  ▓▓▓▓▓ ← Render current screen
Update                                         
         │     │     │      │      │      │
I2C      ─────>─────>──────>──────>──────>  ← Read sensors (2-5ms each)
Reads    DS    BME   MPU    DS     BME

Legend:
  ▓ = Active processing
  ─ = Idle/waiting
  > = I2C transaction
```

---

## Caracteristici Sistem

| **Categorie**        | **Detalii**                                |
|----------------------|---------------------------------------------|
| **Microcontroller**  | ATmega2560 @ 16MHz                         |
| **Memorie**          | Flash: 11KB (4.3%), RAM: 1.1KB (13.5%)     |
| **Comunicație**      | I2C @ 100kHz, UART @ 9600bps               |
| **Senzori**          | RTC, Temp/Hum/Press, Accel/Gyro           |
| **Display**          | LCD 16×2 (I2C backpack)                    |
| **Audio**            | Buzzer PWM @ 1kHz                          |
| **Control**          | 3 butoane (NEXT/PREV/SELECT)              |
| **Power**            | ~40mA idle, ~70mA cu alarmă               |
| **Update Rate**      | 50ms main loop (20Hz refresh)             |
| **Protocoale**       | I2C Master, PWM output, GPIO input         |

---

## Concluzie Flux de Date

**Sistem embedded bare-metal** cu:
- ✅ **5 ecrane** interactive (DateTime, Stopwatch, Alarm, Environment, Motion)
- ✅ **5 device-uri I2C** pe același bus (0x27, 0x68, 0x76, 0x69, 0x57)
- ✅ **3 protocoale**: I2C (senzori), PWM (buzzer), GPIO (butoane)
- ✅ **50ms refresh rate** pentru responsivitate
- ✅ **Arhitectură layered** (Application → Logic → HAL → Hardware)
