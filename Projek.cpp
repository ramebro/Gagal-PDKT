#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <limits>
#include <chrono>
#include <ctime>
#include <sstream>

using namespace std;
using namespace std::chrono;

// ==========================================
// 1. STRUKTUR DATA
// ==========================================

enum StatusPinjam {
    MENUNGGU,
    DISETUJUI,
    DITOLAK
};

struct Kelas {
    string namaKelas;
    bool isKosong;
};

struct Peminjaman {
    string namaPeminjam;
    string namaKelas;
    string keperluan;
    StatusPinjam status;
    system_clock::time_point waktuExpired; // Batas tanggal & jam berakhir (WIB)
};

struct Akun {
    string username;
    string password;
    string role;
};

// ==========================================
// 2. DATA GLOBAL
// ==========================================

vector<Kelas> daftarKelas = {
    {"Ruang B11 101", true},
    {"Ruang B11 102", true},
    {"Ruang B11 103", true},
    {"Ruang B11 104", true},
    {"Ruang B11 105", true},
    {"Ruang B11 201", true},
    {"Ruang B11 202", true},
    {"Ruang B11 203", true},
    {"Ruang B11 204", true},
    {"Ruang B11 205", true},
    {"Ruang B12 101", true},
    {"Ruang B12 102", true},
    {"Ruang B12 103", true},
    {"Ruang B12 104", true},
    {"Ruang B12 105", true},
    {"Ruang B12 201", true},
    {"Ruang B12 202", true},
    {"Ruang B12 203", true},
    {"Ruang B12 204", true},
    {"Ruang B12 205", true},
    {"Aula B12", true}
};

vector<Peminjaman> daftarPinjam;

vector<Akun> daftarAkun = {
    {"rafael", "123456", "user"},
    {"admin", "admin123", "admin"}
};

const string PASSWORD_ADMIN = "123321";

// Offset zona waktu WIB (UTC+7 dalam detik) + offset simulasi uji coba
const long long OFFSET_WIB_DETIK = 7 * 3600;
long long offsetSimulasiDetik = 0;

// ==========================================
// 3. FUNGSI TAMBAHAN
// ==========================================

// Mengambil waktu realtime dalam WIB (UTC+7) + offset simulasi
system_clock::time_point waktuSekarang() {
    return system_clock::now() + seconds(OFFSET_WIB_DETIK + offsetSimulasiDetik);
}

void urutkanKelas() {
    for (size_t i = 0; i < daftarKelas.size(); i++) {
        for (size_t j = 0; j + 1 < daftarKelas.size() - i; j++) {
            if (daftarKelas[j].namaKelas > daftarKelas[j + 1].namaKelas) {
                swap(daftarKelas[j], daftarKelas[j + 1]);
            }
        }
    }
}

string statusKeString(StatusPinjam s) {
    if (s == MENUNGGU) return "Menunggu";
    if (s == DISETUJUI) return "Disetujui";
    return "Ditolak";
}

bool adalahTahunKabisat(int tahun) {
    return (tahun % 4 == 0 && tahun % 100 != 0) || (tahun % 400 == 0);
}

int jumlahHariDalamBulan(int tahun, int bulan) {
    if (bulan == 2) {
        return adalahTahunKabisat(tahun) ? 29 : 28;
    }
    if (bulan == 4 || bulan == 6 || bulan == 9 || bulan == 11) {
        return 30;
    }
    return 31;
}

