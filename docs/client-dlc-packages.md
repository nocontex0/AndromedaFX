# Client-side DLC packages for FiveM

<p align="center"><a href="#english">English</a> · <a href="#turkce">Türkçe</a></p>

> This guide describes FiveM's `mods` package mechanism. It is useful for complete DLC archives but is separate from AndromedaFX's `.ytd`, `.ydd` and `overlays.xml` workflow.

---

<a id="english"></a>

## English

### When a DLC package is the better fit

AndromedaFX is intended for replacing existing freemode models, texture dictionaries and overlay placement. A client DLC is more suitable when the content includes its own `dlc.rpf`, setup files, audio configuration or several files that must mount together.

Both methods depend on the server allowing client modifications. Pure mode can block them.

### Package recipe

Create an unencrypted outer RPF with this layout:

```text
MyClientPack.rpf
├── assembly.xml
└── content/
    └── source-pack.rpf
```

Map the inner archive to a unique virtual DLC slot. The `<add>` entry must be directly below `<content>`:

```xml
<content>
  <add source="source-pack.rpf">update\x64\dlcpacks\andromeda_sample\dlc.rpf</add>
</content>
```

Copy the completed outer archive to:

```text
%LOCALAPPDATA%\FiveM\FiveM.app\mods\MyClientPack.rpf
```

This keeps the original GTA V installation untouched and requires no `dlclist.xml` edit.

### Top-level mapping versus archive insertion

| XML location | Behavior |
| --- | --- |
| Directly under `<content>` | Maps a file to a game-relative virtual path and can create a DLC slot. |
| Inside `<archive path="...">` | Adds a member to an already supported virtual archive target. |

An `<add>` nested under `<archive>` cannot create the required `update\x64\dlcpacks` path. Use the top-level form for pseudo-DLC packages.

### Multiple DLCs in one outer archive

Each source archive can have its own mapping, provided the slot names are unique:

```xml
<content>
  <add source="visuals.rpf">update\x64\dlcpacks\andromeda_visuals\dlc.rpf</add>
  <add source="audio.rpf">update\x64\dlcpacks\andromeda_audio\dlc.rpf</add>
</content>
```

If two mounted packs define the same asset, mount order decides which definition remains active.

### Common dead ends

- Editing the physical `dlclist.xml` is unnecessary and can conflict with game-file integrity checks.
- Copying files into GTA V's real `update\x64\dlcpacks` directory modifies the base installation; use FiveM's virtual package layer instead.
- Concatenating independent audio metadata files corrupts their internal name-table relationships.
- Registering the members of a complete DLC as unrelated loose ASI files does not reproduce the DLC setup and mounter sequence.

### Audio packs

Base audio containers are not ordinary loose-file replacements. A DLC wave pack can shadow a built-in container by using the same `AUDIO_WAVEPACK` folder name:

```text
dlc.rpf
├── setup2.xml
├── content.xml
└── x64/audio/sfx/
    ├── weapons_player/
    │   └── ... complete container ...
    └── resident/
        └── ... complete container ...
```

The replacement unit is the whole container, not one `.awc`. Include every bank expected from the container; otherwise unrelated sounds supplied by missing banks may disappear. Add-on and DLC vehicles are generally more reliable targets than vanilla vehicles because the base vehicle configuration can be resolved before the client pack mounts.

### Encryption rule

| Package location | Required outer RPF header |
| --- | --- |
| `FiveM.app\mods\*.rpf` | Unencrypted / `OPEN` |
| `FiveM.app\addons\*.rpf` | Encrypted |

The wrong header type can cause a package to be ignored without a useful error. Reopen the finished archive and verify member paths and sizes before testing.

### Verification checklist

1. Test the original `dlc.rpf` before wrapping it.
2. Create an unencrypted outer archive.
3. Put `assembly.xml` at its root and mapped archives under `content/`.
4. Use a top-level `<add>` and a unique slot for every DLC.
5. Confirm that the inner archive is still byte-for-byte complete.
6. Test from `FiveM.app\mods` on a server without pure-mode restrictions.

Some RPF libraries rescan a newly written nested archive and may throw while parsing an encrypted inner `dlc.rpf`, even after the output was written correctly. Inspect the completed file before assuming the write failed.

<p align="right"><a href="#client-side-dlc-packages-for-fivem">Back to language selection</a></p>

---

<a id="turkce"></a>

## Türkçe

### DLC paketinin daha uygun olduğu durumlar

AndromedaFX mevcut freemode modellerini, texture dictionary dosyalarını ve overlay yerleşimini değiştirmek içindir. İçerikte kendi `dlc.rpf`, setup dosyaları, ses yapılandırması veya birlikte bağlanması gereken çok sayıda dosya varsa istemci DLC paketi daha uygundur.

Her iki yöntem de sunucunun istemci modlarına izin vermesine bağlıdır. Pure mode bunları engelleyebilir.

