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

## Çalınan Şafak

Başlangıçta hikâyeyi ve kontrol rehberini okuyup Enter ile haritaya geç. WASD, yön tuşları veya fare ile Şafak Vadisi'ni gez. Üç sandığın her birinde 12 altın var. Orman ve geçit kapılarından istediğine yaklaş, Enter ile gir. Savaşlar ayrı arenalarda gerçekleşir. İki mührü toplayınca Kül Kalesi açılır.

Okçu için farenin sol tuşunu basılı tut, çizgiyi hedefe yöneltip bırak. Klavye saldırıları da imleci kullanır. Ok yağmuru imlecin yatay konumuna düşer. Karakterlerin kısa savaş sesleri sentezlenmiştir.

## Oynanış

Başlangıç ekranında A/D ile kahramanı, R ile zorluğu, T ile dili, C ile tuş düzenini seç. Fareyle satırlardaki oklara da tıklayabilirsin. Türkçe, İngilizce ve Almanca arasında oyun sırasında T ile geçebilirsin. Kolay, Normal, Zor ve Kâbus seviyelerinde canavarların canı, hasarı ve saldırı hızı değişir.

| Eylem | Modern | Klasik |
| --- | --- | --- |
| Hızlı saldırı | J | Q |
| Ağır saldırı | L | W |
| Savunma | F | E |
| Özel saldırı (60 enerji) | K | R |
| İksir | Q | H |

A/D veya yön tuşlarıyla ilerle. Boşluk ile zıpla, S ile platformdan aşağı in, Shift ile atıl. Tam isabetten önce savunma yaparsan hasarı önleyip enerji kazanırsın. Savunmayı sürdürmek enerji harcar. Ateş Şövalyesi alan hasarı verir. Okçu ağır saldırıda ok yağdırır, özel atışı düşmanı bağlar. Keşiş sersemletir, Kılıç Ustası seri vurur. Su iyileşir, Rüzgâr geçici dokunulmazlık kazanır.

Enter ile başla veya devam et. Esc ile duraklat. Duraklatma ekranında B ana menüye döner ve koşuyu sıfırlar. M sesi açar veya kapatır. Markette 1, 2 ve 3 ile alışveriş yap.

İlk iki bölümün ardından market açılır. Kılıç her seviyede 6 saldırı verir, zırh her darbeyi 4 azaltır. En fazla 5 iksir taşıyabilirsin. Yeni bölüme tam canla başlarsın. Kaybedince o bölümün başındaki altın ve iksir miktarına dönersin. İlerleme oyun kapatılınca sıfırlanır.

## Görseller ve ses

Temel canavarlar, yedek şövalye ve manzaralar `Art.hpp` içinde tanımlandı. Ses efektleri çalışma anında üretilir. [Pixelify Sans](https://github.com/google/fonts/tree/main/ofl/pixelifysans) yazı tipi SIL Open Font License 1.1 ile dağıtılır. Lisans [OFL.txt](OFL.txt) dosyasındadır.

Eski oyundan `bin/image` altındaki Fire Knight, Leaf Archer, Ground Monk, BladeKeeper, Water ve Wind klasörleri ile `bin/music/moonlight.ogg` yerelde varsa demo bunları otomatik kullanır. Bu isteğe bağlı dosyalar GitHub'a eklenmedi. Kaynakları [Chierit](https://chierit.itch.io/) ve [Ansimuz](https://ansimuz.itch.io/action-music-pack-1). Temiz kurulumda çizimle oluşturulan şövalye ve ses efektleri kullanılır.


### Bölge muhafızları

[Chierit](https://chierit.itch.io/) tarafından hazırlanan [Demon Slime](https://chierit.itch.io/boss-demon-slime) ve [Frost Guardian](https://chierit.itch.io/boss-frost-guardian) ücretsiz animasyonları [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) lisanslıdır. demo/guardians içindeki kareler eski oyun arşivinden alınmış, adlandırılmış ve oyun içinde ölçeklenip yansıtılmıştır. Bu görsellerin lisansı koddan ayrıdır.
