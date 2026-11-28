# a_d_mouse — CS2 turnbind

Küçük, harici bir Windows aracı. **A/D** veya **Mouse1/Mouse2** tuşları basılıyken fareyi sola/sağa döndürür. Oyunun hafızasına, dosyalarına veya ağına müdahale etmez; yalnızca Windows girdi API'leri (`SendInput` / `mouse_event`) ile fare hareketi üretir.

Amaç: CS:GO/CS: Source'ta bulunan, surf haritalarında kullanılan turnbind işlevini CS2 için harici bir uygulamayla sağlamak.

## Özellikler

- İki bağımsız dönüş kaynağı:
  - **A/D** → kendi `sens` değeriyle
  - **Mouse1 / Mouse2** → kendi `mouse_sens` değeriyle
- Ayrı aç/kapat anahtarları; `F2` ikisini birden durdurur
- Dönüş hızı derece/saniye cinsinden, üst sınır yok
- 500 Hz döngü ve kesirli piksel birikimiyle akıcı hareket
- Ayarlar `a_d_mouse.ini` dosyasında; her değişiklik anında kaydedilir
- Üç fare enjeksiyon yöntemi: `sendinput`, `mouse_event`, `1px`

## Tuşlar

| Tuş | İşlev |
| --- | --- |
| `F1` | A/D tarafını açar |
| `F2` | **İki tarafı da** kapatır |
| `Mouse3` (tekerlek) / `E` | A/D tarafını aç/kapat |
| `R` | Mouse1/Mouse2 tarafını aç/kapat |
| `F6` / `F7` | `mouse_sens` +1 / −1 d/s |
| `F9` | Enjeksiyon yöntemini değiştirir |
| `F11` | A/D sens değerini konsoldan yazar |
| `F12` | Mouse1/2 sens değerini konsoldan yazar |
| `F3` | Çıkış (ayarları kaydeder) |

## Yapılandırma (`a_d_mouse.ini`)

Dosya her zaman çalıştırılabilir dosyanın yanında aranır. Elle düzenledikten sonra programı yeniden başlatın; çalışırken yapılan değişiklikler zaten otomatik yazılır.

```ini
enabled=0        ; 1 = A/D tarafı açık başlasın
sens=64.0        ; A/D için derece/saniye
mouse_sens=64.0  ; Mouse1/Mouse2 için derece/saniye
mouse_turn=1     ; Mouse1/Mouse2 dönüşü açık mı
inject=sendinput ; sendinput | mouse_event | 1px
```

**Sens kalibrasyonu:** CS2 `m_yaw` değeri 0.022'dir. `1.0` oyun sensi ve `800 DPI` için 1 count ≈ 0.022°, yani **17.6 derece/saniye = 1 inch/s** karşılık gelir. `17.6` değeri bu referans noktasıdır; daha hızlı dönüş için değeri artırın (ör. 64 → ~2900 px/s).

**Enjeksiyon yöntemleri:**
- `sendinput` — her tickte tek çağrı; en verimli ve varsayılan
- `mouse_event` — eski Windows API'si
- `1px` — piksel piksel gönderir; daha pürüzsüz ama daha fazla olay üretir

## Derleme

`a_d_mouse.exe` statik olarak derlenmiştir; ek DLL gerekmez. Kaynaktan derlemek için MinGW-w64 gerekir:

```powershell
$env:PATH = 'C:\msys64\mingw64\bin;' + $env:PATH
c++ -O2 -std=c++20 -static -o a_d_mouse.exe a_d_mouse.cpp -lwinmm
```

`build.ps1` dosyası aynı komutu çalıştırır.

## Uyarı

Bu bir **girdi otomasyonu** aracıdır. Oyunu patchlemez, hafızaya yazmaz,DLL enjekte etmez; yine de anti-cheat çözümleri yapay fare hareketini algılayabilir veya engelleyebilir. Kullanım tamamen kullanıcının sorumluluğundadır. Yalnızca turnbind/amacı dışında kullanmayın.