// Konversi kalender Gregorian ke jumlah hari sejak 1970-01-01 (UTC-safe)
long long hariSejakEpoch(int tahun, int bulan, int hari) {
    tahun -= bulan <= 2;
    const int era = (tahun >= 0 ? tahun : tahun - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(tahun - era * 400);
    const unsigned doy = (153 * (bulan + (bulan > 2 ? -3 : 9)) + 2) / 5 + hari - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097LL + static_cast<long long>(doe) - 719468LL;
}

// Validasi & parsing input tanggal ("YYYY-MM-DD")
bool parseTanggal(const string& inputTanggal, int& tahun, int& bulan, int& hari) {
    char dash1, dash2, sisa;
    stringstream ss(inputTanggal);

    if (!(ss >> tahun >> dash1 >> bulan >> dash2 >> hari) ||
        dash1 != '-' || dash2 != '-' || (ss >> sisa)) {
        return false;
    }

    if (tahun < 1970 || bulan < 1 || bulan > 12) {
        return false;
    }

    int maxHari = jumlahHariDalamBulan(tahun, bulan);
    return (hari >= 1 && hari <= maxHari);
}

// Validasi & parsing input jam ("HH:MM")
bool parseJam(const string& inputJam, int& jam, int& menit) {
    char colon, sisa;
    stringstream ss(inputJam);

    if (!(ss >> jam >> colon >> menit) ||
        colon != ':' || (ss >> sisa)) {
        return false;
    }

    return (jam >= 0 && jam <= 23 && menit >= 0 && menit <= 59);
}

// Menggabungkan tanggal & jam ke time_point (konsisten dengan waktuSekarang)
bool gabungkanTanggalWaktu(int tahun, int bulan, int hari, int jam, int menit,
                           system_clock::time_point& hasil) {
    long long totalHari = hariSejakEpoch(tahun, bulan, hari);
    long long totalDetik = totalHari * 86400LL + jam * 3600LL + menit * 60LL;
    hasil = system_clock::from_time_t(static_cast<time_t>(totalDetik));
    return true;
}

// Format batas waktu menjadi string "YYYY-MM-DD HH:MM" (menggunakan gmtime karena offset WIB sudah dihitung)
string formatTanggalWaktu(system_clock::time_point tp) {
    time_t waktuT = system_clock::to_time_t(tp);
    tm waktuTm = {};
#if defined(_WIN32) || defined(_WIN64)
    gmtime_s(&waktuTm, &waktuT);
#else
    gmtime_r(&waktuT, &waktuTm);
#endif
    ostringstream oss;
    oss << put_time(&waktuTm, "%Y-%m-%d %H:%M");
    return oss.str();
}

// Format sisa waktu dari waktuSekarang() sampai waktuExpired
string sisaWaktuString(system_clock::time_point waktuExpired) {
    auto sekarang = waktuSekarang();
    if (sekarang >= waktuExpired) {
        return "Habis";
    }
    auto totalMenit = duration_cast<minutes>(waktuExpired - sekarang).count();
    long hari = totalMenit / (60 * 24);
    long jam = (totalMenit % (60 * 24)) / 60;
    long menit = totalMenit % 60;

    if (hari > 0) {
        return to_string(hari) + "h " + to_string(jam) + "j " + to_string(menit) + "m";
    }
    if (jam > 0) {
        return to_string(jam) + "j " + to_string(menit) + "m";
    }
    auto sisaDetik = duration_cast<seconds>(waktuExpired - sekarang).count();
    return to_string(sisaDetik / 60) + "m " + to_string(sisaDetik % 60) + "d";
}

// Menghapus otomatis peminjaman yang batas tanggal & waktunya sudah habis
void bersihkanPeminjamanExpired(bool tampilkanInfo = true) {
    auto sekarang = waktuSekarang();
    int jumlahDihapus = 0;

    for (size_t i = 0; i < daftarPinjam.size(); ) {
        if (sekarang >= daftarPinjam[i].waktuExpired) {
            string infoPeminjam = daftarPinjam[i].namaPeminjam;
            string ruang = daftarPinjam[i].namaKelas;
            StatusPinjam statusLama = daftarPinjam[i].status;

            daftarPinjam.erase(daftarPinjam.begin() + i);
            jumlahDihapus++;

            if (statusLama == DISETUJUI) {
                bool masihDipakai = false;
                for (size_t k = 0; k < daftarPinjam.size(); k++) {
                    if (daftarPinjam[k].namaKelas == ruang &&
                        daftarPinjam[k].status == DISETUJUI) {
                        masihDipakai = true;
                        break;
                    }
                }

                if (!masihDipakai) {
                    for (size_t j = 0; j < daftarKelas.size(); j++) {
                        if (daftarKelas[j].namaKelas == ruang) {
                            daftarKelas[j].isKosong = true;
                            break;
                        }
                    }
                }
            }

            if (tampilkanInfo) {
                cout << "[AUTO-HAPUS] Peminjaman " << ruang
                     << " oleh " << infoPeminjam
                     << " terhapus karena waktu habis.\n";
            }
        } else {
            i++;
        }
    }

    if (tampilkanInfo && jumlahDihapus > 0) {
        cout << "Total " << jumlahDihapus << " peminjaman kedaluwarsa dibersihkan.\n";
    }
}

// ==========================================
// 4. FITUR USER: CEK & CARI RUANG KOSONG
// ==========================================

void tampilkanDanCariKelasKosong() {
    bersihkanPeminjamanExpired();
    urutkanKelas();

    vector<int> indeksKosong;

    for (size_t i = 0; i < daftarKelas.size(); i++) {
        if (daftarKelas[i].isKosong) {
            indeksKosong.push_back(i);
        }
    }

    if (indeksKosong.empty()) {
        cout << "\nTidak ada ruangan kosong saat ini.\n";
        return;
    }

    int halaman = 0;
    const int jumlahPerHalaman = 5;
    int pilihan;

    do {
        bersihkanPeminjamanExpired();

        int totalHalaman =
            (indeksKosong.size() + jumlahPerHalaman - 1)
            / jumlahPerHalaman;

        cout << "\n=== DAFTAR RUANGAN KOSONG ===\n";
        cout << "Halaman " << halaman + 1 << " dari " << totalHalaman << endl;

        cout << left << setw(5) << "No" << setw(20) << "Nama Ruangan"
             << "Status" << endl;
        cout << string(40, '-') << endl;

        int awal = halaman * jumlahPerHalaman;
        int akhir = awal + jumlahPerHalaman;

        if (akhir > static_cast<int>(indeksKosong.size())) {
            akhir = indeksKosong.size();
        }

        for (int i = awal; i < akhir; i++) {
            int indexKelas = indeksKosong[i];

            cout << left << setw(5) << i + 1
                 << setw(20) << daftarKelas[indexKelas].namaKelas
                 << "Kosong" << endl;
        }

        cout << string(40, '-') << endl;

        cout << "1. Halaman Berikutnya\n";
        cout << "2. Halaman Sebelumnya\n";
        cout << "3. Cari Ruangan\n";
        cout << "0. Kembali ke Menu User\n";
        cout << "Pilih: ";
        cin >> pilihan;

        if (pilihan == 1) {
            if (halaman < totalHalaman - 1) {
                halaman++;
            } else {
                cout << "Ini sudah halaman terakhir!\n";
            }
        }
        else if (pilihan == 2) {
            if (halaman > 0) {
                halaman--;
            } else {
                cout << "Ini sudah halaman pertama!\n";
            }
        }
        else if (pilihan == 3) {
            string kataKunci;

            cout << "Masukkan nama ruangan yang dicari: ";

            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            getline(cin, kataKunci);

            cout << "\n--- HASIL PENCARIAN RUANG KOSONG ---\n";

            bool ketemu = false;

            for (size_t i = 0; i < daftarKelas.size(); i++) {
                if (daftarKelas[i].namaKelas.find(kataKunci)
                    != string::npos
                    && daftarKelas[i].isKosong) {

                    cout << "- " << daftarKelas[i].namaKelas
                         << " [TERSEDIA]\n";

                    ketemu = true;
                }
            }

            if (!ketemu) {
                cout << "Ruangan tidak ditemukan atau sedang digunakan.\n";
            }

            cout << string(40, '-') << endl;
        }
        else if (pilihan != 0) {
            cout << "Pilihan tidak valid!\n";
        }

    } while (pilihan != 0);
}

// ==========================================
// 5. FITUR USER: AJUKAN PEMINJAMAN
// ==========================================

void ajukanPeminjaman(const string& username) {
    bersihkanPeminjamanExpired();
    urutkanKelas();

    cout << "\n=== AJUKAN PEMINJAMAN RUANGAN ===\n";
    cout << "Waktu Sistem Sekarang : " << formatTanggalWaktu(waktuSekarang()) << " WIB\n\n";

    vector<int> indeksKosong;

    for (size_t i = 0; i < daftarKelas.size(); i++) {
        if (daftarKelas[i].isKosong) {
            cout << indeksKosong.size() + 1
                 << ". " << daftarKelas[i].namaKelas << endl;

            indeksKosong.push_back(static_cast<int>(i));
        }
    }

    if (indeksKosong.empty()) {
        cout << "Tidak ada ruangan kosong saat ini.\n";
        return;
    }

    size_t pilih;

    cout << "Pilih nomor ruangan (0 untuk batal): ";
    cin >> pilih;

    if (pilih == 0) {
        return;
    }

    if (pilih > indeksKosong.size()) {
        cout << "Pilihan tidak valid!\n";
        return;
    }

    string keperluan;

    cout << "Masukkan keperluan peminjaman: ";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, keperluan);

    // Input 1: Tanggal terlebih dahulu
    string tanggalInput;
    int tahun, bulan, hari;
    cout << "Masukkan batas tanggal (YYYY-MM-DD, cth: 2026-11-30): ";
    getline(cin, tanggalInput);

    if (!parseTanggal(tanggalInput, tahun, bulan, hari)) {
        cout << "Format tanggal tidak valid! Gunakan YYYY-MM-DD.\n";
        return;
    }

    // Input 2: Jam di bawahnya
    string jamInput;
    int jam, menit;
    cout << "Masukkan batas jam     (HH:MM, cth: 18:00)     : ";
    getline(cin, jamInput);

    if (!parseJam(jamInput, jam, menit)) {
        cout << "Format jam tidak valid! Gunakan HH:MM (24 jam).\n";
        return;
    }

    system_clock::time_point waktuExpired;
    gabungkanTanggalWaktu(tahun, bulan, hari, jam, menit, waktuExpired);

    // Validasi: tidak boleh sama dengan atau melewati waktu sekarang
    if (waktuExpired <= waktuSekarang()) {
        cout << "\n[GAGAL] Batas tanggal & jam (" << formatTanggalWaktu(waktuExpired)
             << " WIB) sudah terlewati!\n";
        cout << "Waktu sekarang adalah " << formatTanggalWaktu(waktuSekarang()) << " WIB.\n";
        return;
    }

    string namaRuang =
        daftarKelas[indeksKosong[pilih - 1]].namaKelas;

    daftarPinjam.push_back({
        username,
        namaRuang,
        keperluan,
        MENUNGGU,
        waktuExpired
    });

    cout << "\nPermohonan peminjaman " << namaRuang
         << " berhasil dikirim (Status: Menunggu, Batas: "
         << formatTanggalWaktu(waktuExpired) << " WIB).\n";
}

