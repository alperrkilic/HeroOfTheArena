# HOTA • Canavar Avı

Windows x64 için gerçek zamanlı, tek oyunculu C++17 / SFML 2.5.1 demosu. Klasik oyunun `src` dizini ve `bin/main.exe` dosyası değişmez.

## Başlatma

Derlenmiş kopyada `bin/CanavarAvi.exe` dosyasını aç ve Enter tuşuna bas. Arşiv kullanıyorsan önce tamamını çıkar. Yazı tipi için `demo` ve `bin` dizinleri yan yana kalmalı.

Kaynak koddan derlemek için [w64devkit x64](https://github.com/skeeto/w64devkit/releases/tag/v2.12.1) paketini aç. Depo kökünden PowerShell'de çalıştır. Derleyicinin yolunu kendi kurulumuna göre değiştir.

```powershell
.\demo\build.ps1 -Compiler 'C:\w64devkit\bin\g++.exe' -Test
.\bin\CanavarAvi.exe
```

Derleme betiği 64 bit MinGW gerektirir. SFML başlıkları, kitaplıkları ve DLL dosyaları depoda bulunur. `-Test` seçeneği savaş, alışveriş ve yeniden başlatma testlerini de çalıştırır.

## Oynanış

Ayışığı Ormanı, Kristal Geçidi ve Kül Kalesi'nde üçer dalga var. Son dalgada Köz kralının göktaşından kaç. Kırmızı çizgi düşmanın vuracağı alanı gösterir. Zamanında zıplayarak yer saldırılarından kaçabilir veya atılarak kısa süreli dokunulmazlık kazanabilirsin.

| Tuş | İşlev |
| --- | --- |
| A / D veya yön tuşları | Hareket ve yön değiştirme |
| Boşluk veya W | Zıpla |
| J | Kılıç saldırısı. Seri saldırı için basılı tut |
| K | 60 enerjiyle iki yöne alan saldırısı. Kılıçla her isabette 14 enerji kazanırsın |
| Shift | Atıl |
| Q | En fazla 40 can yenile |
| M | Sesi kapat veya aç |
| Esc | Duraklat veya devam et |
| 1 / 2 / 3 | Markette kılıç, zırh veya iksir satın al |
| Enter | Başla, sonraki bölüme geç veya yeniden dene |

İlk iki bölümün ardından market açılır. Kılıç her seviyede 6 saldırı verir, zırh her darbeyi 4 azaltır. En fazla 5 iksir taşıyabilirsin. Yeni bölüme tam canla başlarsın. Kaybedince o bölümün başındaki altın ve iksir miktarına dönersin. İlerleme oyun kapatılınca sıfırlanır.

## Görseller ve ses

Canavarlar, yedek şövalye ve manzaralar `Art.hpp` içinde tanımlandı. Ses efektleri çalışma anında üretilir. [Pixelify Sans](https://github.com/google/fonts/tree/main/ofl/pixelifysans) yazı tipi SIL Open Font License 1.1 ile dağıtılır. Lisans [OFL.txt](OFL.txt) dosyasındadır.

Eski oyundan `bin/image/Fire Knight` ve `bin/music/Battle Encounter.ogg` yerelde varsa demo bunları otomatik kullanır. Bu isteğe bağlı dosyalar GitHub'a eklenmedi. Kaynakları [Chierit](https://chierit.itch.io/) ve [Ansimuz](https://ansimuz.itch.io/action-music-pack-1). Temiz kurulumda çizimle oluşturulan şövalye ve ses efektleri kullanılır.

