# Aeruby: STM32F407 ile Hava Savunma Sistemi Gömülü Yazılımı

Teknofest 2025 Hava Savunma Sistemleri Yarışması için geliştirdiğimiz, kamera ile hedef tespit eden ve lazerle angaje olan pan-tilt taret sisteminin STM32F407 üzerinde çalışan gömülü yazılımı.

STM32 bu sistemde şu işleri yürütür:

- Bilgisayardaki görüntü işleme yazılımından UART üzerinden hedef hatasını alır
- İki NEMA 17 step motoru (pan ve tilt) DRV8833 sürücüler üzerinden yarım adım modunda sürer
- Hedef takibini PI kontrolcü, hız rampası ve yazılımsal eksen sınırlarıyla yapar
- TFMini LiDAR'dan I2C ile mesafe okur, ince kenarlı mercek denklemiyle odak mercek konumunu hesaplar ve SG90 servo ile merceği konumlar
- Lazer modülünü PWM ile sürer, lazeri yalnızca bütün güvenlik koşulları sağlandığında açar
- Acil durdurma butonuyla motorları ve lazeri kesintisiz biçimde devre dışı bırakır

---

## Bu Depo Hakkında Önemli Not

Projenin 2025'te tamamlanan kaynak kodları zamanla kayboldu. Bu depodaki yazılım, eksik kalan kısımların takımın Kritik Tasarım Raporu ve elektronik sistem şeması esas alınarak yeniden tamamlanmasıyla oluşturuldu. Sistem mimarisi, donanım seçimleri, pin atamaları, haberleşme yapısı ve odak hesabı orijinal projeyle aynıdır.

