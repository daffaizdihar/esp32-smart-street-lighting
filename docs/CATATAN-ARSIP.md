# Catatan Arsip — Kelompok 15

**Proyek:** Smart Street Lighting with Adaptive Brightness and Remote Monitoring
**Repositori:** `esp32-smart-street-lighting`
**Kelas:** RI3BB — Sarjana Terapan Teknologi Rekayasa Internet, DTEDI, Sekolah Vokasi UGM (2026)
**Tanggal arsip:** 18 Desember 2026

## 1. Status submission

Berkas berikut berada **di luar repo** (root folder proyek) dan tidak diubah.

| Berkas | Versi submission | Catatan |
|---|---|---|
| `Laporan_Proyek_Simulasi_IoT_Kelompok_15.pdf` | 45 halaman | Diserahkan ke dosen; **tidak diubah** |
| `Presentasi_Proyek_Simulasi_IoT_Kelompok_15.pdf` | 1 halaman | Lembar pengantar video eLOK; **tidak diubah** |
| `Presentasi_Proyek_Simulasi_IoT_Kelompok_15.mp4` | 80,9 MB | Video presentasi; **tidak diubah** |
| Simulasi Wokwi | publik | <https://wokwi.com/projects/483107727649101825> |

Video presentasi diunggah ulang ke YouTube dengan visibilitas **Public**:
<https://youtu.be/1ofKviHtED0>

Referensi arsip kuliah (tautan asli submission):
<https://drive.google.com/file/d/1QnOCjU2pNIm69lKCq8nTdXv614U4-MYX/view?usp=sharing>

## 2. Rekonsiliasi ADC (3413 → 3431)

**Temuan.** Versi submit laporan memakai `DEMO_NIGHT_ADC = 3431` pada seluruh narasi, tabel, dan tangkapan layar, sedangkan salinan firmware/log lokal masih memakai literal `3413`. Artinya build yang menghasilkan tangkapan layar submit tidak tersimpan.

**Tindakan.**

1. `SmartStreetLighting15/SmartStreetLighting15.ino` disesuaikan dengan lampiran laporan submit: konstanta `constexpr int DEMO_NIGHT_ADC = 3431;` ditambahkan, dan tujuh frame malam pada `SCENARIO[]` memakai konstanta tersebut.
2. `SmartStreetLighting15/log-pengujian.csv` diregenerasi. Kolom `adc` berubah dari `3413` menjadi `3431` pada 10 baris malam; kolom lain tidak berubah.
3. Duplikat spreadsheet lokal dari CSV diselaraskan pada 10 sel `adc` yang sama (tidak disertakan dalam repositori ini).
4. `perbandingan-energi.csv` **tidak berubah** — durasi dan energi tidak bergantung pada nilai ADC, hanya pada ambang histeresis.

**Verifikasi.** State machine replay (sampel 50 ms) direplika dan dibandingkan dengan CSV lama: 14 baris, 13 kolom non-ADC identik, dan model daya mereproduksi `1,111111` / `0,648889` / `0,734444 Wh` (hemat `41,60 %` / `33,90 %`; selisih `+0,085556 Wh` / `+13,18 %`). Dengan skenario `3431`, hanya kolom `adc` yang berubah.

**Aset figur.** Aset grafik sumber resolusi tinggi yang menampilkan ADC (Gambar 4.1, 4.2, 4.3) diregenerasi dari CSV baru (validasi 120 detik-lampu, Wh, dan % hemat lolos), sedangkan delapan PNG di `docs/figures/` diekstrak langsung dari laporan submit sehingga identik dengan bukti yang dinilai.

## 3. Salinan laporan arsip

`docs/Laporan_Proyek_Simulasi_IoT_Kelompok_15_Archive.pdf` adalah salinan laporan submit dengan satu perubahan pada halaman Lampiran:

- Butir **2. Tautan Video Presentasi** diganti menjadi YouTube **Public** (`https://youtu.be/1ofKviHtED0`).
- Ditambahkan satu baris kecil berisi tautan Google Drive submission sebagai referensi arsip kuliah.
- Butir **1 (Wokwi)** dipertahankan; 44 halaman lain identik teks dengan versi submit.
- Metadata PDF: judul, penulis, subjek, kata kunci arsip.

Berkas submission asli di root direktori proyek tetap utuh.

Deck yang tayang tersedia di repo sebagai `docs/Presentasi_Proyek_Simulasi_IoT_Kelompok_15.pdf` dan `.pptx` (7 slide). Metadata deck dirapikan tanpa mengubah tampilan: `dc:creator` menjadi `Kelompok 15 - Kelas RI3BB` dan judul PDF menjadi `Presentasi Proyek Simulasi IoT Kelompok 15`. Sketch folder dinamai `SmartStreetLighting15/` agar `SmartStreetLighting15.ino` langsung terbuka di Arduino IDE dan `wokwi.toml` (path `build/…` relatif) tetap valid di Wokwi for VS Code.

## 4. Yang tidak disertakan

| Item | Alasan |
|---|---|
| Older local prototype folders | Produk mandiri lama yang sudah digantikan; tidak dipakai proyek ini |
| Raw large video/zip archives (> 100 MB) | Melebihi batas GitHub; duplikat dari sumber yang sudah diarsipkan |
| Temporary build/cache files | Artefak sementara yang dihasilkan ulang secara lokal; dikecualikan lewat `.gitignore` |

## 5. Disclaimer angka

Seluruh nilai Wh adalah **estimasi model simulasi** dari asumsi daya luminer **0 / 14 / 25 / 40 W** pada 0 / 30 / 60 / 100 %, bukan pengukuran wattmeter fisik. Dashboard bersifat **read-only** dan berjalan pada jaringan lokal (`/api/status`, *polling* 800 ms); tidak ada Telegram, MQTT, atau cloud pada prototipe ini.
