# Troubleshooting Guide - PID Six-Step BLDC Control

## Problem: angle_mechanic = 0 (Tidak Berubah)

### Gejala:
- `angle_mechanic` selalu 0
- `angle_def` selalu 0  
- `debug_angle_raw` selalu 0
- Motor tidak merespon atau PWM tidak berubah sesuai angle

### Penyebab dan Solusi:

#### 1. **Encoder AS5600 Tidak Terhubung**
**Cek:**
- Koneksi I2C (SDA, SCL) ke AS5600
- Power supply AS5600 (3.3V atau 5V)
- Pull-up resistor pada SDA dan SCL (biasanya 4.7kΩ)

**Test:**
```c
// Di main(), sebelum while(1), tambahkan:
uint16_t test_angle;
HAL_StatusTypeDef status = AS5600_Test(&hi2c1, &test_angle);
if (status == HAL_OK) {
    // Encoder OK
} else {
    // Encoder ERROR - cek koneksi
}
```

#### 2. **I2C DMA Callback Tidak Berjalan**
**Cek variabel di Live Expressions:**
- `debug_i2c_count` - harus bertambah terus
- Jika `debug_i2c_count` = 0, callback tidak pernah dipanggil

**Solusi:**
- Pastikan DMA interrupt enabled di CubeMX
- Cek priority interrupt DMA
- Restart I2C reading di TIM7 (sudah ditambahkan di kode)

#### 3. **I2C Address Salah**
**Cek di AS5600.h:**
```c
#define AS5600_I2C_ADDR 0x36  // Atau 0x6C (shifted)
```

**Test berbagai address:**
```c
// Coba address 0x36, 0x6C, 0x72
for (uint8_t addr = 0x30; addr < 0x80; addr += 2) {
    if (HAL_I2C_IsDeviceReady(&hi2c2, addr, 10, 100) == HAL_OK) {
        // Device found at this address
    }
}
```

#### 4. **Magnet Tidak Terpasang atau Terlalu Jauh**
**Cek:**
- Magnet harus diametral (N-S berseberangan)
- Jarak magnet ke sensor < 3mm
- Magnet tidak terlalu kuat (saturasi sensor)

**Test:**
- Putar magnet manual, cek apakah `angle_def` berubah

---

## Problem: PWM Values Overflow (65280, 65287, dll)

### Gejala:
- `SixStep1.PWM_A/B/C` > 4095
- Nilai aneh seperti 65280, 65287
- Motor tidak berputar atau berputar tidak normal

### Penyebab:
**Unsigned integer underflow** saat menghitung `pwm_low`:
```c
// Bug: jika pwm_amplitude > pwm_center
uint16_t pwm_low = pwm_center - pwm_amplitude;  // Underflow!
```

### Solusi:
✅ **Sudah diperbaiki** di `SixStep.c` line 123-132:
```c
int32_t pwm_high_temp = (int32_t)sixstep->pwm_center + (int32_t)sixstep->pwm_amplitude;
int32_t pwm_low_temp = (int32_t)sixstep->pwm_center - (int32_t)sixstep->pwm_amplitude;

// Clamp to valid range
if (pwm_high_temp > (int32_t)sixstep->pwm_max) pwm_high_temp = (int32_t)sixstep->pwm_max;
if (pwm_low_temp < 0) pwm_low_temp = 0;

uint16_t pwm_high = (uint16_t)pwm_high_temp;
uint16_t pwm_low = (uint16_t)pwm_low_temp;
```

**Rebuild project** setelah perubahan ini!

---

## Problem: pid_output = 0 (Tidak Berubah)

### Gejala:
- `pid_output` selalu 0
- Motor tidak merespon PID control
- `enable_pid_control` = 1 tapi tidak ada efek

### Penyebab:
1. **angle_mechanic = 0** (lihat troubleshooting di atas)
2. **target_angle = angle_mechanic** (error = 0)
3. **PID gains terlalu kecil**

### Solusi:

#### 1. Pastikan Encoder Bekerja
```c
// Cek di Live Expressions:
angle_mechanic  // Harus berubah saat motor diputar manual
target_angle    // Harus berbeda dari angle_mechanic
```