Bu sürüm gerçek donanım üzerinde henüz çalıştırılmadı. Donanımdan bağımsız birimler (komut ayrıştırıcı, PI kontrolcü, odak hesabı, step motor adım üreteci, LiDAR veri çözücü) bilgisayarda birim testleriyle, takip döngüsü ise kapalı çevrim simülasyonla doğrulandı. Ayrıntılar [Doğrulama](#9-doğrulama) bölümünde.

---

## İçindekiler

1. [Proje Hakkında](#1-proje-hakkında)
2. [Sistem Mimarisi](#2-sistem-mimarisi)
3. [Donanım ve Pin Bağlantıları](#3-donanım-ve-pin-bağlantıları)
4. [STM32CubeIDE'de Proje Oluşturma ve Konfigürasyon](#4-stm32cubeidede-proje-oluşturma-ve-konfigürasyon)
5. [Dosyaları Projeye Ekleme ve main.c](#5-dosyaları-projeye-ekleme-ve-mainc)
6. [Seri Haberleşme Protokolü](#6-seri-haberleşme-protokolü)
7. [Derleme, Yükleme ve Test](#7-derleme-yükleme-ve-test)
8. [Kodun Çalışma Mantığı](#8-kodun-çalışma-mantığı)
9. [Doğrulama](#9-doğrulama)
10. [Geriye Dönüp Bakınca](#10-geriye-dönüp-bakınca)

---

## 1. Proje Hakkında

**MEKTOP Aeruby** takımı olarak Teknofest 2025 Hava Savunma Sistemleri Yarışması'na katıldık. Yarışmada sistemden sahadaki renkli balonları tespit etmesi, dost ve düşman hedefleri ayırt etmesi ve angajman tahtasındaki QR koda göre seçilen hedefi etkisiz hale getirmesi bekleniyordu. Takım video aşamasına kadar ilerledi.

Takımda elektronik ekibinde gömülü sistem sorumlusu olarak yer aldım. Elektronik ekibinde işleri konu konu bölmedik. Elektronik mimariyi ve STM32 üzerindeki gömülü yazılımı ekip arkadaşlarımla birlikte yürüttük. Mekanik tasarım (gezegen dişli kutusu, gövde, mercek mekanizması) ve bilgisayar tarafındaki görüntü işleme yazılımı takımın diğer üyelerinin sorumluluğundaydı.

Sistemin temel bileşenleri:

| Bileşen | Model | Görevi |
|---|---|---|
| Mikrodenetleyici | STM32F407VGT6 (STM32F4 Discovery) | Motor, servo, lazer ve sensör kontrolü |
| Step motor (2 adet) | NEMA 17HS4401 + 4:1 gezegen dişli kutusu | Pan ve tilt eksenleri |
| Motor sürücü (2 adet) | DRV8833 | Çift H-köprü, her motor için bir sürücü |
| Servo | Tower Pro SG90 | Odak merceğini vidalı mil üzerinden hareket ettirir |
| Lazer | 40 W lazer modülü (450 nm) | Hedefi etkisiz hale getirir, PWM/TTL kontrollü |
| Mesafe sensörü | TFMini Micro LiDAR (Qwiic, I2C) | Hedef mesafesi, odak hesabının girdisi |
| Kamera | USB web kamerası | Görüntü işleme bilgisayarda yapılır |
| Haberleşme | USB-TTL dönüştürücü | Bilgisayar ile STM32 arası UART |
| Güç | 22.2 V 6S 3300 mAh LiPo, güç dağıtım kartı, LM2596S, 90 A sigorta | |

---

## 2. Sistem Mimarisi

```
  USB kamera ──> Bilgisayar (Python, OpenCV) ──UART──> STM32F407 ──GPIO──> DRV8833 x2 ──> NEMA 17 x2 (pan, tilt)
                  hedef tespiti, QR okuma          ^           ├──PWM (TIM13)──> SG90 servo ──> odak merceği
                  dost/düşman ayrımı               |           ├──PWM (TIM14)──> Lazer modülü
                                                   |           ├──I2C1─────────> TFMini LiDAR
                                         $DURUM telemetrisi    └──EXTI0────────< Acil durdurma butonu
```

Görev paylaşımı şu şekildedir: Bilgisayar "hedef görüntü merkezinden kaç piksel uzakta" sorusunu cevaplar ve bu farkı saniyede yaklaşık 30 kez STM32'ye gönderir. STM32 bu hatayı motor hızına çevirir, mesafeye göre odağı ayarlar ve lazerin ne zaman açılabileceğine kendisi karar verir. Lazer ve motorlarla ilgili son söz her zaman STM32'dedir. Bilgisayar yazılımı donsa veya kablo kopsa bile zaman aşımları sayesinde lazer kapanır, motorlar durur.

---

## 3. Donanım ve Pin Bağlantıları

Pin atamaları orijinal elektronik sistem şemasıyla aynıdır.

| Sinyal | STM32 pini | Çevre birimi | Bağlandığı yer |
|---|---|---|---|
| LiDAR SCL | PB6 | I2C1_SCL | TFMini SCL |
| LiDAR SDA | PB7 | I2C1_SDA | TFMini SDA |
| PWM1 (servo) | PA6 | TIM13_CH1 | SG90 sinyal ucu |
| PWM2 (lazer) | PA7 | TIM14_CH1 | Lazer modülü PWM/TTL girişi |
| MotorG11 | PB0 | GPIO çıkış | DRV8833 (1) IN1 |
| MotorG12 | PB1 | GPIO çıkış | DRV8833 (1) IN2 |
| MotorG13 | PE7 | GPIO çıkış | DRV8833 (1) IN3 |
| MotorG14 | PE8 | GPIO çıkış | DRV8833 (1) IN4 |
| MotorG21 | PB3 | GPIO çıkış | DRV8833 (2) IN1 |
| MotorG22 | PD7 | GPIO çıkış | DRV8833 (2) IN2 |
| MotorG23 | PD5 | GPIO çıkış | DRV8833 (2) IN3 |
| MotorG24 | PD4 | GPIO çıkış | DRV8833 (2) IN4 |
| UART TX | PA2 | USART2_TX | USB-TTL RX |
| UART RX | PA3 | USART2_RX | USB-TTL TX |
| Acil durdurma | PA0 | GPIO_EXTI0 | Acil durdurma butonu (Discovery üzerinde mavi USER butonu) |
| Lazer LED | PD13 | GPIO çıkış | Discovery turuncu LED, lazer açıkken yanar |
| Acil LED | PD14 | GPIO çıkış | Discovery kırmızı LED, acil durumda yanar |
| Durum LED | PD15 | GPIO çıkış | Discovery mavi LED, yazılım çalışırken yanıp söner |
| MEMS CS | PE3 | GPIO çıkış | Karttaki ivmeölçerin CS pini, sürekli 1 tutulur |

Motor 1 pan eksenini, motor 2 tilt eksenini sürer. NEMA 17 motorun A bobini DRV8833'ün OUT1-OUT2 çıkışlarına, B bobini OUT3-OUT4 çıkışlarına bağlanır.

**STM32F4 Discovery kartına özgü notlar:**

- **PA6 ve PA7** karttaki LIS3DSH ivmeölçerin SPI hatlarına da bağlıdır. İvmeölçerin CS pini (PE3) 1 seviyesinde tutulduğunda SPI arayüzü seçili olmaz ve bu hatlara veri sürmez. Bu yüzden PE3 çıkış olarak ayarlanır ve başlangıçta 1 yapılır.
- **PB3** kartta ST-LINK'in SWO hattına gider. Debug modu "Serial Wire" seçildiğinde SWO kullanılmaz ve PB3 normal GPIO olarak çalışır.
- **PD4** karttaki ses çipinin (CS43L22) reset pinine, **PD5** USB güç anahtarının hata çıkışına bağlıdır. Bu projede ses çipi ve USB OTG kullanılmadığı için çakışma oluşmaz.
- **PA0** kartta mavi USER butonuna bağlıdır ve butona basıldığında 1 seviyesine çıkar. Bu sayede acil durdurma mantığı gerçek buton olmadan da kart üzerindeki butonla test edilebilir.

**Besleme:** TFMini Qwiic modülü 5 V ile beslenir, haberleşmesi 3.3 V seviyesindedir ve STM32'ye doğrudan bağlanabilir. Bütün modüllerin GND hatları ortak olmalıdır.

---

## 4. STM32CubeIDE'de Proje Oluşturma ve Konfigürasyon

### 4.1 Yeni proje oluştur

1. **File > New > STM32 Project** menüsüne tıkla.
2. **Board Selector** sekmesine geç, **Commercial Part Number** kutusuna `STM32F4DISCOVERY` yaz ve kartı seç. **Next**'e tıkla.
3. **Project Name** alanına `Aeruby` yaz ve **Finish**'e tıkla.
4. **"Initialize all peripherals with their default Mode?"** sorusuna **No** de. Karttaki ses çipi, USB ve ivmeölçer ayarları projeye eklenmez.
5. `Aeruby.ioc` dosyası açılır ve **Pinout & Configuration** ekranı görünür.

### 4.2 Sistem ve saat ayarları

1. **System Core > RCC**: **High Speed Clock (HSE)** `Crystal/Ceramic Resonator` olmalı.
2. **System Core > SYS**: **Debug** `Serial Wire` olmalı. Bu ayar PB3'ü serbest bırakır.
3. **Clock Configuration** sekmesinde **HCLK (MHz)** kutusuna `168` yaz ve Enter'a bas. Çıkan pencereye **OK** de. Bu ayarda APB1 zamanlayıcı saati 84 MHz olur. Aşağıdaki bütün zamanlayıcı değerleri bu frekansa göre hesaplanmıştır.

### 4.3 I2C1 (LiDAR)

1. **Connectivity > I2C1**, **I2C** açılır listesinden `I2C` seç.
2. Çip görünümünde **PB6** `I2C1_SCL`, **PB7** `I2C1_SDA` olmalı. SDA farklı bir pine (örneğin PB9) atandıysa **PB7**'ye tıklayıp `I2C1_SDA` seç.
3. **Parameter Settings**:
   - **I2C Speed Mode:** `Fast Mode`
   - **I2C Clock Speed (Hz):** `400000`
4. **NVIC Settings** sekmesinde **I2C1 event interrupt** ve **I2C1 error interrupt** kutularını işaretle. LiDAR okuması kesme tabanlı sıralı I2C fonksiyonlarıyla yapıldığı için bu kesmeler zorunludur.

### 4.4 TIM13 (servo PWM, 50 Hz)

1. Çip görünümünde **PA6**'ya tıkla ve `TIM13_CH1` seç.
2. **Timers > TIM13**: **Activated** kutusunu işaretle, **Channel1** için `PWM Generation CH1` seç.
3. **Parameter Settings**:
   - **Prescaler:** `83` (84 MHz / 84 = 1 MHz, her tik 1 mikrosaniye)
   - **Counter Period:** `19999` (20 ms periyot, 50 Hz)
   - **Pulse:** `0`

Bu ayarda karşılaştırma değeri doğrudan mikrosaniye cinsinden darbe genişliğidir. SG90 için 500 değeri 0 dereceye, 2500 değeri 180 dereceye karşılık gelir.

### 4.5 TIM14 (lazer PWM, 1 kHz)

1. Çip görünümünde **PA7**'ye tıkla ve `TIM14_CH1` seç.
2. **Timers > TIM14**: **Activated** kutusunu işaretle, **Channel1** için `PWM Generation CH1` seç.
3. **Parameter Settings**:
   - **Prescaler:** `83`
   - **Counter Period:** `999` (1 kHz)
   - **Pulse:** `0`

Servo ve lazer için ayrı zamanlayıcı kullanılmasının nedeni frekans farkıdır. Servo 50 Hz ister, lazer modülü ise daha yüksek frekansta daha düzgün güç ayarı verir. Aynı zamanlayıcının iki kanalı aynı frekansta çalışmak zorunda olduğu için PA6 ve PA7 bağımsız TIM13 ve TIM14'e atanmıştır.

### 4.6 TIM6 (step motor zamanlayıcısı, 10 kHz)

1. **Timers > TIM6**: **Activated** kutusunu işaretle.
2. **Parameter Settings**:
   - **Prescaler:** `83`
   - **Counter Period:** `99` (1 MHz / 100 = 10 kHz)
3. **NVIC Settings**: **TIM6 global interrupt, DAC1 and DAC2 underrun error interrupts** kutusunu işaretle.

### 4.7 USART2 (bilgisayar haberleşmesi)

1. **Connectivity > USART2**, **Mode** için `Asynchronous` seç. **PA2** `USART2_TX`, **PA3** `USART2_RX` olur.
2. **Parameter Settings**: **Baud Rate** `115200`, **Word Length** `8 Bits`, **Parity** `None`, **Stop Bits** `1`.
3. **NVIC Settings**: **USART2 global interrupt** kutusunu işaretle.

### 4.8 GPIO pinleri

Her pin için çip görünümünde pine sol tıklayıp modu seç, sonra sağ tıklayıp **Enter User Label** ile etiketini yaz. Etiketler koddaki isimlerle birebir aynı olmalıdır.

| Pin | Mod | Etiket |
|---|---|---|
| PB0 | GPIO_Output | `MOTOR1_IN1` |
| PB1 | GPIO_Output | `MOTOR1_IN2` |
| PE7 | GPIO_Output | `MOTOR1_IN3` |
| PE8 | GPIO_Output | `MOTOR1_IN4` |
| PB3 | GPIO_Output | `MOTOR2_IN1` |
| PD7 | GPIO_Output | `MOTOR2_IN2` |
| PD5 | GPIO_Output | `MOTOR2_IN3` |
| PD4 | GPIO_Output | `MOTOR2_IN4` |
| PD13 | GPIO_Output | `LED_LAZER` |
| PD14 | GPIO_Output | `LED_ACIL` |
| PD15 | GPIO_Output | `LED_DURUM` |
| PE3 | GPIO_Output | `MEMS_CS` |
| PA0 | GPIO_EXTI0 | `ACIL` |

Ardından **System Core > GPIO** ekranında:

- **PE3** için **GPIO output level** `High` olmalı. Diğer bütün çıkışlar `Low` kalır.
- **PA0** için **GPIO mode** `External Interrupt Mode with Rising/Falling edge trigger detection`, **GPIO Pull-up/Pull-down** `Pull-down` olmalı.
- **NVIC** sekmesinde **EXTI line0 interrupt** kutusunu işaretle.

### 4.9 Kesme öncelikleri

**System Core > NVIC** ekranında **Preemption Priority** değerlerini şu şekilde ayarla (küçük sayı yüksek önceliktir):

| Kesme | Öncelik | Neden |
|---|---|---|
| TIM6 | 0 | Step darbeleri titremesiz üretilmeli |
| EXTI line0 | 1 | Acil durdurma, haberleşmeden önce gelir |
| I2C1 event / error | 2 | LiDAR okuması |
| USART2 | 3 | Bilgisayar haberleşmesi |
| Time base: System tick timer | 15 | Varsayılan |

Acil durdurma kesmesinin TIM6'dan düşük öncelikte olması bilinçli bir tercihtir. Ayrıntısı [8.5 bölümünde](#85-acil-durdurma-ve-kesme-öncelikleri).

### 4.10 Kod üretme

1. **Project Manager > Code Generator**: **"Generate peripheral initialization as a pair of '.c/.h' files per peripheral"** seçeneği **işaretsiz** olmalı. Böylece bütün başlatma kodu `main.c` içinde üretilir.
2. **Ctrl+S** ile kaydet ve kod üretme sorusuna **Yes** de.

---

## 5. Dosyaları Projeye Ekleme ve main.c

### 5.1 Modül dosyaları

| Dosya | Klasör | Görevi |
|---|---|---|
| `komut.h`, `komut.c` | `Core/Inc`, `Core/Src` | UART satır ayrıştırıcı, checksum kontrolü |
| `pid.h`, `pid.c` | `Core/Inc`, `Core/Src` | Integral pencereli PID kontrolcü |
| `odak.h`, `odak.c` | `Core/Inc`, `Core/Src` | Mercek konumu ve servo açısı hesabı |
| `step_motor.h`, `step_motor.c` | `Core/Inc`, `Core/Src` | Yarım adım dizisi, adım üreteci, eksen sınırları |
| `lidar.h`, `lidar.c` | `Core/Inc`, `Core/Src` | TFMini I2C okuma ve veri çözme |
| `seri_port.h`, `seri_port.c` | `Core/Inc`, `Core/Src` | Kesme tabanlı halka tamponlu UART |

Dosyaları STM32CubeIDE'deki **Project Explorer** penceresinde ilgili klasöre sürükleyip bırak. Sorulursa **Copy files** seç.

### 5.2 main.c

Depodaki `Core/Src/main.c` ve `Core/Inc/main.h` dosyaları, yukarıdaki konfigürasyonla üretilen dosyaların kullanıcı kodu eklenmiş halidir. Konfigürasyonu birebir uyguladıysan üretilen dosyaların yerine doğrudan bunları koyabilirsin.

Kendi ürettiğin `main.c` üzerinde çalışmak istersen, depodaki dosyada aşağıdaki bölümlerin içeriğini kendi dosyandaki aynı isimli bölümlere kopyala. STM32CubeIDE kodu yeniden ürettiğinde yalnızca bu bölümlerin içi korunur.

| Bölüm | İçerik |
|---|---|
| `USER CODE BEGIN Includes` | Modül başlık dosyaları, `stdio.h`, `stdlib.h` |
| `USER CODE BEGIN PTD` | `SistemModu` enum tanımı |
| `USER CODE BEGIN PD` | Bütün ayar sabitleri (periyotlar, kazançlar, eksen sınırları, yön işaretleri) |
| `USER CODE BEGIN PV` | Motor, LiDAR, PID nesneleri ve durum değişkenleri |
| `USER CODE BEGIN PFP` | Yardımcı fonksiyon prototipleri |
| `USER CODE BEGIN 0` | Acil durum, lazer, komut işleme, kontrol döngüsü, odak ve telemetri fonksiyonları |
| `USER CODE BEGIN 1` | Ana döngü zaman değişkenleri |
| `USER CODE BEGIN 2` | Modüllerin başlatılması, PWM ve TIM6'nın çalıştırılması |
| `USER CODE BEGIN 3` | Ana döngü (komut okuma, acil durum yoklaması, zamanlanmış görevler) |
| `USER CODE BEGIN 4` | HAL geri çağırma fonksiyonları (EXTI, TIM6, UART) |
| `USER CODE BEGIN Error_Handler_Debug` | Hata durumunda lazeri ve motor bobinlerini kapatma |

---

## 6. Seri Haberleşme Protokolü

Ayar: 115200 baud, 8 veri biti, parite yok, 1 stop biti. Her mesaj `$` ile başlar ve `\n` (veya `\r\n`) ile biter. Alanlar virgülle ayrılır.

İsteğe bağlı olarak mesajın sonuna NMEA tarzı checksum eklenebilir: `$HEDEF,12,-4*5B`. Checksum, `$` ile `*` arasındaki bütün karakterlerin XOR'udur ve iki haneli onaltılık sayı olarak yazılır. Checksum varsa ve tutmuyorsa mesaj reddedilir.

### 6.1 Bilgisayardan STM32'ye

| Komut | Örnek | Açıklama |
|---|---|---|
| `$HEDEF,ex,ey` | `$HEDEF,-120,45` | Hedefin görüntü merkezine göre piksel hatası. ex pozitifse hedef sağda, ey pozitifse hedef aşağıda. Yaklaşık 30 Hz ile gönderilir. Cevap verilmez. |
| `$KAYIP` | `$KAYIP` | Hedef görüntüden çıktı. Motorlar yavaşlayarak durur, 3 s sonra sistem başlangıç konumuna döner. |
| `$ARM` | `$ARM` | Lazeri kullanıma hazır hale getirir. Bu komut gelmeden lazer hiçbir koşulda açılmaz. |
| `$DISARM` | `$DISARM` | Lazeri kapatır ve kilitler. |
| `$LAZER,g` | `$LAZER,80` | Lazer güç isteği, 0 ile 100 arası yüzde. En az 300 ms'de bir tekrarlanmalıdır. |
| `$ODAK,mm` | `$ODAK,5500` | Odak mesafesini elle sabitler (300 ile 12000 mm arası). `$ODAK,0` LiDAR'a göre otomatik odağa döner. |
| `$EV` | `$EV` | Başlangıç konumuna dön. |
| `$DUR` | `$DUR` | Motorları anında durdur, lazeri kapat. |
| `$RESET_OK` | `$RESET_OK` | Acil durumdan çıkış. Buton bırakılmış olmalıdır. |

### 6.2 STM32'den bilgisayara

| Mesaj | Açıklama |
|---|---|
| `$HAZIR,LIDAR_OK` veya `$HAZIR,LIDAR_YOK` | Açılışta bir kez gönderilir |
| `$ACK,KOMUT` | Komut kabul edildi |
| `$NACK,KOMUT` | Komut reddedildi (aralık dışı değer, acil durumda komut vb.) |
| `$NACK,GECERSIZ` | Mesaj çözülemedi |
| `$ACIL,AKTIF` | Acil durdurma devreye girdi |
| `$DURUM,mod,mesafe,pan,tilt,servo,lazer,acil` | 10 Hz telemetri |

Telemetri alanları: `mod` (0 bekleme, 1 takip, 2 eve dönüş, 3 acil), `mesafe` (cm, geçersizse 0), `pan` ve `tilt` (yarım adım cinsinden konum), `servo` (derece), `lazer` (uygulanan güç yüzdesi), `acil` (0 veya 1).

---

## 7. Derleme, Yükleme ve Test

### 7.1 Karta yükleme

1. **Project > Build Project** (Ctrl+B) ile derle.
2. Kartı USB ile bağla ve **Run > Debug** (F11) ile yükle. İlk seferde açılan pencerede **OK** de.
3. **Run > Resume** (F8) ile programı çalıştır. Mavi LED yarım saniyede bir yanıp sönmeye başlar.

### 7.2 Live Expressions ile izleme

Debug sırasında **Window > Show View > Live Expressions** penceresine şu değişkenleri ekle:

| Değişken | Anlamı |
|---|---|
| `mod` | Sistem modu |
| `lidarMesafeCm` | LiDAR mesafesi |
| `mercekKonumu` | Hesaplanan ikinci mercek konumu (mm) |
| `servoAcisi` | Servo açısı (derece) |
| `lazerCikis` | Uygulanan lazer gücü (yüzde) |
| `panMotor.konum`, `tiltMotor.konum` | Eksen konumları (yarım adım) |
| `lidar.hataSayaci` | Başarısız I2C okuma sayısı |

### 7.3 Bilgisayardan test

`tools/seri_test.py`, protokolü elle denemek için yazılmış küçük bir test aracıdır. Takımın görüntü işleme yazılımı değildir, yalnızca STM32 tarafını kamera olmadan sınamaya yarar. `pyserial` kütüphanesi gerekir:

```
pip install pyserial
```

Komutları elle göndermek için:

```
python tools/seri_test.py COM5
```

Sanal bir hedef hatası üretip motorların takibini izlemek için (20 saniye, 200 piksel genlik):

```
python tools/seri_test.py COM5 --demo 20 --genlik 200
```

Linux'ta port adı genellikle `/dev/ttyUSB0` olur.

**Önerilen ilk test sırası:**

1. Motorları bağlamadan kartı çalıştır, `$DURUM` mesajlarının geldiğini gör.
2. Kart üzerindeki mavi USER butonuna bas. Kırmızı LED yanmalı, `$ACIL,AKTIF` gelmeli. Butonu bırakıp `$RESET_OK` gönder.
3. Lazer modülü yerine PA7'ye osiloskop veya LED bağla. `$ARM` gönderip demo modunu çalıştır. Lazer çıkışı yalnızca demo hatası 15 pikselin altına indiğinde ve `$LAZER` istekleri geldikçe aktif olmalı.
4. Motorları bağla, demo modunda yön işaretlerini kontrol et. Eksen ters dönüyorsa `PAN_YON` veya `TILT_YON` sabitinin işaretini değiştir.

### 7.4 Bilgisayarda birim testleri

`test` klasöründeki testler STM32'ye ihtiyaç duymadan, GCC ile bilgisayarda çalışır:

```
cd test
make
```

---

## 8. Kodun Çalışma Mantığı

### 8.1 Sistem modları

```
             $HEDEF                          200 ms hedef gelmezse motorlar durur
  BEKLEME ─────────────> TAKİP ──────────────────────────────────────────────┐
     ^                     ^                                                 | 3 s hedef gelmezse
     |  konum = 0          |  $HEDEF                                         v
     └────────────────── EVE DÖNÜŞ <─────────────────────────────────────────┘

  Herhangi bir moddan, buton basılınca:  ACİL  (yalnızca $RESET_OK ile çıkılır)
```

Ana döngü bloklamadan çalışır ve işleri `HAL_GetTick()` ile zamanlar: kontrol döngüsü 100 Hz, LiDAR okuma ve odak güncellemesi 50 Hz, telemetri 10 Hz. Step darbeleri ana döngüden bağımsız olarak TIM6 kesmesinde üretilir.

### 8.2 Step motor sürme

DRV8833 iki H-köprüden oluşur. Her köprünün iki girişi (IN1-IN2 ve IN3-IN4) bobindeki akımın yönünü belirler: `10` bir yön, `01` ters yön, `00` bobin boşta. Yarım adım modunda her adımda bir bobin değişir ve sekiz fazlık bir dizi oluşur:

| Faz | IN1 | IN2 | IN3 | IN4 | Bobin A | Bobin B |
|---|---|---|---|---|---|---|
| 0 | 1 | 0 | 0 | 0 | + | 0 |
| 1 | 1 | 0 | 1 | 0 | + | + |
| 2 | 0 | 0 | 1 | 0 | 0 | + |
| 3 | 0 | 1 | 1 | 0 | - | + |
| 4 | 0 | 1 | 0 | 0 | - | 0 |
| 5 | 0 | 1 | 0 | 1 | - | - |
| 6 | 0 | 0 | 0 | 1 | 0 | - |
| 7 | 1 | 0 | 0 | 1 | + | - |

Diziyi ileri okumak motoru bir yöne, geri okumak diğer yöne döndürür. 1.8 derecelik motor yarım adımda 0.9 derece döner, 4:1 dişli kutusu çıkışında bu değer **0.225 dereceye** iner.

Adım zamanlaması faz biriktirici yöntemiyle yapılır. TIM6 her 100 mikrosaniyede bir kesme üretir. Her kesmede istenen hız (adım/s) bir biriktiriciye eklenir. Biriktirici 10000'i geçtiğinde bir adım atılır ve 10000 çıkarılır. Örneğin 333 adım/s istendiğinde 3 saniyede tam 999 adım atılır. Bu yöntemle iki motor tek bir zamanlayıcıyla, birbirinden bağımsız hızlarda ve bölme işlemi yapmadan sürülür.

Her adımdan önce yeni konumun yazılımsal sınırlar içinde olup olmadığı kontrol edilir. Pan ekseni ±750 yarım adımla (yaklaşık ±169 derece), tilt ekseni -100 ile +200 yarım adım arasıyla (yaklaşık -22 ile +45 derece) sınırlıdır.

Kontrol döngüsü hız değişimini 4000 adım/s² ile sınırlar. Step motorlar ani hız değişimlerinde adım kaçırabildiği için hedef hız doğrudan uygulanmaz, rampa ile yaklaşılır.

### 8.3 Hedef takibi

Bilgisayardan gelen piksel hatası PI kontrolcüye girer ve çıkışı motor hızına (adım/s) dönüşür. Kontrolcü her yeni `$HEDEF` mesajında çalışır. Kontrol döngüsü 100 Hz olsa da hata bilgisi 30 Hz geldiği için kontrolcüyü mesaj geldikçe çalıştırmak, aynı veriyle tekrar tekrar integral almayı önler.

Kontrolcüde iki önemli ayrıntı vardır:

- **Integral penceresi:** Integral yalnızca hata 60 pikselin altındayken birikir. Büyük bir dönüş sırasında integral şişip hedefi geçmeye (overshoot) yol açmaz. Integral, hedef yaklaştıktan sonra devreye girer ve hareketli hedeflerde kalıcı takip hatasını sıfırlar.
- **Ölü bölge:** 5 pikselin altındaki hatalar sıfır kabul edilir ama integral sıfırlanmaz. Böylece hareketli bir hedefi takip ederken merkezdeyken bile motor gereken hızda dönmeye devam eder.

Kazançlar (`TAKIP_KP = 0.6`, `TAKIP_KI = 0.6`) kapalı çevrim simülasyonla seçildi. Simülasyon varsayımları ve sonuçları [Doğrulama](#9-doğrulama) bölümünde. Gerçek sistemde kamera açısı ve gecikme farklı olacağı için bu değerler başlangıç noktasıdır, sahada ayarlanmalıdır.

### 8.4 Odak hesabı

Lazer ışını iki ince kenarlı mercekten geçer. Birinci mercek (f = 100 mm) lazer kaynağından 75 mm uzakta sabittir. İkinci mercek (f = 300 mm) vidalı mil üzerinde 91 ile 95 mm arasında hareket eder.

İnce kenarlı mercek denklemi:

```
1/f = 1/s + 1/s'
```

Birinci mercek, kaynak odak uzaklığının içinde olduğu için sanal bir görüntü oluşturur: `s' = 1 / (1/100 - 1/75) = -300 mm`. Bu sanal kaynak lazer kaynağının 225 mm gerisindedir. İkinci mercek bu sanal kaynağı hedefe odaklamalıdır.

Sanal kaynak ile hedef arası mesafe `L = D + 225` (D: hedefin lazer kaynağına uzaklığı) olsun. İkinci merceğin sanal kaynağa uzaklığı `u` ise mercek denklemi `u (L - u) = f2 L` haline gelir ve çözümü:

```
u = (L - sqrt(L² - 4 f2 L)) / 2
mercek2 konumu = u - 225
```

Bu formül, takımın raporundaki optik simülasyon sonuçlarını birebir verir:

| Hedef mesafesi | Hesaplanan mercek konumu | Rapordaki simülasyon |
|---|---|---|
| 4895 mm | 95.00 mm | 95 mm (Şekil 16) |
| 6016 mm | 91.00 mm | 91 mm, yaklaşık 6000 mm (Şekil 17) |

Mercek konumu servo açısına vida adımı üzerinden çevrilir. 8 mm adımlı vidada 180 derece dönüş 4 mm doğrusal harekettir, yani `açı = (95 - konum) × 45`. 91-95 mm aralığı sistemin yaklaşık 4.9 ile 6.0 metre arasındaki hedeflere odaklanabildiği anlamına gelir. Bu aralığın dışındaki mesafelerde mercek en yakın sınırda kalır.

LiDAR ölçümü ±6 cm gürültülüdür. Servonun her ölçümde titrememesi için mesafe birinci dereceden alçak geçiren filtreden (katsayı 0.2) geçirilir.

### 8.5 Acil durdurma ve kesme öncelikleri

Acil durdurma üç katmanlıdır:

1. **Kesme:** Butona basıldığı anda EXTI0 kesmesi motor bobinlerini boşa alır, lazer PWM'ini sıfırlar ve sistemi `ACİL` moduna kilitler.
2. **Yoklama:** Ana döngü her turda butonun durumunu ayrıca okur. Kesme herhangi bir nedenle kaçırılsa bile acil durum en geç bir döngü sonra devreye girer.
3. **Kilit:** Acil durumdan yalnızca buton bırakılmışken gelen `$RESET_OK` komutuyla çıkılır. Butonun bırakılması tek başına sistemi yeniden başlatmaz.

Acil durum kesmesi içinde UART'a mesaj yazılmaz. Kesme yalnızca bir bayrak bırakır, `$ACIL,AKTIF` mesajını ana döngü gönderir. Kesme içinde bloklayan UART gönderimi, acil durumda sistemin tepki süresini milisaniyeler mertebesinde uzatırdı.

**Neden TIM6 acil durum kesmesinden daha yüksek öncelikli?** TIM6 kesmesi önce `etkin` bayrağını kontrol eder, sonra bobin pinlerine yazar. Acil durum kesmesi TIM6'yı bu iki işlem arasında kesebilseydi, bobinleri kapattıktan sonra TIM6 kaldığı yerden devam edip bobinleri yeniden enerjilendirebilirdi. Öncelikler bu şekilde ayarlandığında TIM6 her zaman işini bitirir. Acil durum kesmesi önce `etkin` bayrağını sıfırlar, sonra pinleri kapatır. Bekleme en fazla birkaç mikrosaniyedir.

Aynı yarış durumu ana döngü için de geçerlidir. Lazer çıkışını yazan ve acil durumdan çıkışı yapan fonksiyonlar, kontrol ile yazma arasında bir kesme girmesin diye kesmeleri kısa süreliğine kapatarak çalışır.

`Error_Handler` içine düşülürse lazer ve bütün bobin pinleri doğrudan register yazılarak kapatılır.

### 8.6 Lazer güvenlik koşulları

Lazer çıkışı, aşağıdaki koşulların hepsi aynı anda sağlandığında açılır. Koşullar her komut işlendikten hemen sonra ve her kontrol döngüsünde (10 ms) yeniden değerlendirilir. Acil durdurmada lazer kesme içinde anında, hedef merkezden kaydığında yeni hata mesajı işlenir işlenmez, zaman aşımlarında ise en geç 10 ms içinde kapanır.

- Acil durum aktif değil
- `$ARM` komutu alınmış
- Sistem takip modunda
- Son `$LAZER` isteği 300 ms'den yeni
- Son `$HEDEF` mesajı 200 ms'den yeni
- Hedef hatası her iki eksende de 15 pikselin altında
- Tilt ekseni yatayın altını göstermiyor

Son iki koşul raporumuzdaki görev akış diyagramından gelir: "Lazer odağı ile hedef merkezi eşleşti mi?" sorusunun cevabı evet olmadan ateşleme yapılmaz. Zaman aşımları ise bilgisayar yazılımı kilitlenirse lazerin açık kalmamasını garanti eder.

### 8.7 LiDAR okuma

TFMini Qwiic modülünden mesafe okumak için önce `0x01 0x02 0x07` baytları yazılır (okunacak register adresi ve veri uzunluğu), ardından **stop koşulu üretmeden** tekrarlanan başlangıç (repeated start) ile 7 bayt okunur:

| Bayt | İçerik |
|---|---|
| 0 | Ölçüm tamamlandı bayrağı (0x01 yeni ölçüm) |
| 1 | Kullanılmıyor |
| 2-3 | Mesafe (cm, düşük bayt önce) |
| 4-5 | Sinyal gücü |
| 6 | Mesafe modu |

HAL'in `HAL_I2C_Mem_Read` fonksiyonu yazma kısmında yalnızca adres gönderebildiği için bu protokole uymaz. Bu yüzden sıralı I2C fonksiyonları kullanılır: yazma `I2C_FIRST_FRAME` ile stop koşulu olmadan biter, okuma `I2C_LAST_FRAME` ile tekrarlanan başlangıçla başlar ve stop koşuluyla biter.

Ölçüm şu durumlarda geçersiz sayılır: bayrak 0x01 değilse, mesafe 0xFFFF ise, sinyal gücü 20'nin altındaysa veya mesafe 30-1200 cm aralığı dışındaysa. İletişim hatası veya 5 ms zaman aşımı olursa I2C birimi yeniden başlatılır ve hata sayacı artırılır.

### 8.8 UART

Alma ve gönderme kesme tabanlıdır ve halka tamponlar üzerinden çalışır. Alma kesmesi gelen her baytı tampona yazar, ana döngü tamponu boşaltıp satır ayrıştırıcıya verir. Gönderme tarafında `SeriPort_Yaz` mesajı tampona koyar ve beklemeden döner. Bu sayede telemetri gönderimi kontrol döngüsünü yavaşlatmaz.

HAL'de alma sırasında taşma hatası (overrun) oluşursa alma işlemi durdurulur. `HAL_UART_ErrorCallback` içinde alma yeniden başlatılır. Bu yapılmazsa tek bir taşma hatasından sonra STM32 komut almayı tamamen bırakır.

### 8.9 Ayarlanabilir parametreler

Bütün ayarlar `main.c` dosyasının `USER CODE BEGIN PD` bölümündedir.

| Sabit | Varsayılan | Açıklama |
|---|---|---|
| `TAKIP_KP`, `TAKIP_KI` | 0.6, 0.6 | Takip kontrolcüsü kazançları |
| `TAKIP_INTEGRAL_PENCERE` | 60 | Integralin biriktiği hata aralığı (piksel) |
| `OLU_BOLGE_PIKSEL` | 5 | Sıfır kabul edilen hata |
| `LAZER_HATA_ESIGI_PIKSEL` | 15 | Lazerin açılabileceği en büyük hata |
| `MAKS_IVME` | 4000 | Hız rampası (adım/s²) |
| `PAN_YON`, `TILT_YON` | 1, -1 | Eksen yönleri, motor ters dönüyorsa işareti değiştir |
| `PAN_MIN_ADIM` ... `TILT_MAX_ADIM` | ±750, -100/+200 | Yazılımsal eksen sınırları |
| `LIDAR_OFSET_MM` | 0 | LiDAR ile lazer kaynağı arasındaki mesafe farkı |
| `ACIL_AKTIF_SEVIYE` | `GPIO_PIN_SET` | Butonun basılı kabul edildiği seviye |

---

## 9. Doğrulama

**Yapılanlar:**

- Bütün kaynak dosyaları STMicroelectronics'in güncel STM32F4 HAL ve CMSIS başlık dosyalarına karşı GCC ile sözdizimi ve tip kontrolünden geçirildi. Proje dosyalarında hata veya uyarı çıkmadı. ARM derleyicisiyle tam derleme ve bağlama bu çalışmada yapılmadı, ilk derleme STM32CubeIDE'de yapılmalıdır.
- `test/birim_testleri.c` donanımdan bağımsız modülleri bilgisayarda test eder:
  - Komut ayrıştırıcı: geçerli komutlar, eksik ve fazla argüman, bozuk sayı, bilinmeyen komut, checksum doğru ve yanlış, tampon taşması ve sonrasında toparlanma, `$` ile yeniden senkronizasyon
  - Odak hesabı: rapordaki iki simülasyon noktası (4895 mm ve 6016 mm), sınır değerleri, servo darbe genişliği
  - PID: integral ve çıkış sınırları
  - Step motor: etkin değilken adım atmama, eksen sınırları, hız sınırı, 3 saniyede tam 999 adım, yarım adım dizisinde ardışık fazlarda yalnızca tek pinin değişmesi, hiçbir fazda bir köprünün iki girişinin aynı anda 1 olmaması
  - LiDAR veri çözücü: geçerli ölçüm, eski ölçüm bayrağı, zayıf sinyal, 0xFFFF ve kör bölge
- `test/takip_simulasyonu.c` gerçek `pid.c` ve `step_motor.c` dosyalarını kullanarak pan eksenini kapalı çevrimde simüle eder. Varsayımlar: 1080p kamera, 70 derece yatay görüş açısı (yarım adım başına yaklaşık 6 piksel), 30 fps, 100 ms kamera ve işleme gecikmesi.

| Senaryo | Sonuç |
|---|---|
| Sabit hedef, 150 yarım adımlık (yaklaşık 34 derece) ani sapma | 2 yarım adım aşım, 0.6 s içinde 15 piksel içine yerleşme |
| Saniyede 9 derece hızla hareket eden hedef | Kalıcı durumda 1 yarım adım (yaklaşık 6 piksel) takip hatası |

Simülasyonda ilk denenen kazançlarla (Kp = 1.0, Ki = 0.2, integral penceresi yok) sabit hedefte 57 yarım adım aşım oluştu. Integral penceresi ve ölü bölgede integrali koruma bu deneme sonucunda eklendi.

- `test/entegrasyon_testi.c` bütün `main.c` dosyasını değiştirmeden, sahte bir HAL katmanı üzerinde çalıştırır. Sahte HAL sanal bir saat tutar; TIM6 kesmesini her 100 mikrosaniyede, UART alma ve gönderme kesmelerini gerçek baud hızındaki zamanlamayla, acil durdurma kesmesini butonun basıldığı anda çağırır. Test kamerayı da modeller: motorların 100 ms önceki konumundan piksel hatası hesaplayıp 30 Hz ile `$HEDEF` gönderir, böylece takip döngüsü firmware ile birlikte kapalı çevrimde çalışır. 19.5 saniyelik senaryoda şunlar kontrol edilir:
  - Açılış mesajı, iki eksende hedefe yerleşme ve tilt yön işaretinin doğruluğu
  - `$ARM` gelmeden lazerin açılmaması, hedef merkezdeyken %80 güçle açılması, istekler kesilince 300 ms içinde kapanması, hedef merkezden kayınca kapanması
  - Acil durdurmada lazerin ve bobinlerin aynı anda kapanması, buton basılıyken `$RESET_OK`'un reddedilmesi, buton bırakılınca sistemin kendiliğinden açılmaması, reset sonrası `$ARM`'ın yeniden gerekmesi
  - Hedef kaybında motorların durması, 3 saniye sonra başlangıç konumuna dönüş
  - Sabit ve LiDAR'a bağlı otomatik odakta servo darbesinin hesapla birebir tutması
  - I2C hatası sırasında LiDAR'ın geçersiz sayılması ve hata bitince toparlanma
  - Bozuk, eksik, checksum'ı yanlış ve tampon taşıran mesajların reddedilmesi, UART taşma hatasından sonra alımın yeniden başlaması
  - Yazılımsal eksen sınırları ve 10 Hz telemetri
  - Senaryo boyunca her TIM6 kesmesinde motor pinleri okunur. Bobin dizisinde hiçbir atlama olmadığı, pinlerden sayılan adımların yazılımdaki konumla eşleştiği ve lazerin hiçbir anda güvenlik koşullarını 200 mikrosaniyeden uzun süre ihlal etmediği doğrulanır.
  - Ayrı bir senaryoda kart buton basılıyken açılır ve sistemin doğrudan acil modda başladığı kontrol edilir.

  Entegrasyon testi AddressSanitizer ve UndefinedBehaviorSanitizer ile derlenir, bellek veya tanımsız davranış hatası çıkmadı. Bu test sırasında bir hata bulundu ve düzeltildi: hedef merkezden aniden kaydığında lazer bir sonraki kontrol döngüsüne kadar, yani 10 ms'ye kadar açık kalabiliyordu. Artık lazer koşulları her komuttan hemen sonra yeniden değerlendiriliyor.

**Yapılmayanlar:** Bu sürüm gerçek motorlar, LiDAR ve lazer üzerinde çalıştırılmadı. Zamanlayıcı frekansları ve pin ayarları konfigürasyon üzerinden hesapla kontrol edildi, osiloskopla ölçülmedi.

---

## 10. Geriye Dönüp Bakınca

Bu projeyi bugün yeniden tasarlasam değiştireceğim noktalar:

- **Step motor sürücüsü:** DRV8833'ün önerilen motor besleme aralığı 2.7-10.8 V'tur ve akım sınırlaması için harici sense direnci gerekir. 17HS4401'in bobin direnci yaklaşık 1.5 ohm olduğundan, akım sınırlaması olmayan bir köprü ile 12 V beslemede bobin akımı sürücünün koruma sınırını aşar. Bugün STEP/DIR arayüzlü, akım ayarlı ve mikro adım destekli bir sürücü (TMC2209 veya A4988) seçerdim. Bu, hem motorların ısınmasını hem de sürücünün aşırı akım korumasına girmesini önler.
- **Referans konumu:** Sistemde uç sınır anahtarı yok. Yazılım açılış konumunu sıfır kabul eder. Acil durumda bobinler boşa alındığı için tilt ekseni yer çekimiyle konum kaybedebilir. Her eksene bir sınır anahtarı ekleyip açılışta referans alma (homing) yapardım.
- **Donanımsal kilit:** Lazer güvenliği şu an tamamen yazılıma dayanıyor. Acil durdurma butonunun ikinci kontağını lazer ve motor beslemesini doğrudan kesen bir röle veya kontaktöre bağlardım. Yazılım ikinci katman olarak kalırdı.
- **Hata güvenli buton bağlantısı:** Buton basıldığında pini 1 yapan bağlantıda kablo koparsa acil durum algılanmaz. Normalde kapalı (NC) kontak ve pull-up ile bağlantı yapıp `ACIL_AKTIF_SEVIYE` değerini `GPIO_PIN_RESET` yapardım. Bu durumda kablo kopması da acil durum olarak algılanır.
- **Bağımsız gözetleyici:** Yazılım kilitlenirse lazerin son durumunda kalmaması için IWDG (bağımsız watchdog) eklerdim.
