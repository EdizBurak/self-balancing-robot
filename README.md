# Kendi Kendini Dengeleyen Robot

<img src="images/robot.webp" alt="Dengeleyen robotun görünümü" width="380">

Ters sarkaç prensibiyle iki tekerlek üzerinde dengede durmayı hedefleyen robot. Kırıkkale Üniversitesi Elektrik-Elektronik Mühendisliği bitirme projem olarak bir ekip arkadaşımla birlikte tasarlayıp ürettik.

Danışman: Dr. Öğr. Üyesi Ata Sevinç

## Özellikler

- **Açı ölçümü:** MPU6050 ivmeölçer ve jiroskop verisi, tamamlayıcı filtreyle birleştirilir (%98 jiroskop, %2 ivmeölçer)
- **Denge kontrolü:** PID (Kp = 25, Ki = 0,2, Kd = 1,5)
- **İntegral yığılması koruması:** İntegral terimi, motor çıkışı sınıra ulaştığında geri hesaplanır
- **Ölü bölge telafisi:** Motorların sürtünmeyi yenmesi için en az 50 PWM uygulanır
- **Düşme koruması:** Eğim 40 dereceyi geçince motorlar durur
- **Bluetooth kumanda:** HC-05 ile ileri, geri, sağa, sola ve dur

## Çalışma prensibi

```mermaid
flowchart LR
    A[MPU6050] --> B[Tamamlayıcı filtre]
    B --> C[PID]
    H[HC-05 komutu] --> C
    C --> D[L298N]
    D --> E[DC motorlar]
    E --> F[Robotun eğimi]
    F --> A
```

## Donanım

| Parça | Görev |
|---|---|
| Arduino Uno | Ana kontrolcü |
| MPU6050 | Açı ölçümü (I2C) |
| L298N | Motor sürücü |
| 2 adet 9V 250 RPM redüktörlü DC motor | Hareket |
| HC-05 | Bluetooth |
| 3S 18650 Li-ion batarya (11,1 V, 2500 mAh) | Güç |
| 3 katlı 5 mm MDF gövde | Şasi |

## Bağlantılar

| Modül | Arduino pini |
|---|---|
| HC-05 TX / RX | 2 / 3 |
| MPU6050 SDA / SCL | A4 / A5 |
| L298N ENA / ENB | 10 / 11 |
| L298N IN1, IN2, IN3, IN4 | 6, 7, 8, 9 |

## Kullanım

1. `denge_araci/denge_araci.ino` dosyasını Arduino IDE ile yükle.
2. Güç verdikten sonra robotu 3 saniye dik tut.
3. Telefondan bir Bluetooth seri terminal uygulamasıyla HC-05'e bağlan ve komut gönder:

| Komut | Hareket |
|---|---|
| `F` | İleri |
| `B` | Geri |
| `L` | Sola dön |
| `R` | Sağa dön |
| `S` | Dur |

## Sonuç ve geliştirme

Robot dışarıdan gelen etkilere karşı belirli bir kararlılık gösterdi, ancak klasik PID ile denge başarısı sınırlı kaldı. Daha iyi sonuç için planlanabilecekler:

- Seri port çıktısını azaltmak: 9600 baud hızında her döngüde yazdırmak döngüyü yavaşlatır.
- Döngüyü sabit süreli çalıştırmak.
- LQR gibi durum geri beslemeli ya da doğrusal olmayan kontrol yöntemlerini denemek.

## Geliştirici

**Ediz Burak Akıncı**, Elektrik-Elektronik Mühendisliği, Kırıkkale Üniversitesi

[LinkedIn](https://www.linkedin.com/in/edizburakakinci)
