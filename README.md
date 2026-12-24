# Living World — Procedural NPC Builder

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C)
![Godot 4](https://img.shields.io/badge/Godot-4.x-478CBF)
[![CI](https://github.com/SubhanFadz/npc-builder/actions/workflows/ci.yml/badge.svg?branch=0.4.2)](https://github.com/SubhanFadz/npc-builder/actions/workflows/ci.yml)
![Versi](https://img.shields.io/badge/versi-0.4.2-C47A28)

**Living World NPC Builder** menghasilkan NPC manusia dalam bentuk pixel art 32 × 48 piksel. Pilih seed di studio Godot, atur proporsi tubuh dan wajah, lalu coba pakaian medieval dalam enam animasi dan empat arah. C++20 menghasilkan piksel secara deterministik untuk profil, versi generator, dan pose yang sama.

![Profil anatomi NPC](docs/references/npc_anatomy_v021_profiles.png)

[Animasi](#animasi-042) · [Cara menjalankan](#build-dan-jalankan) · [Studio](#studio-preview) · [Arsitektur](#arsitektur-dan-profil) · [Pengujian](#pengujian-dan-aset) · [Riwayat](#riwayat-versi) · [Roadmap](#roadmap)

## Animasi 0.4.2

Pilih **Walk** dan arah **East** untuk melihat kaki bergantian menapak. Ganti ke **Run** untuk membandingkan panjang langkah dan kemiringan badan. Setiap kali pilihan animasi berubah, preview memulai gerakan dari awal.

![Enam baris animasi NPC, masing-masing dalam delapan frame dari kiri ke kanan](docs/references/animation_v042.png)

| Baris | Animasi | Gerakan yang terlihat |
| --- | --- | --- |
| 1 | Idle | Bahu naik perlahan saat menarik napas. Kaki tetap menapak. |
| 2 | Walk | Lutut menekuk saat kaki terangkat. Tangan mengayun berlawanan dengan kaki di sisi yang sama. |
| 3 | Run | Badan lebih condong, langkah memanjang, dan kedua kaki sempat lepas dari tanah. |
| 4 | Attack | Lengan ditarik, dilontarkan ke depan, lalu kembali ke posisi awal. |
| 5 | Fall | Badan turun bertahap sampai bertumpu dalam posisi rendah. Pose akhir dipertahankan. |
| 6 | Swim | Lengan mengayuh dan kaki menendang bergantian dalam posisi mengapung tegak. |

Keempat arah tersedia untuk setiap animasi, yaitu **South** (depan), **North** (belakang), **East** (kanan), dan **West** (kiri). Lengan baju, celana, sepatu, dan luka mengikuti posisi anggota tubuh. Pose Idle pada detik nol tetap menjadi acuan ekspor equipment.

## Build dan jalankan

### Persyaratan

- Compiler yang mendukung C++20, misalnya GCC 13.
- CMake 3.20 atau lebih baru dan Git.
- Godot 4. Proyek sudah pernah dicoba dengan Godot 4.4.1 di WSL; konfigurasi proyek mencantumkan fitur 4.7.
- Submodule `godot-cpp` yang sudah diinisialisasi.

### Linux, WSL dan macOS

Dari root repositori, jalankan perintah berikut.

```bash
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

Build pertama dapat memakan waktu karena `godot-cpp` mengompilasi banyak file. Hasil ekstensi Linux ditempatkan di `godot/bin/libnpc_builder_extension.so`.

Untuk membangun ulang ekstensi saja setelah mengubah kode C++, tutup preview dan jalankan `cmake --build build --target npc_builder_extension -j2`. Di macOS, manifest mengharapkan `godot/bin/libnpc_builder_extension.dylib`.

Saat pertama kali menjalankan proyek, buka Godot Editor sekali agar proyek dan GDExtension terdeteksi. Ganti `godot` dengan path ke executable Godot jika belum ada di `PATH`.

```bash
godot --editor --path godot
```

Setelah editor selesai mengimpor proyek, jalankan preview.

```bash
godot --path godot
```

Jika menggunakan executable lokal yang sebelumnya diunduh ke `.tools`, jalankan perintah berikut.

```bash
./.tools/Godot_v4.4.1-stable_linux.x86_64 --path godot
```

Apabila kontrol tampil tetapi NPC tidak terlihat, pastikan ekstensi telah ter-build, buka proyek sekali melalui editor, lalu tutup dan jalankan ulang preview. Di WSL, tampilan grafis memerlukan dukungan aplikasi GUI Windows seperti WSLg.

### Windows

Inisialisasi submodule, lalu build menggunakan compiler Windows yang mendukung C++20.

```powershell
git submodule update --init --recursive
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Buka folder `godot/` sebagai proyek di Godot dan jalankan scene utama. Godot Windows memerlukan ekstensi DLL yang dibangun untuk Windows. File `.so` hasil build Linux tidak dapat digunakan oleh executable Windows.

## Studio preview

![Tampilan awal studio Godot dengan GDExtension](docs/references/godot_preview_gdextension_running.png)

*Arsip tampilan awal studio.* Di versi 0.4.2, panel kanan memisahkan tab **Face & Hair** dan **Equipment**. Keduanya dapat digulir.

### Anatomi, postur, dan warna

Pilih **Male** atau **Female**, lalu gunakan preset **Custom**, **Slim**, **Average**, **Heavy**, atau **Muscular**. Lepas equipment untuk melihat kontur bahu, dada, pinggang, panggul, siku, lutut, dan betis. Galeri berikut memperlihatkan empat referensi siluet awal dan pengaruh postur dari samping.

| Slim Jim | Trim Jim | Gym Jim | Chin Jim | Side (Tegak) | Side (Bungkuk) |
| :---: | :---: | :---: | :---: | :---: | :---: |
| ![Slim Jim](docs/references/fixture_slim_south.png) | ![Trim Jim](docs/references/fixture_trim_south.png) | ![Gym Jim](docs/references/fixture_gym_south.png) | ![Chin Jim](docs/references/fixture_chin_south.png) | ![Upright](docs/references/fixture_posture_upright_east.png) | ![Hunched](docs/references/fixture_posture_hunched_east.png) |

- **Slim Jim** bertubuh ramping, **Trim Jim** berproporsi seimbang, **Gym Jim** berbahu lebar dengan pinggang menyempit, dan **Chin Jim** memiliki perut serta panggul lebih lebar.
- Slider **Posture** menggeser kepala hingga tiga piksel ke depan dari samping. Leher dan bahu mengikuti kemiringan badan.
- Palet lima tingkat membentuk volume dari warna dasar kulit, rambut, dan kain melalui `highlight`, `base`, `shadow`, `deep`, dan `outline`.

### Kondisi fisik

Renderer mengenali sepuluh bagian tubuh, yaitu kepala, torso, serta sepasang lengan, tangan, tungkai, dan kaki. Amputasi lengan ikut menyembunyikan tangan di sisi yang sama. Preview menyediakan kontrol amputasi lengan dan kaki kiri. Luka sayat, darah, perban, bekas luka, dan memar digambar relatif terhadap bagian tubuh yang terkena.

### Wajah dan rambut modular

![Delapan potongan rambut dari empat arah](docs/references/npc_faces_v0343.png)

Tab **Face & Hair** di sisi kanan menampilkan potongan sprite yang sedang
dirender. Pilih rambut, poni, kumis atau janggut, bentuk dan jarak mata, hidung,
mulut, ekspresi, serta warna rambut, mata dan kulit. **Restore face from seed**
mengembalikan tampilan wajah awal tanpa mengganti anatomi atau perlengkapan.

Profil baru dari `generate_profile_from_seed` menggunakan `generator_version = 3`.
Profil versi 1 dan 2 serta `generate_from_seed` tetap memakai renderer lama.
Versi 3 memakai byte `appearance.hair_style` dengan rumus
`cut + 8 * fringe + 32 * beard`. C++ menyediakan `HairModules::pack` dan
`unpack`. Pilihan mengikuti urutan menu mulai dari nol. Poni tidak terlihat
pada kepala botak. Pembaca lama yang membatasi ID rambut sampai 3 perlu
diperbarui untuk membaca seluruh profil baru.

#### Preset Female

![Perbandingan delapan seed sebelum dan sesudah](docs/references/female_faces_v0343.png)

Baris pertama menampilkan wajah lama untuk seed 12345–12352. Empat baris
berikutnya menampilkan preset baru dari depan, belakang, kanan dan kiri.
Pilihan Female tetap aktif saat mengganti seed. Pengaturan wajah kedua preset
disimpan terpisah selama mengedit seed yang sama. Slider Chest Curve hanya
mengubah geometri.

Gunakan `generate_female_profile(seed, npc_id)` di C++ atau Godot untuk
menghasilkan profil versi generator 4. Versi ini memakai 12 potongan rambut
dengan rumus `cut + 12 * (fringe + 4 * beard)`. Berikan versi generator pada
`HairModules::pack` dan `unpack`. Generator memilih potongan 2–11 tanpa
kumis atau janggut secara otomatis. Semua pilihan tersedia di panel.

Profil versi generator 4 atau profil dengan override chest_curve bukan nol
disimpan dalam format 7 bersama umur dan chest_curve. Profil lama dengan format 5 serta kedua variasi format 6 tetap dapat dibaca. Pembaca lama perlu diperbarui untuk membaca format 7.

### Pertumbuhan dan penuaan

![Perubahan tampilan karakter menurut usia](docs/references/aging_v041.png)

Slider **Age** mengatur `age_years` dari 1 sampai 100 tahun. Nilai awalnya 25 tahun.

| Balita | Anak-anak | Remaja | Dewasa | Lansia |
| --- | --- | --- | --- | --- |
| 1–4 | 5–12 | 13–17 | 18–59 | 60–100 |

Sebelum usia 18 tahun, seluruh sprite dan equipment diperkecil bersama. Rambut mulai beruban setelah 40 tahun dan kerutan muncul sejak 60 tahun. Umur diatur oleh pemanggil. Kalender dan pertumbuhan tiap anggota tubuh secara terpisah masih direncanakan. Lihat [catatan penuaan](docs/update-feature/v0.4.1/README.md).

### Equipment dan livery

Pilih tab **Equipment** di panel kanan untuk mengatur shirt, armor, dan **Kingdom livery**. Tab **Face & Hair** memuat kontrol wajah dan rambut. Pilih pants dan boots pada panel kontrol kiri. Pilihan **Original colors** memakai warna bawaan item, sedangkan pilihan kerajaan dan **Custom** memungkinkan warna dan lambang diubah.

PNG di [`godot/assets/equipment/`](godot/assets/equipment/) adalah gambar referensi item utuh saat dipakai oleh karakter default dalam pose idle. Preview menghasilkan layer sesuai karakter dan pose saat ini. Sistem inventory, item jatuh, durability, dan varian rusak belum diimplementasikan. Cakupan pakaian dan urutan gambar pada beberapa pose, terutama tampak samping dan animasi jatuh, masih perlu penyempurnaan.

Pilihan equipment dan livery saat ini hanya digunakan saat runtime dan **belum disimpan oleh serialisasi CharacterProfile** maupun diekspos melalui C API. Rincian API dan katalog tersedia di [catatan equipment](docs/update-feature/v0.3.4.2/README.md).

![Warna kerajaan pada pakaian dan armor](docs/references/kingdom_livery.png)

Setiap slot memiliki enam desain. Empat palet kerajaan dan pilihan warna kustom mengatur kain, aksen, logam, pola, dan lambang.

## Arsitektur dan profil

[Core C++](core/src/generator.cpp) menghitung pose dan menggambar sprite. [Geometri tubuh](core/include/npc/body_geometry.hpp) menyediakan posisi sendi dan batas bagian tubuh. GDExtension mendaftarkan `NPCGenerator` ke Godot melalui `godot-cpp`. [Bridge GDScript](godot/scripts/npc_bridge.gd) meneruskan data dari studio ke ekstensi.

| Bagian [CharacterProfile](core/include/npc/profile.hpp) | Data |
| --- | --- |
| `AnatomyProfile` | Tinggi, massa, otot, postur, dan rasio anggota tubuh |
| `AppearanceProfile` | Fitur wajah, rambut, ekspresi, dan warna RGBA |
| `PhysicalConditionProfile` | Luka dan amputasi |
| `GenerationProfile` | ID karakter, seed, dan versi generator |

`ProfileValidator` memeriksa rentang nilai, NaN, Inf, enum, dan konsistensi kondisi fisik. Di Godot, gunakan `generate_profile` atau `create_default_profile`, lalu `validate_profile` dan `render_profile`. Gunakan `serialize_profile` dan `deserialize_profile` untuk menyimpan dan memuat profil.

**Kompatibilitas.** [C API v4](core/include/npc/c_api.h) memakai `CNpcProfile`. Umur, equipment, dan livery belum tersedia di C API. Untuk usia gunakan profil C++ atau Godot. Versi generator menentukan cara membaca tampilan, sedangkan versi format menentukan susunan data saat disimpan.

## Pengujian dan aset

CTest menjalankan sembilan target untuk generator, hasil acuan, C API, serialisasi, profil, geometri, transisi, equipment, dan penuaan. Matriks hasil acuan saat ini berisi 7.884 kasus.

Untuk memeriksa integrasi Godot secara headless setelah build dan impor proyek, jalankan kelima skrip berikut.

```bash
godot --headless --path godot --script res://scripts/smoke_test_profile.gd
godot --headless --path godot --script res://scripts/smoke_test_face.gd
godot --headless --path godot --script res://scripts/smoke_test_layout.gd
godot --headless --path godot --script res://scripts/smoke_test_equipment_assets.gd
godot --headless --path godot --script res://scripts/smoke_test_livery.gd
```

Tes profil sengaja mencoba profil tidak valid dan dapat mencetak pesan error penolakan yang diharapkan. Periksa hasil akhir dan exit code untuk menentukan apakah tes lulus.

Gunakan perintah berikut untuk membuat ulang 96 PNG referensi equipment.

```bash
godot --headless --path godot --script res://scripts/export_equipment_assets.gd
```

Perintah tersebut menimpa PNG referensi yang ada. Detail profil referensi dan identitas item tercatat di [katalog equipment](godot/assets/equipment/catalog.json).

Tes gerakan memeriksa tumpuan kaki, fase melayang saat berlari, arah ayunan, pose akhir saat jatuh, dan kecepatan nol. Jalankan `./build/benchmark_render` di Linux atau macOS, atau `build\Release\benchmark_render.exe` di Windows, untuk mengukur waktu render lokal.

## Struktur proyek

```text
core/
  include/npc/     Tipe, profil, geometri, kondisi fisik, dan C API
  src/             Generator dan implementasi C++
extension/         Adapter NPCGenerator dan submodule godot-cpp
godot/
  bin/             Manifest GDExtension dan pustaka hasil build
  scenes/          Scene utama preview.tscn
  scripts/         Kontrol studio, bridge, ekspor aset, dan smoke test
  assets/          Katalog dan sprite referensi equipment
tests/             Tes C++, generator acuan, dan benchmark
  golden/          Matriks hash hasil render
docs/
  V0.1/–V0.3/      Kebutuhan, desain, dan audit versi awal
  migrasi-gdextension/  Catatan migrasi ke ekstensi native
  update-feature/  Catatan per fitur
  references/      Galeri sprite dan tangkapan layar
```

## Riwayat versi

| Versi | Perubahan utama |
| --- | --- |
| 0.4.2 | [Enam animasi](#animasi-042), siluet bergerak, sinkronisasi pakaian dan luka |
| [0.4.1](docs/update-feature/v0.4.1/README.md) | Pertumbuhan, uban, kerutan, profil format 7, dan penataan ulang panel preview |
| 0.3.4.3 | [Wajah dan rambut modular](#wajah-dan-rambut-modular), preset Female, dan kontrol potret |
| [0.3.4.2](docs/update-feature/v0.3.4.2/README.md) | Equipment medieval, ekspor aset, dan warna kerajaan |
| 0.3.4 | Proporsi tubuh, preset anatomi, dan variasi kontur dada serta panggul |
| [0.3.3](docs/update-feature/v0.3.3/README.md) | BodyGeometry, koordinat luka, C API v4, tes transisi, dan 7.884 kasus acuan |
| [0.3.2](docs/update-feature/v0.3.2/README.md) | Validasi profil sebelum render, integrasi submodule di CI, dan tes Godot headless |
| [0.3.1](docs/update-feature/v0.3.1/README.md) | CharacterProfile, pemisahan domain, validasi, serialisasi v3, dan C API v3 |
| [0.2.3](docs/migrasi-gdextension/) | Migrasi ke GDExtension, C API v2, dan 7.360 kasus acuan awal |
| 0.2.1 | Anatomi melengkung, artikulasi anggota tubuh, dan postur |
| 0.2 | Palet lima tingkat, sepuluh bagian tubuh, amputasi bertingkat, dan luka |
| 0.1 | Renderer awal berbasis persegi panjang dan preview Godot |

[README arsip sebelum pembaruan 0.4.1](https://github.com/SubhanFadz/npc-builder/blob/fac5c8969f65880dd25e68ea0dc4d21d9849a90f/README.md)

## Roadmap

Tujuan jangka panjang **Living World** adalah simulasi dunia medieval dengan banyak ras dan sejarah yang berkembang antar generasi. Fokus saat ini masih pada NPC manusia.

- [ ] Sempurnakan siluet, proporsi anak, serta urutan layer pakaian di semua pose.
- [ ] Simpan item secara mandiri agar dapat dilepas, jatuh, dan rusak.
- [ ] Integrasikan C API dengan engine simulasi C++ dan ukur kapasitas populasi besar.
- [ ] Tambahkan identitas, keluarga, kelahiran, pergantian generasi, dan ras lain.
- [ ] Bangun masyarakat, kerajaan, politik, bahasa, serta catatan sejarah dunia.

## Lisensi

Bagian dari proyek **Living World Simulation Engine**. Repositori ini belum mencantumkan berkas lisensi di direktori utama.