### Paket tarifi

Şu yapıda şifrelenmemiş bir dış RPF oluştur:

```text
MyClientPack.rpf
├── assembly.xml
└── content/
    └── source-pack.rpf
```

İç arşivi benzersiz bir sanal DLC slotuna eşle. `<add>` satırı doğrudan `<content>` altında olmalıdır:

```xml
<content>
  <add source="source-pack.rpf">update\x64\dlcpacks\andromeda_sample\dlc.rpf</add>
</content>
```

Tamamlanan dış arşivi şuraya kopyala:

```text
%LOCALAPPDATA%\FiveM\FiveM.app\mods\MyClientPack.rpf
```

Bu yöntem özgün GTA V kurulumunu değiştirmez ve `dlclist.xml` düzenlemesi gerektirmez.

### Üst seviye eşleme ve arşive ekleme farkı

| XML konumu | Davranış |
| --- | --- |
| Doğrudan `<content>` altında | Dosyayı sanal oyun yoluna eşler ve DLC slotu oluşturabilir. |
| `<archive path="...">` içinde | Desteklenen ve zaten var olan sanal arşiv hedefinin içine üye ekler. |

`<archive>` altındaki bir `<add>` gerekli `update\x64\dlcpacks` yolunu oluşturamaz. İstemci DLC paketlerinde üst seviye biçimi kullan.

### Tek dış arşivde birden fazla DLC

Slot adları benzersiz olduğu sürece her kaynak arşiv ayrı eşlenebilir:

```xml
<content>
  <add source="visuals.rpf">update\x64\dlcpacks\andromeda_visuals\dlc.rpf</add>
  <add source="audio.rpf">update\x64\dlcpacks\andromeda_audio\dlc.rpf</add>
</content>
```

İki paket aynı asset'i tanımlarsa hangi tanımın etkin kalacağını mount sırası belirler.

### Sonuç vermeyen yaygın yöntemler

- Fiziksel `dlclist.xml` dosyasını düzenlemek gereksizdir ve oyun dosyası bütünlük kontrolüyle çakışabilir.
- Dosyaları GTA V'nin gerçek `update\x64\dlcpacks` klasörüne kopyalamak temel kurulumu değiştirir; FiveM'in sanal paket katmanını kullan.
- Bağımsız ses metadata dosyalarını arka arkaya birleştirmek dahili isim tablosu ilişkilerini bozar.
- Tam bir DLC'nin üyelerini ilgisiz loose ASI dosyaları olarak kaydetmek DLC setup ve mounter sırasını oluşturmaz.

### Ses paketleri

Temel ses container'ları sıradan loose-file değişimleri değildir. Bir DLC wave pack, yerleşik container ile aynı `AUDIO_WAVEPACK` klasör adını kullanarak onu gölgeleyebilir:

```text
dlc.rpf
├── setup2.xml
├── content.xml
└── x64/audio/sfx/
    ├── weapons_player/
    │   └── ... container'ın tamamı ...
    └── resident/
        └── ... container'ın tamamı ...
```

Değiştirilen birim tek `.awc` değil, container'ın tamamıdır. Container'dan beklenen bütün bank dosyalarını ekle; eksik bank'lerin sağladığı ilgisiz sesler de kaybolabilir. Temel araç yapılandırması istemci paketi bağlanmadan önce çözümlenebildiği için add-on ve DLC araçları genellikle vanilla araçlardan daha güvenilir hedeflerdir.

### Şifreleme kuralı

| Paket konumu | Gerekli dış RPF başlığı |
| --- | --- |
| `FiveM.app\mods\*.rpf` | Şifrelenmemiş / `OPEN` |
| `FiveM.app\addons\*.rpf` | Şifrelenmiş |

Yanlış başlık türü paketin açıklayıcı bir hata vermeden yok sayılmasına neden olabilir. Test etmeden önce tamamlanan arşivi yeniden açıp üye yollarını ve boyutlarını doğrula.

### Doğrulama listesi

1. Paketlemeden önce özgün `dlc.rpf` dosyasını test et.
2. Şifrelenmemiş bir dış arşiv oluştur.
3. `assembly.xml` dosyasını köke, eşlenecek arşivleri `content/` altına koy.
4. Her DLC için üst seviyede `<add>` ve benzersiz slot kullan.
5. İç arşivin byte düzeyinde eksiksiz kaldığını doğrula.
6. `FiveM.app\mods` üzerinden pure-mode kısıtlaması olmayan bir sunucuda test et.

Bazı RPF kütüphaneleri yeni yazılmış iç içe arşivi yeniden tarar ve çıktı doğru yazılmış olsa bile şifreli iç `dlc.rpf` okunurken hata verebilir. Yazmanın başarısız olduğuna karar vermeden önce tamamlanan dosyayı incele.

<p align="right"><a href="#client-side-dlc-packages-for-fivem">Dil seçimine dön</a></p>
