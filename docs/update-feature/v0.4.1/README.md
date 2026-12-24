# Penuaan dan pertumbuhan awal

`CharacterProfile.age_years` menyimpan umur 1–100 tahun, dengan nilai default 25. Preview Godot menyediakan kontrol Age dan menampilkan tahap berdasarkan batas berikut.

| Tahap | Umur |
| --- | --- |
| Toddler | 1–4 |
| Child | 5–12 |
| Teen | 13–17 |
| Adult | 18–59 |
| Elder | 60–100 |

Renderer mengecilkan seluruh sprite dan layer equipment dengan nearest-neighbor untuk usia di bawah 18 tahun. Rambut secara bertahap beruban mulai setelah 40 tahun. Pada usia 60 tahun atau lebih, renderer menambahkan detail kerutan wajah. Ini adalah tahap visual awal, bukan model perkembangan anatomi yang lengkap. Pembesaran kembali sprite anak dapat menghilangkan detail piksel kecil, dan proporsi kepala serta anggota tubuh belum disimulasikan secara terpisah.

Serialisasi CharacterProfile format 7 menyimpan umur dan `geometry_override.chest_curve`. Format 5 dan format profil sebelumnya dibaca dengan umur default 25 tahun. Kedua variasi format 6 dari branch wajah dan penuaan didukung. Pembaca lama tidak dapat membaca format 7 sampai diperbarui. Livery dan equipment tetap merupakan data runtime. C API saat ini belum mengekspos atau mempertahankan usia, sehingga fitur umur digunakan melalui C++ CharacterProfile atau Godot GDExtension.

Umur tidak berjalan otomatis. Sistem kalender, kelahiran, kematian dan perubahan tahap usia dalam simulasi dunia belum diimplementasikan. Konsumen menetapkan `age_years` saat waktu simulasi berubah.
