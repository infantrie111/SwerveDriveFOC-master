# PID Angle Control dengan Six-Step Commutation untuk BLDC Motor

## Deskripsi
Implementasi ini menyediakan kontrol sudut BLDC motor menggunakan PID controller dengan six-step commutation (tanpa FOC). Sistem membaca sudut dari encoder AS5600 dan mengontrol posisi motor menggunakan algoritma PID.

## File-file Baru

### 1. SixStep.h & SixStep.c
File ini mengimplementasikan six-step commutation untuk BLDC motor:
- **Six-Step Commutation**: Metode komutasi sederhana yang membagi satu putaran elektrik menjadi 6 sektor (masing-masing 60°)
- **Kontrol PWM**: Menghasilkan sinyal PWM untuk ketiga fase motor (A, B, C)
- **Arah Putaran**: Mendukung kontrol arah forward dan reverse

### 2. Modifikasi main.c
File main.c telah dimodifikasi untuk mengintegrasikan PID angle control dengan six-step commutation.

## Cara Kerja

### 1. Inisialisasi (di fungsi main)
```c
// Initialize PID Controller
PID_Init(&PositionPID, 0.01, 0.001, 0.005, 1.0, -1.0);

// Initialize Six-Step Commutation
SixStep_Init(&SixStep1, 7, 4095);  // 7 pole pairs, PWM max 4095
```

### 2. Kontrol Loop (di TIM6 interrupt - 10 kHz)
```c
if (enable_pid_control) {
    // Mode PID: Kontrol sudut dengan PID
    pid_output = PID_Calculation(&PositionPID, target_angle, angle_mechanic, dt);
    SixStep_Update(&SixStep1, angle_mechanic, pid_output);
} else {
    // Mode Open Loop: Six-step dengan duty cycle tetap
    SixStep_Update(&SixStep1, angle_mechanic, 0.3f);
}

// Apply PWM ke motor
TIM1->CCR1 = SixStep1.PWM_A;
TIM1->CCR2 = SixStep1.PWM_B;
TIM1->CCR3 = SixStep1.PWM_C;
```

## Parameter yang Dapat Disesuaikan

### 1. PID Parameters (di main.c, line ~290)
```c
PID_Init(&PositionPID, Kp, Ki, Kd, MaxOutput, MinOutput);
```
- **Kp = 0.01**: Proportional gain (tingkatkan untuk respon lebih cepat)
- **Ki = 0.001**: Integral gain (tingkatkan untuk mengurangi steady-state error)
- **Kd = 0.005**: Derivative gain (tingkatkan untuk mengurangi overshoot)
- **MaxOutput = 1.0**: Duty cycle maksimum (100%)
- **MinOutput = -1.0**: Duty cycle minimum (-100% untuk reverse)

### 2. Target Angle (di main.c, line ~339)
```c
target_angle = 90.0f;  // Target sudut dalam derajat (0-360)
```

### 3. Enable/Disable PID Control (di main.c, line ~342)
```c
enable_pid_control = 0;  // 0 = open loop, 1 = PID control
```

### 4. Motor Parameters (di main.c, line ~295)
```c
SixStep_Init(&SixStep1, pole_pairs, pwm_max);
```
- **pole_pairs**: Jumlah pole pairs motor (default: 7)
- **pwm_max**: Nilai PWM maksimum (default: 4095 untuk 12-bit)

### 5. Open Loop Duty Cycle (di main.c, line ~1404)
```c
float open_loop_duty = 0.3f;  // 30% duty cycle untuk testing
```

## Six-Step Commutation Pattern

Six-step commutation membagi satu putaran elektrik (360°) menjadi 6 sektor:

| Sektor | Sudut Elektrik | Phase A | Phase B | Phase C | Keterangan |
|--------|---------------|---------|---------|---------|------------|
| 1      | 0° - 60°      | HIGH    | LOW     | OFF     | A+, B-     |
| 2      | 60° - 120°    | HIGH    | OFF     | LOW     | A+, C-     |
| 3      | 120° - 180°   | OFF     | HIGH    | LOW     | B+, C-     |
| 4      | 180° - 240°   | LOW     | HIGH    | OFF     | B+, A-     |
| 5      | 240° - 300°   | LOW     | OFF     | HIGH    | C+, A-     |
| 6      | 300° - 360°   | OFF     | LOW     | HIGH    | C+, B-     |

- **HIGH** = pwm_center + pwm_amplitude
- **LOW** = pwm_center - pwm_amplitude  
- **OFF** = pwm_center (floating/neutral)

## Cara Menggunakan

### Mode 1: Open Loop Testing
1. Set `enable_pid_control = 0` (line ~342)
2. Atur `open_loop_duty` untuk mengontrol kecepatan (line ~1404)
3. Motor akan berputar dengan duty cycle tetap
4. Gunakan mode ini untuk testing awal

### Mode 2: PID Angle Control
1. Set `enable_pid_control = 1` (line ~342)
2. Set `target_angle` ke sudut yang diinginkan (line ~339)
3. Motor akan mengontrol posisi ke target angle
4. Tuning PID parameters jika diperlukan

### Mode 3: Calibration Mode
1. Set `enable_pid_control = 0`
2. Uncomment kode kalibrasi (line ~1446-1450)
3. Motor akan lock pada electrical angle 0°
4. Baca nilai `angle_mechanic` untuk menentukan offset

## Tuning PID