// ==========================================
// 6. FITUR USER: RIWAYAT PEMINJAMAN
// ==========================================

void riwayatPeminjaman(const string& username) {
    bersihkanPeminjamanExpired();
    int pilihan;

    do {
        bersihkanPeminjamanExpired();

        cout << "\n========== RIWAYAT PEMINJAMAN ==========\n";
        cout << "1. Semua Riwayat\n";
        cout << "2. Riwayat Disetujui (ACC)\n";
        cout << "3. Riwayat Tidak Disetujui\n";
        cout << "4. Riwayat Menunggu\n";
        cout << "0. Kembali ke Menu User\n";
        cout << "Pilih filter: ";
        cin >> pilihan;

        if (pilihan == 0) {
            break;
        }

        if (pilihan < 1 || pilihan > 4) {
            cout << "Pilihan tidak valid!\n";
            continue;
        }

        cout << "\n========== HASIL RIWAYAT ==========\n";

        cout << left
             << setw(4) << "No"
             << setw(16) << "Ruangan"
             << setw(18) << "Keperluan"
             << setw(12) << "Status"
             << setw(18) << "Batas Waktu"
             << "Sisa" << endl;

        cout << string(82, '-') << endl;

        bool adaRiwayat = false;
        int nomor = 1;

        for (size_t i = 0; i < daftarPinjam.size(); i++) {
            if (daftarPinjam[i].namaPeminjam != username) {
                continue;
            }

            bool sesuaiFilter = false;

            if (pilihan == 1) {
                sesuaiFilter = true;
            }
            else if (pilihan == 2 && daftarPinjam[i].status == DISETUJUI) {
                sesuaiFilter = true;
            }
            else if (pilihan == 3 && daftarPinjam[i].status == DITOLAK) {
                sesuaiFilter = true;
            }
            else if (pilihan == 4 && daftarPinjam[i].status == MENUNGGU) {
                sesuaiFilter = true;
            }

            if (sesuaiFilter) {
                cout << left
                     << setw(4) << nomor
                     << setw(16) << daftarPinjam[i].namaKelas
                     << setw(18) << daftarPinjam[i].keperluan
                     << setw(12) << statusKeString(daftarPinjam[i].status)
                     << setw(18) << formatTanggalWaktu(daftarPinjam[i].waktuExpired)
                     << sisaWaktuString(daftarPinjam[i].waktuExpired)
                     << endl;

                nomor++;
                adaRiwayat = true;
            }
        }

        cout << string(82, '-') << endl;

        if (!adaRiwayat) {
            cout << "Tidak ada riwayat pada filter ini.\n";
        }

    } while (pilihan != 0);
}

