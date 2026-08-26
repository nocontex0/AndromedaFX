# AndromedaFX

Client-side asset overrides and texture-memory management for FiveM.

<p align="center">
  <a href="#english">English</a> · <a href="#turkce">Türkçe</a>
</p>

---

<a id="english"></a>

## English

AndromedaFX is a client-side FiveM plugin for replacing supported character models and textures without editing GTA V archives. It can also reload local changes while the game is running, adjust tattoo placement from `overlays.xml`, and manage the game's texture-memory limit.

The result is local to your game. Other players continue to see the assets provided by the server. AndromedaFX does not upload your override files or send them to the server.

> AndromedaFX is an early release. FiveM or GTA V updates may change internal signatures and require a new plugin build. Keep a copy of your override files and check `AndromedaFX.log` when something does not load.

### Requirements

- Windows 10 or newer
- FiveM on a server that permits client plugins
- A supported GTA V game build stamped into the plugin

### Pure mode and server compatibility

FiveM servers decide whether client modifications and plugins are allowed. AndromedaFX does not bypass or weaken these restrictions.

| Server configuration | Expected behavior |
| --- | --- |
| Pure mode disabled | FiveM can load AndromedaFX if the server permits client plugins. |
| `sv_pureLevel 1` | Modified client files are restricted except for audio and recognized graphics modifications. The ASI may load, but individual modifications are not guaranteed to be accepted. |
| `sv_pureLevel 2` | All modified client files are blocked and FiveM skips third-party ASI loading. AndromedaFX does not run. |

A restart may be required when moving between servers with different pure-mode settings. If a server does not permit plugins, remove `AndromedaFX.asi` from the `plugins` folder before joining. `_OFF` disables AndromedaFX features but does not remove the ASI file itself.