#### 2. Set Target Angle yang Berbeda
```c
// Di main.c, line ~339:
target_angle = 90.0f;  // Pastikan berbeda dari posisi awal
```

#### 3. Tingkatkan PID Gains
```c
// Di main.c, line ~290:
PID_Init(&PositionPID, 0.05, 0.01, 0.01, 1.0, -1.0);
//                     ^^^^  ^^^^  ^^^^  <- Tingkatkan ini
```

#### 4. Enable PID Control
```c
// Di main.c, line ~342:
enable_pid_control = 1;  // Pastikan = 1 untuk PID mode
```

---

## Problem: Motor Tidak Berputar

### Gejala:
- PWM values berubah tapi motor tidak berputar
- Motor hanya bergetar/vibrate
- Motor lock di satu posisi

### Troubleshooting Steps:

#### 1. **Cek Mode Control**
```c
// Live Expressions:
enable_pid_control  // 0 = open loop, 1 = PID
```

**Test Open Loop:**
```c
enable_pid_control = 0;
// Di main.c line ~1404, set:
float open_loop_duty = 0.5f;  // 50% duty cycle
```

#### 2. **Cek PWM Output**
```c
// Live Expressions:
SixStep1.PWM_A  // Harus antara 0-4095
SixStep1.PWM_B  // Harus antara 0-4095
SixStep1.PWM_C  // Harus antara 0-4095
```

**Expected values untuk duty 0.3:**
- PWM_HIGH ≈ 2047 + (2047 * 0.3) ≈ 2661
- PWM_LOW ≈ 2047 - (2047 * 0.3) ≈ 1433
- PWM_OFF = 2047

#### 3. **Cek Sector Transition**
```c
// Putar motor manual, cek:
SixStep1.current_sector  // Harus berubah 1→2→3→4→5→6→1
SixStep1.electrical_angle  // Harus berubah 0→360
```

#### 4. **Cek Pole Pairs**
```c
// Di main.c line ~295:
SixStep_Init(&SixStep1, 7, 4095);  // Pole pairs = 7
//                      ^
// Coba nilai lain: 4, 5, 6, 7, 8
```

**Cara menentukan pole pairs:**
- Putar motor 1 putaran penuh (360° mekanik)
- Hitung berapa kali `SixStep1.current_sector` berulang
- Jumlah pengulangan = pole pairs

#### 5. **Cek Phase Wiring**
**Test sequence:**
```c
// Disable six-step, test manual:
TIM1->CCR1 = 3000;  // Phase A HIGH
TIM1->CCR2 = 1000;  // Phase B LOW
TIM1->CCR3 = 2047;  // Phase C OFF
HAL_Delay(1000);

TIM1->CCR1 = 3000;  // Phase A HIGH
TIM1->CCR2 = 2047;  // Phase B OFF
TIM1->CCR3 = 1000;  // Phase C LOW
HAL_Delay(1000);
// Motor harus bergerak step-by-step
```

---

## Problem: Motor Oscillate/Vibrate

### Gejala:
- Motor bergetar di sekitar target angle
- Tidak stabil
- Noise tinggi

### Solusi:

#### 1. **Tuning PID - Kurangi Gains**
```c
// Start dengan gains sangat kecil:
PID_Init(&PositionPID, 0.005, 0.0, 0.0, 1.0, -1.0);
// Hanya Kp, Ki=0, Kd=0

// Tingkatkan Kp perlahan sampai motor merespon
// Jika oscillate, kurangi Kp
```

#### 2. **Tambahkan Derivative**
```c
PID_Init(&PositionPID, 0.01, 0.001, 0.01, 1.0, -1.0);
//                                    ^^^^
// Kd membantu damping oscillation
```

#### 3. **Kurangi Duty Cycle Limit**
```c
PID_Init(&PositionPID, 0.01, 0.001, 0.005, 0.5, -0.5);
//                                           ^^^  ^^^^
// Limit duty cycle ke ±50%
```