// ==========================================
// 7. FITUR ADMIN: PERSETUJUAN PEMINJAMAN
// ==========================================

void permohonanPeminjaman() {
    bersihkanPeminjamanExpired();

    cout << string(50, '=') << endl;
    cout << "DAFTAR PERMOHONAN PEMINJAMAN" << endl;
    cout << string(50, '=') << endl;

    vector<int> indeksMenunggu;
    bool adaData = false;

    for (size_t i = 0; i < daftarPinjam.size(); i++) {
        if (daftarPinjam[i].status == MENUNGGU) {
            indeksMenunggu.push_back(i);

            cout << indeksMenunggu.size()
                 << ". Peminjam: " << daftarPinjam[i].namaPeminjam
                 << " | Kelas: " << daftarPinjam[i].namaKelas
                 << " | Keperluan: " << daftarPinjam[i].keperluan
                 << " | Batas: " << formatTanggalWaktu(daftarPinjam[i].waktuExpired)
                 << " | Sisa: " << sisaWaktuString(daftarPinjam[i].waktuExpired)
                 << " | Status: "
                 << statusKeString(daftarPinjam[i].status)
                 << endl;

            adaData = true;
        }
    }

    if (!adaData) {
        cout << "Tidak ada permohonan peminjaman aktif.\n";
        return;
    }

    size_t nomorPilih;

    cout << "\nNomor permohonan (0 untuk batal): ";
    cin >> nomorPilih;

    if (nomorPilih == 0) {
        return;
    }

    if (nomorPilih > indeksMenunggu.size()) {
        cout << "Nomor tidak valid!\n";
        return;
    }

    size_t index = indeksMenunggu[nomorPilih - 1];

    int keputusan;

    cout << "\n1. Terima (ACC)\n";
    cout << "2. Tolak\n";
    cout << "Pilih: ";
    cin >> keputusan;

    if (keputusan == 1) {
        daftarPinjam[index].status = DISETUJUI;
        string ruangTerpilih = daftarPinjam[index].namaKelas;

        for (size_t j = 0; j < daftarKelas.size(); j++) {
            if (daftarKelas[j].namaKelas == ruangTerpilih) {
                daftarKelas[j].isKosong = false;
                break;
            }
        }

        int jumlahDitolakOtomatis = 0;
        for (size_t k = 0; k < daftarPinjam.size(); k++) {
            if (k != index &&
                daftarPinjam[k].namaKelas == ruangTerpilih &&
                daftarPinjam[k].status == MENUNGGU) {
                daftarPinjam[k].status = DITOLAK;
                jumlahDitolakOtomatis++;
            }
        }

        cout << "Peminjaman berhasil disetujui!\n";
        if (jumlahDitolakOtomatis > 0) {
            cout << jumlahDitolakOtomatis
                 << " permohonan lain untuk " << ruangTerpilih
                 << " otomatis ditolak.\n";
        }
    }
    else if (keputusan == 2) {
        daftarPinjam[index].status = DITOLAK;
        cout << "Peminjaman berhasil ditolak.\n";
    }
    else {
        cout << "Pilihan tidak valid!\n";
    }
}

