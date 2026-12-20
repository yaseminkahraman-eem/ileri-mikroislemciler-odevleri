# İleri Mikroişlemciler Dersi Ödevleri (Tiva C TM4C123G)

Bu depo, İleri Mikroişlemciler dersi kapsamında **Tiva C Series TM4C123G LaunchPad** ve **Code Composer Studio (TivaWare)** kullanılarak geliştirilen uygulama ödevlerini, **SharpDevelop (C#)** bilgisayar arayüzünü ve çalışma görüntülerini içermektedir.

---

## 1. Ödev 1: 16x2 LCD Sürme (4-Bit Mod)
* **Klasör:** [`1_LCD_Surme`](1_LCD_Surme/)
* **Açıklama:** HD44780 uyumlu 16x2 LCD'nin hazır kütüphane olmadan 4-bit modda sürülmesi; 1. satırda ad soyad, 2. satırda öğrenci numarası gösterimi ve ardından kayan yazı uygulaması.
* **Çalışma Görüntüsü:**

<img width="640" height="361" alt="odev1" src="https://github.com/user-attachments/assets/8343ab6b-9485-4a25-a94d-42922944d1e8" />

---

## 2. Ödev 2: İki Butonla Kırmızı LED Süresi Ayarlama
* **Klasör:** [`2_Buton_LED`](2_Buton_LED/)
* **Açıklama:** PF0 kilidi açılarak SW1/SW2 butonları ile kırmızı LED yanıp sönme süresinin (100 ms – 2000 ms arası, 100 ms adımlarla) ark (bounce) önlenerek ayarlanması.
* **Çalışma Görüntüsü:**

<img width="640" height="361" alt="odev2" src="https://github.com/user-attachments/assets/a83a2996-96d2-481a-a01a-714a8fbf492b" />

---

## 3. Ödev 3 (Bonus): LCD ve Buton-LED Birleşimi
* **Klasör:** [`3_LCD_LED`](3_LCD_LED/)
* **Açıklama:** 1. satırda anlık LED süresi (`SURE: xxxx ms`) güncellenirken 2. satırda kayan yazı gösterimi.
* **Çalışma Görüntüsü:**
  
<img width="640" height="361" alt="odev3" src="https://github.com/user-attachments/assets/344b4a90-0d7f-476b-86a3-76a3322c4e58" />

---

## 4. Timer Ödevi
* **Klasör:** [`TIMER`](TIMER/)
* **Açıklama:** Timer0 modülü ile 1 saniyelik kesme (interrupt) kullanılarak saat/zamanlama uygulaması.
* **Çalışma Görüntüsü:**

<img width="640" height="361" alt="odev_TIMER" src="https://github.com/user-attachments/assets/6ee1f8a0-65af-4192-babf-ed5802c9177c" />
---

## 5. UART Ödevi (PC - Tiva C Seri Haberleşme)
* **Tiva C Kodu:** [`UART`](UART/)
* **PC Arayüzü (C#):** [`PC_Arayuz_SharpDevelop`](PC_Arayuz_SharpDevelop/)
* **Açıklama:** Tiva C (UART0, 9600 Baud) ile bilgisayar arasında metin ve saat (`#HH:MM:SS`) gönderip alma uygulaması.
* **Çalışma Görüntüsü:**

<img width="640" height="361" alt="odev_UART" src="https://github.com/user-attachments/assets/1370f49b-9cc6-4beb-b5cf-c45e931ec53f" />

---

## 6. ADC Ödevi (Potansiyometre Okuma & Seri Port Gönderimi)
* **Tiva C Kodu:** [`ADC`](ADC/)
* **PC Arayüzü (C#):** [`PC_Arayuz_SharpDevelop`](PC_Arayuz_SharpDevelop/)
* **Açıklama:** PE3 (AIN0) üzerinden 12-bit ADC (0–4095) değerinin okunup LCD sağ alt köşesinde 4 haneli olarak gösterilmesi ve UART üzerinden SharpDevelop arayüzüne anlık aktarılması.
* **Çalışma Görüntüsü:**

<img width="640" height="361" alt="odev_ADC" src="https://github.com/user-attachments/assets/06f22092-ab08-4844-a055-df7502a42e59" />