#### 4. **Tambahkan Deadband**
```c
// Di TIM6 callback, sebelum PID_Calculation:
float error = target_angle - angle_mechanic;
if (fabs(error) < 2.0f) {  // Deadband ±2 derajat
    pid_output = 0.0f;
} else {
    pid_output = PID_Calculation(&PositionPID, target_angle, angle_mechanic, dt);
}
```

---

## Problem: Motor Berputar Arah Salah

### Solusi:

#### 1. **Tukar Phase Wiring**
Tukar 2 dari 3 wire motor (misalnya A dan B)

#### 2. **Atau Gunakan Direction Control**
```c
SixStep_SetDirection(&SixStep1, -1);  // Reverse
```

---

## Checklist Debug

### ✅ Sebelum Testing:
- [ ] Encoder AS5600 terhubung dengan benar
- [ ] Magnet terpasang pada shaft motor
- [ ] Jarak magnet ke sensor < 3mm
- [ ] Power supply stabil
- [ ] Motor driver enabled
- [ ] Code sudah di-rebuild setelah perubahan

### ✅ Live Expressions Variables:
```c
// Tambahkan ke Live Expressions:
debug_tim6_count      // Harus bertambah cepat (10kHz)
debug_i2c_count       // Harus bertambah (rate I2C)
angle_def             // Raw angle dari encoder
angle_mechanic        // 0-360 degrees
target_angle          // Target position
pid_output            // PID output
enable_pid_control    // 0 atau 1
SixStep1.current_sector       // 1-6
SixStep1.electrical_angle     // 0-360
SixStep1.PWM_A/B/C           // 0-4095
```

### ✅ Test Sequence:

#### Test 1: Encoder
```c
enable_pid_control = 0;
// Putar motor manual
// Cek angle_mechanic berubah 0→360
```

#### Test 2: Open Loop
```c
enable_pid_control = 0;
open_loop_duty = 0.3f;
// Motor harus berputar dengan kecepatan konstan
```

#### Test 3: PID Control
```c
enable_pid_control = 1;
target_angle = 90.0f;
// Motor harus bergerak ke 90° dan hold
```

#### Test 4: Step Response
```c
// Toggle target angle setiap 5 detik
target_angle = 0.0f;   // Wait 5s
target_angle = 180.0f; // Wait 5s
target_angle = 0.0f;   // Repeat
```

---

## Common Values Reference

### Normal PWM Values (duty 30%):
```
pwm_center = 2047
pwm_amplitude = 614 (2047 * 0.3)
pwm_high = 2661
pwm_low = 1433
pwm_off = 2047
```

### Normal Angle Values:
```
angle_def: 0-4095 (12-bit raw)
angle_mechanic: 0-360 (degrees)
electrical_angle: 0-360 (degrees)
current_sector: 1-6
```

### Normal PID Values:
```
Kp: 0.005 - 0.05
Ki: 0.0005 - 0.01
Kd: 0.002 - 0.02
Output: -1.0 to 1.0 (duty cycle)
```

---

## Jika Masih Tidak Bekerja

### 1. Reset ke Default
```c
// Restore open loop test code:
enable_pid_control = 0;
open_loop_duty = 0.3f;

// Atau gunakan kode lama (run_motor):
run_motor(angle_dummy, pwm_values);
angle_dummy += 30.0;
HAL_Delay(1);
TIM1->CCR1 = pwm_values[0];
TIM1->CCR2 = pwm_values[1];
TIM1->CCR3 = pwm_values[2];
```

### 2. Test Hardware
- Test motor dengan power supply langsung
- Test encoder dengan I2C scanner
- Test driver dengan PWM manual

### 3. Check CubeMX Configuration
- TIM1: PWM mode, center-aligned, period 4095
- TIM6: 10kHz interrupt
- I2C2: DMA enabled
- DMA: Interrupt enabled, proper priority

---

## Contact & Support

Jika masih ada masalah, siapkan informasi berikut:
1. Screenshot Live Expressions
2. Nilai semua variabel debug
3. Konfigurasi motor (pole pairs, voltage, dll)
4. Hasil test sequence di atas