// ==========================================
// 7B. MENU UJI COBA WAKTU (SIMULASI)
// ==========================================

void menuUjiCobaWaktu() {
    int pilihan;

    do {
        cout << "\n========== UJI COBA WAKTU ==========\n";
        cout << "Waktu sistem aktif: " << formatTanggalWaktu(waktuSekarang())
             << " WIB (Offset simulasi: " << offsetSimulasiDetik << " detik)\n";
        cout << "1. Majukan waktu +1 jam\n";
        cout << "2. Majukan waktu +1 hari\n";
        cout << "3. Reset waktu ke waktu asli sekarang\n";
        cout << "4. Cek & bersihkan peminjaman expired sekarang\n";
        cout << "0. Kembali\n";
        cout << "Pilih: ";
        cin >> pilihan;

        if (pilihan == 1) {
            offsetSimulasiDetik += 3600;
            bersihkanPeminjamanExpired();
        }
        else if (pilihan == 2) {
            offsetSimulasiDetik += 86400;
            bersihkanPeminjamanExpired();
        }
        else if (pilihan == 3) {
            offsetSimulasiDetik = 0;
            cout << "Waktu dikembalikan ke waktu asli.\n";
        }
        else if (pilihan == 4) {
            bersihkanPeminjamanExpired();
        }
        else if (pilihan != 0) {
            cout << "Pilihan tidak valid!\n";
        }
    } while (pilihan != 0);
}