See the official [FiveM client plugin documentation](https://docs.fivem.net/docs/client-manual/) and [`sv_pureLevel` reference](https://docs.fivem.net/docs/server-manual/server-commands/#sv_purelevel).

### Installation

1. Download `AndromedaFX.asi` from the repository's Releases page.
2. Press `Win + R` and open:

   ```text
   %LOCALAPPDATA%\FiveM\FiveM.app\plugins
   ```

3. Copy `AndromedaFX.asi` into the `plugins` folder.
4. Start FiveM once. AndromedaFX creates `andromeda_overrides` automatically.
5. Close the game, place your files into that folder, and start FiveM again.

The examples use `clothes` and `tattoos` to keep files organized. These names are optional: you may use different subfolder names or no category folder at all.

```text
FiveM.app/
└── plugins/
    ├── AndromedaFX.asi
    ├── AndromedaFX.log
    └── andromeda_overrides/
        ├── clothes/
        │   ├── mp_m_freemode_01/
        │   │   ├── teef_004_u.ydd
        │   │   └── teef_diff_004_a_uni.ytd
        │   └── mp_f_freemode_01/
        │       └── lowr_000_r.ydd
        └── tattoos/
            ├── mp_gr_tat_027_m.ytd
            └── overlays.xml
```

Subfolders are optional. The same files can also use the flat layout:

```text
andromeda_overrides/
├── mp_m_freemode_01/
│   ├── teef_004_u.ydd
│   └── teef_diff_004_a_uni.ytd
├── mp_gr_tat_027_m.ytd
└── overlays.xml
```

### Clothing and character assets

Place clothing files inside a folder whose name exactly matches the original freemode collection. That collection may be at the root or inside any number of folders with any names:

```text
andromeda_overrides/clothes/
├── mp_m_freemode_01/
│   ├── teef_004_u.ydd
│   └── teef_diff_004_a_uni.ytd
└── mp_f_freemode_01_mp_f_gunrunning_01/
    └── lowr_003_r.ydd
```

- `.ydd` contains model data.
- `.ytd` contains texture dictionaries.
- Collection and file names are matched exactly, ignoring letter case.
- Only `mp_m_freemode_01...` and `mp_f_freemode_01...` collections are accepted.
- Story characters, animals, vehicles, maps, and unrelated asset groups are intentionally rejected.

### Tattoos, skin, and standalone textures

A standalone `.ytd` can be placed directly in `andromeda_overrides` or in a subfolder with any name:

```text
andromeda_overrides/tattoos/
├── mp_gr_tat_027_m.ytd
└── mp_fm_skin_m_up_whi.ytd
```

The subfolder name is ignored and the `.ytd` file name becomes the streaming key. A standalone `.ydd` still requires a freemode collection folder because its collection is part of the key.

### Tattoo position and scale

AndromedaFX finds `.xml` files recursively anywhere under `andromeda_overrides`. The files must use the GTA V `overlays.xml` structure. You can edit values such as:

- `uvPos` for position
- `scale` for width and height
- `rotation` for angle

Put the edited XML next to the root `.ytd` files. The plugin verifies the preset names and unchanged values against the running game before writing anything. At least three presets are required, and at least 70% of the file must match the game's current data. If verification fails, no placement values are changed.

Do not use `shop_tattoo.meta` for visual placement. Metadata files are ignored because they do not control the rendered position or texture.

Use the searchable [overlay catalog](docs/overlay-catalog.tsv) to find a preset's texture dictionary, source XML and original placement values.

### Live reload

AndromedaFX watches `andromeda_overrides` while FiveM is running.

- Saving an edited XML reapplies verified placement values.
- Replacing an active `.ytd` or `.ydd` refreshes its streaming entry. Re-equip the clothing or tattoo if the old version is still visible.
- A new unused asset name can be registered during the session.
- An asset name already claimed by the game or server may require a restart before AndromedaFX can take ownership of it.

If the game closes unexpectedly during a live operation, the affected entries are written to `_quarantine.txt`. They are skipped on the next launch. Replace or fix the bad file, then delete `_quarantine.txt` to try again.

### Texture budget

AndromedaFX checks the active GPU and the video-memory budget reported by Windows. If the game has room available, it raises and maintains the texture budget automatically.

To choose a manual limit, create `andromeda_overrides/_budget.txt` and enter a value from `1` to `48`, in GiB:

```text
8
```

Use `0` to disable texture-budget changes. Delete `_budget.txt` to return to automatic selection. Restart FiveM after changing this file.

Files whose model or texture segment exceeds 32 MiB are rejected as a crash precaution. Assets using 8 MiB or more are listed as heavy in the log so they can be resized or compressed.

### Control files

| File | Purpose |
| --- | --- |
| `_OFF` | Disables AndromedaFX after the next restart without removing the ASI. |
| `_budget.txt` | Sets a manual texture budget in GiB; `0` disables budget changes. |
| `_NO_UPDATE_CHECK` | Disables the GitHub release check. |
| `_quarantine.txt` | Lists files held back after an interrupted live operation. |

All control files belong inside `andromeda_overrides`.

### Updates and privacy

When a GitHub repository is configured in the source, AndromedaFX makes one HTTPS request at startup to read the latest release tag. If a newer version exists, it asks whether the Releases page should be opened. The check sends no game data, hardware details, file names, or override contents. It fails silently when the network is unavailable.

Create `_NO_UPDATE_CHECK` to disable this request. Creating `_OFF` also disables it.

### Logs

The current session is written to:

```text
FiveM.app\plugins\AndromedaFX.log
```

The previous session is kept as `AndromedaFX.log.old`. Log channels separate startup, streaming, reload, placement, texture-budget, update, and safety messages. The source language is selected at compile time in `AndromedaFX/src/includes/settings.h`:

```cpp
#define LANGUAGE EN
```

Use `TR` for Turkish logs and dialogs, or `EN` for English.

For a separate live debug console, change the following setting and rebuild:

```cpp
#define CONSOLE_ENABLED 1
```

Use `0` for normal releases and `1` while debugging. With `1`, AndromedaFX asks whether the debug console should be opened after the plugin loads successfully. Choose **Yes** to open it or **No** to continue with file logging only. No prompt is shown when the setting is `0`.

Detailed trace lines are disabled in release builds to avoid unnecessary background disk writes. Set `TRACE_LOGGING_ENABLED` to `1` only when diagnosing streaming or placement behavior.

### Documentation

- [Documentation index](docs/README.md)
- [Overlay catalog](docs/overlay-catalog.tsv)
- [Client-side DLC package guide](docs/client-dlc-packages.md)

The client-side DLC guide documents FiveM's separate `mods` package system. It is not required for normal AndromedaFX overrides.

### Building

AndromedaFX is developed with Visual Studio 2026 and the **Desktop development with C++** workload. The project also remains compatible with Visual Studio 2022 or Build Tools 2022 when a C++20-capable MSVC toolchain is installed.

From the repository root, run:

```bat
cd AndromedaFX
build.bat
```

Output files are placed at:

```text
AndromedaFX/build/AndromedaFX.asi
AndromedaFX/build/intermediates/
```

Before publishing a release, update `PROJECT_VERSION` and `PROJECT_VERSION_NUMBER` in `AndromedaFX/src/includes/settings.h`. Supported FiveM builds are listed in `AndromedaFX/FiveM.Builds.rc2`. A new GTA V build usually requires another `FX_ASI_BUILD` entry and may also require signature updates.

### Current limitations

- Client-side only; it does not change what other players see.
- It cannot run on servers that block client plugins.
- Exact collection and asset names are required.
- Existing on-screen assets may need to be removed and equipped again after a live change.
- Large game updates can invalidate signatures until AndromedaFX is rebuilt.
- The update popup remains disabled until the GitHub owner and repository are configured in `settings.h`.

<p align="right"><a href="#andromedafx">Back to language selection</a></p>

---

<a id="turkce"></a>

## Türkçe

AndromedaFX, GTA V arşivlerini değiştirmeden desteklenen karakter modellerini ve dokularını değiştiren istemci taraflı bir FiveM eklentisidir. Oyun çalışırken yerel dosyaları yenileyebilir, `overlays.xml` üzerinden dövme yerleşimini düzenleyebilir ve oyunun doku belleği sınırını yönetebilir.

Yapılan değişiklikler yalnızca senin oyununda görünür. Diğer oyuncular sunucunun gönderdiği dosyaları görmeye devam eder. AndromedaFX override dosyalarını sunucuya yüklemez veya göndermez.

> AndromedaFX erken aşamadaki bir sürümdür. FiveM veya GTA V güncellemeleri dahili signature değerlerini değiştirebilir ve yeni bir build gerektirebilir. Override dosyalarının bir kopyasını sakla ve bir dosya yüklenmediğinde `AndromedaFX.log` dosyasını kontrol et.

### Gereksinimler

- Windows 10 veya daha yeni bir sürüm
- İstemci eklentilerine izin veren bir FiveM sunucusu
- Eklentiye eklenmiş desteklenen bir GTA V oyun build'i

### Pure mode ve sunucu uyumluluğu

İstemci değişikliklerine ve eklentilere izin verilip verilmeyeceğine FiveM sunucusu karar verir. AndromedaFX bu kısıtlamaları aşmaz veya zayıflatmaz.

| Sunucu ayarı | Beklenen davranış |
| --- | --- |
| Pure mode kapalı | Sunucu istemci eklentilerine izin veriyorsa FiveM, AndromedaFX'i yükleyebilir. |
| `sv_pureLevel 1` | Ses ve tanınan grafik modları dışındaki değiştirilmiş istemci dosyaları kısıtlanır. ASI yüklenebilse bile her değişikliğin kabul edileceği garanti edilmez. |
| `sv_pureLevel 2` | Bütün değiştirilmiş istemci dosyaları engellenir ve FiveM üçüncü taraf ASI yüklemesini atlar. AndromedaFX çalışmaz. |

Farklı pure-mode ayarlarına sahip sunucular arasında geçiş yapılırken yeniden başlatma gerekebilir. Sunucu eklentilere izin vermiyorsa bağlanmadan önce `AndromedaFX.asi` dosyasını `plugins` klasöründen kaldır. `_OFF`, AndromedaFX özelliklerini kapatır ancak ASI dosyasını kaldırmaz.

Resmî [FiveM istemci eklentisi dokümantasyonuna](https://docs.fivem.net/docs/client-manual/) ve [`sv_pureLevel` açıklamasına](https://docs.fivem.net/docs/server-manual/server-commands/#sv_purelevel) bakabilirsin.

### Kurulum

1. Repository'nin Releases sayfasından `AndromedaFX.asi` dosyasını indir.
2. `Win + R` tuşlarına bas ve şu yolu aç:

   ```text
   %LOCALAPPDATA%\FiveM\FiveM.app\plugins
   ```

3. `AndromedaFX.asi` dosyasını `plugins` klasörüne kopyala.
4. FiveM'i bir kez başlat. AndromedaFX, `andromeda_overrides` klasörünü otomatik oluşturur.
5. Oyunu kapat, kullanacağın dosyaları bu klasöre yerleştir ve FiveM'i tekrar başlat.

Örneklerde dosyaları düzenli tutmak için `clothes` ve `tattoos` adları kullanılır. Bu adlar zorunlu değildir; farklı alt klasör adları kullanılabilir veya kategori klasörü hiç açılmayabilir.

```text
FiveM.app/
└── plugins/
    ├── AndromedaFX.asi
    ├── AndromedaFX.log
    └── andromeda_overrides/
        ├── clothes/
        │   ├── mp_m_freemode_01/
        │   │   ├── teef_004_u.ydd
        │   │   └── teef_diff_004_a_uni.ytd
        │   └── mp_f_freemode_01/
        │       └── lowr_000_r.ydd
        └── tattoos/
            ├── mp_gr_tat_027_m.ytd
            └── overlays.xml
```

Alt klasörler zorunlu değildir. Aynı dosyalar düz düzende de kullanılabilir:

```text
andromeda_overrides/
├── mp_m_freemode_01/
│   ├── teef_004_u.ydd
│   └── teef_diff_004_a_uni.ytd
├── mp_gr_tat_027_m.ytd
└── overlays.xml
```

### Kıyafet ve karakter dosyaları

Kıyafet dosyalarını özgün freemode koleksiyonuyla tamamen aynı adı taşıyan klasörün içine yerleştir. Bu koleksiyon kökte veya ismi istenildiği gibi belirlenen başka klasörlerin altında bulunabilir:

```text
andromeda_overrides/clothes/
├── mp_m_freemode_01/
│   ├── teef_004_u.ydd
│   └── teef_diff_004_a_uni.ytd
└── mp_f_freemode_01_mp_f_gunrunning_01/
    └── lowr_003_r.ydd
```

- `.ydd` model verisini içerir.
- `.ytd` texture dictionary dosyasıdır.
- Koleksiyon ve dosya adları büyük/küçük harf farkı dışında tam olarak eşleşmelidir.
- Yalnızca `mp_m_freemode_01...` ve `mp_f_freemode_01...` koleksiyonları kabul edilir.
- Hikâye karakterleri, hayvanlar, araçlar, haritalar ve ilgisiz asset grupları güvenlik amacıyla reddedilir.

### Dövme, cilt ve bağımsız dokular

Bağımsız bir `.ytd` dosyası doğrudan `andromeda_overrides` içine veya istenilen isimde bir alt klasöre yerleştirilebilir:

```text
andromeda_overrides/tattoos/
├── mp_gr_tat_027_m.ytd
└── mp_fm_skin_m_up_whi.ytd
```

Alt klasör adı yok sayılır ve `.ytd` dosyasının adı streaming anahtarı olarak kullanılır. Bağımsız bir `.ydd` dosyası için koleksiyon anahtarın parçası olduğu için freemode koleksiyon klasörü yine gereklidir.

### Dövme konumu ve boyutu

AndromedaFX, `andromeda_overrides` altındaki `.xml` dosyalarını bütün alt klasörleri tarayarak bulur. Dosyalar GTA V `overlays.xml` yapısında olmalıdır. Şu değerler düzenlenebilir:

- Konum için `uvPos`
- Genişlik ve yükseklik için `scale`
- Açı için `rotation`

Düzenlenen XML dosyasını kökteki `.ytd` dosyalarının yanına koy. Eklenti herhangi bir değer yazmadan önce preset adlarını ve değiştirilmemiş değerleri çalışan oyunla karşılaştırır. En az üç preset bulunmalı ve dosyanın en az %70'i oyundaki güncel verilerle eşleşmelidir. Doğrulama başarısız olursa hiçbir yerleşim değeri değiştirilmez.

Görsel yerleşim için `shop_tattoo.meta` kullanma. Metadata dosyaları görüntülenen konumu veya dokuyu belirlemediği için işleme alınmaz.

Bir preset'in texture dictionary, kaynak XML ve özgün yerleşim değerlerini bulmak için aranabilir [overlay kataloğunu](docs/overlay-catalog.tsv) kullan.

### Canlı yenileme

AndromedaFX, FiveM açıkken `andromeda_overrides` klasörünü izler.

- Düzenlenen XML kaydedildiğinde doğrulanmış yerleşim değerleri yeniden uygulanır.
- Kullanımdaki bir `.ytd` veya `.ydd` değiştirildiğinde streaming kaydı yenilenir. Eski sürüm görünmeye devam ederse kıyafeti veya dövmeyi çıkarıp tekrar uygula.
- Daha önce kullanılmayan yeni bir asset adı oyun sırasında kaydedilebilir.
- Oyun veya sunucu tarafından önceden alınmış bir asset adı, AndromedaFX tarafından devralınmadan önce yeniden başlatma gerektirebilir.

Canlı bir işlem sırasında oyun beklenmedik şekilde kapanırsa ilgili kayıtlar `_quarantine.txt` içine yazılır. Bir sonraki açılışta bu dosyalar yüklenmez. Sorunlu dosyayı düzelt veya değiştir, ardından yeniden denemek için `_quarantine.txt` dosyasını sil.

### Texture budget

AndromedaFX aktif ekran kartını ve Windows'un bildirdiği video belleği bütçesini kontrol eder. Oyunda kullanılabilir alan varsa texture budget değerini otomatik olarak yükseltir ve korur.

Elle bir limit belirlemek için `andromeda_overrides/_budget.txt` dosyasını oluştur ve GiB cinsinden `1` ile `48` arasında bir değer yaz:

```text
8
```

Texture budget değişikliklerini kapatmak için `0` kullan. Otomatik seçime dönmek için `_budget.txt` dosyasını sil. Bu dosyayı değiştirdikten sonra FiveM'i yeniden başlat.

Model veya doku segmenti 32 MiB sınırını aşan dosyalar çökme önlemi olarak reddedilir. 8 MiB veya daha fazla bellek kullanan dosyalar, küçültilebilmeleri veya sıkıştırılabilmeleri için logda ağır dosya olarak gösterilir.

### Kontrol dosyaları

| Dosya | Görevi |
| --- | --- |
| `_OFF` | ASI dosyasını silmeden AndromedaFX'i bir sonraki açılışta kapatır. |
| `_budget.txt` | GiB cinsinden elle texture budget belirler; `0` budget değişikliklerini kapatır. |
| `_NO_UPDATE_CHECK` | GitHub sürüm kontrolünü kapatır. |
| `_quarantine.txt` | Yarım kalan canlı işlemden sonra beklemeye alınan dosyaları listeler. |

Bütün kontrol dosyaları `andromeda_overrides` içinde bulunmalıdır.

### Güncellemeler ve gizlilik

Kaynak kodda bir GitHub repository'si ayarlandığında AndromedaFX, açılışta en yeni release etiketini okumak için tek bir HTTPS isteği yapar. Daha yeni sürüm varsa Releases sayfasının açılmasını isteyip istemediğini sorar. Bu kontrol oyun verisi, donanım bilgisi, dosya adı veya override içeriği göndermez. İnternet bağlantısı yoksa sessizce kapanır.

Bu isteği kapatmak için `_NO_UPDATE_CHECK` oluştur. `_OFF` dosyası da güncelleme kontrolünü kapatır.

### Loglar ve dil seçimi

Güncel oturum şu dosyaya yazılır:

```text
FiveM.app\plugins\AndromedaFX.log
```

Önceki oturum `AndromedaFX.log.old` olarak saklanır. Log kanalları başlangıç, streaming, canlı yenileme, yerleşim, texture budget, güncelleme ve güvenlik mesajlarını ayırır. Kaynak dili derleme öncesinde `AndromedaFX/src/includes/settings.h` içinden seçilir:

```cpp
#define LANGUAGE TR
```

Türkçe log ve pencereler için `TR`, İngilizce için `EN` kullan.

Ayrı bir canlı debug konsolu açmak için aşağıdaki ayarı değiştirip yeniden build al:

```cpp
#define CONSOLE_ENABLED 1
```

Normal release için `0`, debug sırasında `1` kullan. Değer `1` olduğunda AndromedaFX, eklenti başarıyla yüklendikten sonra debug konsolunun açılıp açılmayacağını sorar. Açmak için **Evet**, yalnızca dosya loguyla devam etmek için **Hayır** seçilir. Ayar `0` olduğunda pencere gösterilmez.

Gereksiz arka plan disk yazımını önlemek için ayrıntılı TRACE satırları release build'lerinde kapalıdır. Streaming veya yerleşim davranışını incelerken `TRACE_LOGGING_ENABLED` değerini geçici olarak `1` yapabilirsin.

### Dokümantasyon

- [Dokümantasyon indeksi](docs/README.md)
- [Overlay kataloğu](docs/overlay-catalog.tsv)
- [İstemci taraflı DLC paket rehberi](docs/client-dlc-packages.md)

İstemci taraflı DLC rehberi, FiveM'in ayrı `mods` paket sistemini anlatır. Normal AndromedaFX override kullanımı için gerekli değildir.

### Build alma

AndromedaFX, Visual Studio 2026 ve **Desktop development with C++** bileşeniyle geliştirilmektedir. Proje, C++20 destekli MSVC toolchain kurulu olduğu sürece Visual Studio 2022 veya Build Tools 2022 ile de derlenebilir.

Repository kökünden şunları çalıştır:

```bat
cd AndromedaFX
build.bat
```

Çıktılar şu konumlara yazılır:

```text
AndromedaFX/build/AndromedaFX.asi
AndromedaFX/build/intermediates/
```

Release yayınlamadan önce `AndromedaFX/src/includes/settings.h` içindeki `PROJECT_VERSION` ve `PROJECT_VERSION_NUMBER` değerlerini güncelle. Desteklenen FiveM build'leri `AndromedaFX/FiveM.Builds.rc2` içinde listelenir. Yeni bir GTA V build'i genellikle yeni bir `FX_ASI_BUILD` satırı ister ve signature değerlerinin de güncellenmesini gerektirebilir.

### Mevcut sınırlamalar

- Yalnızca istemci tarafında çalışır; diğer oyuncuların gördüklerini değiştirmez.
- İstemci eklentilerini engelleyen sunucularda çalışamaz.
- Koleksiyon ve asset adlarının doğru olması gerekir.
- Ekranda açık olan bir asset, canlı değişiklikten sonra çıkarılıp tekrar takılmayı gerektirebilir.
- Büyük oyun güncellemeleri yeni AndromedaFX build'i çıkana kadar signature değerlerini geçersiz kılabilir.
- GitHub sahibi ve repository adı `settings.h` içinde ayarlanana kadar güncelleme penceresi devre dışıdır.

<p align="right"><a href="#andromedafx">Dil seçimine dön</a></p>
