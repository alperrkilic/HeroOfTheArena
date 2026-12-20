# Hero of the Arena

Windows x64 için gerçek zamanlı, tek oyunculu C++17 / SFML 2.5.1 demosu. Klasik oyunun `src` dizini değişmez.

![Ayışığı Ormanı’nda Ateş Şövalyesi ve İblis](../screenshots/campaign-forest.png)

[İngilizce rehber ve ekran görüntüleri](../README.md)

## Başlatma

Derlenmiş kopyada `bin/Hero of the Arena.exe` dosyasını aç ve Enter tuşuna bas. Arşiv kullanıyorsan önce tamamını çıkar. Yazı tipi için `demo` ve `bin` dizinleri yan yana kalmalı.

Kaynak koddan derlemek için [w64devkit x64](https://github.com/skeeto/w64devkit/releases/tag/v2.12.1) paketini aç. Depo kökünden PowerShell'de çalıştır. Derleyicinin yolunu kendi kurulumuna göre değiştir.

```powershell
.\demo\build.ps1 -Compiler 'C:\w64devkit\bin\g++.exe' -Test
& '.\bin\Hero of the Arena.exe'
```

Derleme betiği 64 bit MinGW gerektirir. SFML başlıkları, kitaplıkları ve DLL dosyaları depoda bulunur. `-Test` seçeneği savaş, alışveriş ve yeniden başlatma testlerini de çalıştırır.

## Çalınan Şafak

![Şafak Vadisi’nde sandık ödülü ve kilitli bölümler](../screenshots/campaign-route.png)

Başlangıçta hikâyeyi ve kontrol rehberini okuyup Enter ile haritaya geç. Ayışığı Ormanı, Kristal Geçidi ve Kül Kalesi sırayla açılır. Her bölümde 3 dalgayı temizle. İlk iki bölüm birer mühür verir. Haritada D veya sağ ok ile ilerle, A veya sol ok ile geri dön. Altın kapıya tıklayarak ya da Enter ile otomatik yürüyebilirsin. Kapıda tekrar Enter'a bas. Her bölümün yolundaki sandık ilk geçişte 12 altın verir. Bir koşuda sandıklardan toplam 36 altın kazanabilirsin.

Okçu için farenin sol tuşunu basılı tut, çizgiyi hedefe yöneltip bırak. Klavye saldırıları da imleci kullanır. Ok yağmuru imlecin yatay konumuna düşer. Giriş, bölüm hikâyeleri ve final tüm menü dillerinde İngilizce seslendirilir. Hikâyede N ile tekrar dinle. Saldırılarda kısa dövüş nidaları duyulur. İngilizce replikler yalnızca özel saldırılarda, en az 14 saniye arayla çalar. M tüm ekranlarda sesi açar veya kapatır.

## Oynanış

Başlangıç ekranında A/D ile kahramanı, R ile zorluğu, T ile menü dilini seç. Fareyle satırlardaki oklara da tıklayabilirsin. Türkçe, İngilizce ve Almanca arasında oyun sırasında T ile geçebilirsin. Kolay, Normal, Zor ve Kâbus seviyelerinde canavarların canı, hasarı ve saldırı hızı değişir.

| Eylem | Tuş |
| --- | --- |
| Hızlı saldırı | Q |
| Ağır saldırı | W |
| Savunma | E |
| Özel saldırı | R |
| İksir | H |

Kırmızı alanın dışına çık. KAÇ uyarısında yana hareket et, ZIPLA uyarısında yer dalgasının üzerinden atla. Uyarı çubuğu dolduğunda saldırı başlar.

A/D veya yön tuşlarıyla ilerle. Boşluk ile zıpla, S ile platformdan aşağı in, Shift ile atıl. Tam isabetten önce savunma yaparsan hasarı önleyip enerji kazanırsın. Savunmayı sürdürmek enerji harcar. Ateş Şövalyesi alan hasarı verir. Okçu ağır saldırıda ok yağdırır, özel atışı düşmanı bağlar. Keşiş sersemletir, Kılıç Ustası seri vurur. Su iyileşir, Rüzgâr geçici dokunulmazlık kazanır.

Enter ile başla veya devam et. Esc ile duraklat. Duraklatma ekranında B ana menüye döner ve koşuyu sıfırlar. Markette 1, 2 ve 3 ile alışveriş yap.

İlk iki bölümün ardından market açılır. Kılıç her seviyede 6 saldırı verir, zırh her darbeyi 4 azaltır. En fazla 5 iksir taşıyabilirsin. Yeni bölüme tam canla başlarsın. Kaybedince o bölümün başındaki altın ve iksir miktarına dönersin. İlerleme oyun kapatılınca sıfırlanır.

## Görseller ve ses

Temel canavarlar, yedek şövalye ve manzaralar `Art.hpp` içinde tanımlandı. Ses efektleri çalışma anında üretilir. [Pixelify Sans](https://github.com/google/fonts/tree/main/ofl/pixelifysans) yazı tipi SIL Open Font License 1.1 ile dağıtılır. Lisans [OFL.txt](OFL.txt) dosyasındadır.

Eski oyundan `bin/image` altındaki Fire Knight, Leaf Archer, Ground Monk, BladeKeeper, Water ve Wind klasörleri yerelde varsa demo bunları otomatik kullanır. Bu isteğe bağlı dosyalar GitHub'a eklenmedi. Kaynakları [Chierit](https://chierit.itch.io/). Temiz kurulumda çizimle oluşturulan şövalye ve ses efektleri kullanılır.


### Bölge muhafızları

[Chierit](https://chierit.itch.io/) tarafından hazırlanan [Demon Slime](https://chierit.itch.io/boss-demon-slime) ve [Frost Guardian](https://chierit.itch.io/boss-frost-guardian) ücretsiz animasyonları [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) lisanslıdır. demo/guardians içindeki kareler eski oyun arşivinden alınmış, adlandırılmış ve oyun içinde ölçeklenip yansıtılmıştır. Bu görsellerin lisansı koddan ayrıdır.

## Sesler

`demo/audio` klasöründe özgün savaş müziği (`dawn.ogg`), Kokoro ile yerel olarak sentezlenen İngilizce anlatım (`story*.ogg`) ve kahraman başına üç dövüş nidası ve iki İngilizce replik (`hero*.ogg`) bulunur. Bu klasörü oyunla birlikte sakla.

### Karakter sesleri

- [Super Dialogue Audio Pack](https://dillonbecker.itch.io/sdap) — Dillon Becker, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Ateş Şövalyesi Sean Lenhart, Yaprak Okçusu Karen Cenon, Toprak Keşişi Ian Lampert, Silah Ustası Alex Brodie, Su Meghan Christian.
- [RPG Voice Starter Pack](https://cicifyre.itch.io/rpg-voice-starter-pack) — Cici Fyre, [CC0](https://creativecommons.org/publicdomain/zero/1.0/). Rüzgâr için Type 3 kayıtları kullanıldı.

Kayıtların başındaki ve sonundaki sessizlikler kısaltıldı, ses düzeyleri dengelendi ve dosyalar 24 kHz mono OGG biçimine dönüştürüldü.