// ==========================================
// 8. LOGIN
// ==========================================

int login(string& userAktif) {
    string username, password;

    cout << "\n========== LOGIN ==========\n";
    cout << "Username: ";
    cin >> username;

    cout << "Password: ";
    cin >> password;

    for (size_t i = 0; i < daftarAkun.size(); i++) {
        if (daftarAkun[i].username == username &&
            daftarAkun[i].password == password) {

            userAktif = daftarAkun[i].username;

            if (daftarAkun[i].role == "user") {
                cout << "Login berhasil sebagai User!\n";
                return 1;
            }
            else if (daftarAkun[i].role == "admin") {
                cout << "Login berhasil sebagai Admin!\n";
                return 2;
            }
        }
    }

    cout << "Username atau password salah!\n";
    return 0;
}

// ==========================================
// 9. FITUR TAMBAH AKUN
// ==========================================

void tambahAkun() {
    string username, password;
    string role;
    string kodeAdmin;

    cout << "\n========== TAMBAH AKUN ==========\n";
    cout << "Username baru: ";
    cin >> username;

    for (size_t i = 0; i < daftarAkun.size(); i++) {
        if (daftarAkun[i].username == username) {
            cout << "Username sudah digunakan!\n";
            return;
        }
    }

    cout << "Password baru: ";
    cin >> password;

    int pilihan;

    cout << "\nJenis akun:\n";
    cout << "1. User Biasa\n";
    cout << "2. Admin\n";
    cout << "Pilih: ";
    cin >> pilihan;

    if (pilihan == 1) {
        role = "user";
    }
    else if (pilihan == 2) {
        cout << "Masukkan password khusus admin: ";
        cin >> kodeAdmin;

        if (kodeAdmin != PASSWORD_ADMIN) {
            cout << "Password khusus admin salah!\n";
            return;
        }

        role = "admin";
    }
    else {
        cout << "Pilihan tidak valid!\n";
        return;
    }

    daftarAkun.push_back({username, password, role});

    cout << "\nAkun berhasil dibuat!\n";
    cout << "Username: " << username << "\n";
    cout << "Jenis akun: " << role << "\n";
}