### Langkah-langkah Tuning:
1. **Start dengan Kp saja** (Ki=0, Kd=0):
   - Mulai dengan Kp kecil (0.01)
   - Tingkatkan Kp sampai motor merespon
   - Jika oscillate, kurangi Kp

2. **Tambahkan Ki**:
   - Mulai dengan Ki kecil (0.001)
   - Tingkatkan Ki untuk mengurangi steady-state error
   - Jika terlalu besar, motor akan oscillate

3. **Tambahkan Kd**:
   - Mulai dengan Kd kecil (0.005)
   - Tingkatkan Kd untuk mengurangi overshoot
   - Jika terlalu besar, motor akan jitter

### Contoh Parameter untuk Motor yang Berbeda:

**Motor Kecil (Low Inertia):**
```c
PID_Init(&PositionPID, 0.02, 0.002, 0.01, 1.0, -1.0);
```

**Motor Besar (High Inertia):**
```c
PID_Init(&PositionPID, 0.005, 0.0005, 0.002, 1.0, -1.0);
```

**Motor Cepat (High Speed):**
```c
PID_Init(&PositionPID, 0.015, 0.001, 0.008, 1.0, -1.0);
```

## Monitoring dan Debugging

### Variables untuk Live Watch:
- `angle_mechanic`: Sudut mekanik saat ini (0-360°)
- `target_angle`: Target sudut (0-360°)
- `pid_output`: Output PID (duty cycle -1.0 to 1.0)
- `SixStep1.current_sector`: Sektor komutasi saat ini (1-6)
- `SixStep1.electrical_angle`: Sudut elektrik (0-360°)
- `SixStep1.PWM_A/B/C`: Nilai PWM untuk setiap fase
- `enable_pid_control`: Status mode kontrol

### Debug Tips:
1. Jika motor tidak bergerak:
   - Cek `angle_mechanic` apakah berubah
   - Cek `SixStep1.PWM_A/B/C` apakah berubah
   - Cek `enable_pid_control` apakah sesuai

2. Jika motor oscillate:
   - Kurangi Kp
   - Kurangi Ki
   - Tambahkan Kd

3. Jika motor lambat merespon:
   - Tingkatkan Kp
   - Tingkatkan duty cycle (untuk open loop)

## Perbedaan dengan FOC

| Aspek | Six-Step | FOC |
|-------|----------|-----|
| Kompleksitas | Sederhana | Kompleks |
| Efisiensi | Moderate | Tinggi |
| Torque Ripple | Tinggi | Rendah |
| Kecepatan Max | Moderate | Tinggi |
| CPU Usage | Rendah | Tinggi |
| Implementasi | Mudah | Sulit |

## Keuntungan Six-Step:
- ✅ Implementasi sederhana
- ✅ CPU usage rendah
- ✅ Mudah di-debug
- ✅ Cocok untuk aplikasi yang tidak memerlukan torque halus
- ✅ Tidak memerlukan current sensing (optional)

## Kekurangan Six-Step:
- ❌ Torque ripple tinggi
- ❌ Efisiensi lebih rendah dari FOC
- ❌ Noise akustik lebih tinggi
- ❌ Kurang halus pada kecepatan rendah

## Troubleshooting

### Problem: Motor tidak berputar
**Solusi:**
1. Cek koneksi encoder AS5600
2. Cek `angle_mechanic` di debugger
3. Cek `enable_pid_control` setting
4. Tingkatkan `open_loop_duty` untuk testing

### Problem: Motor berputar tapi tidak ke target angle
**Solusi:**
1. Set `enable_pid_control = 1`
2. Tuning PID parameters
3. Cek `target_angle` value
4. Cek pole pairs setting

### Problem: Motor oscillate/vibrate
**Solusi:**
1. Kurangi Kp dan Ki
2. Tambahkan Kd
3. Kurangi duty cycle
4. Cek mechanical coupling

### Problem: Motor berputar arah salah
**Solusi:**
1. Tukar dua phase wire (A dan B atau B dan C)
2. Atau gunakan `SixStep_SetDirection(&SixStep1, -1)`

## Contoh Aplikasi

### 1. Position Hold
```c
target_angle = 180.0f;  // Hold at 180 degrees
enable_pid_control = 1;
```

### 2. Step Response Test
```c
// Di main loop, uncomment:
static uint32_t step_timer = 0;
if (HAL_GetTick() - step_timer > 5000) {
    target_angle = (target_angle == 0.0f) ? 180.0f : 0.0f;
    step_timer = HAL_GetTick();
}
```

### 3. Continuous Rotation
```c
// Di main loop:
target_angle += 1.0f;
if (target_angle >= 360.0f) target_angle = 0.0f;
```

## Referensi
- Six-Step Commutation: Metode komutasi BLDC yang membagi putaran elektrik menjadi 6 sektor
- PID Control: Proportional-Integral-Derivative controller untuk kontrol posisi
- AS5600: Magnetic encoder untuk pembacaan sudut

## Catatan Penting
1. **Pole Pairs**: Pastikan setting pole pairs sesuai dengan motor Anda
2. **PWM Frequency**: TIM1 menggunakan center-aligned mode dengan period 4095
3. **Control Frequency**: Loop kontrol berjalan di 10 kHz (TIM6 interrupt)
4. **Encoder Resolution**: AS5600 memberikan resolusi 12-bit (4096 steps)
5. **FOC Code**: Kode FOC telah di-comment, tidak digunakan dalam implementasi ini

## Lisensi
Copyright (c) 2024-2025 STMicroelectronics