// ==========================================
// 10. MENU USER
// ==========================================

void menuUser(const string& username) {
    int pilihan;

    do {
        bersihkanPeminjamanExpired();

        cout << "\n========== MENU USER ==========\n";
        cout << "Login sebagai: " << username << "\n";
        cout << "1. Cek & Cari Ruang Tersedia\n";
        cout << "2. Ajukan Peminjaman Ruang\n";
        cout << "3. Riwayat Peminjaman\n";
        cout << "4. Logout\n";
        cout << "Pilih menu: ";
        cin >> pilihan;

        switch (pilihan) {
            case 1:
                tampilkanDanCariKelasKosong();
                break;

            case 2:
                ajukanPeminjaman(username);
                break;

            case 3:
                riwayatPeminjaman(username);
                break;

            case 4:
                cout << "Berhasil logout!\n";
                break;

            default:
                cout << "Pilihan tidak valid!\n";
        }

    } while (pilihan != 4);
}

// ==========================================
// 11. MENU ADMIN
// ==========================================

void menuAdmin(const string& username) {
    int pilihan;

    do {
        bersihkanPeminjamanExpired();

        cout << "\n========== MENU ADMIN ==========\n";
        cout << "Login sebagai: " << username << "\n";
        cout << "1. Persetujuan Pinjaman\n";
        cout << "2. Logout\n";
        cout << "Pilih menu: ";
        cin >> pilihan;

        switch (pilihan) {
            case 1:
                permohonanPeminjaman();
                break;

            case 2:
                cout << "Berhasil logout!\n";
                break;

            default:
                cout << "Pilihan tidak valid!\n";
        }

    } while (pilihan != 2);
}

// ==========================================
// 12. PROGRAM UTAMA
// ==========================================

int main() {
    int pilihan;

    do {
        bersihkanPeminjamanExpired();

        cout << "\n================================\n";
        cout << "       A.R.C ROOM SYSTEM        \n";
        cout << "================================\n";
        cout << "Waktu Sistem : " << formatTanggalWaktu(waktuSekarang()) << " WIB\n";
        cout << "--------------------------------\n";
        cout << "1. Login\n";
        cout << "2. Tambah Akun\n";
        cout << "3. Uji Coba Waktu (Simulasi)\n";
        cout << "4. Keluar Program\n";
        cout << "Pilih menu: ";
        cin >> pilihan;

        switch (pilihan) {
            case 1: {
                string userAktif;
                int hasilLogin = login(userAktif);

                if (hasilLogin == 1) {
                    menuUser(userAktif);
                }
                else if (hasilLogin == 2) {
                    menuAdmin(userAktif);
                }

                break;
            }

            case 2:
                tambahAkun();
                break;

            case 3:
                menuUjiCobaWaktu();
                break;

            case 4:
                cout << "\nTerima kasih telah menggunakan ARC!\n";
                break;

            default:
                cout << "Pilihan tidak valid!\n";
        }

    } while (pilihan != 4);

    return 0;
}