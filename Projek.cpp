
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <limits>
#include <ctime>
#include <sstream>
#include <algorithm>

using namespace std;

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
};

struct Peminjaman {
    string namaPeminjam;
    string namaKelas;
    string keperluan;

    long long waktuMulai;
    long long waktuTutup;

    StatusPinjam status;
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
    {"Ruang B11 101"},
    {"Ruang B11 102"},
    {"Ruang B11 103"},
    {"Ruang B11 104"},
    {"Ruang B11 105"},
    {"Ruang B11 201"},
    {"Ruang B11 202"},
    {"Ruang B11 203"},
    {"Ruang B11 204"},
    {"Ruang B11 205"},
    {"Ruang B12 101"},
    {"Ruang B12 102"},
    {"Ruang B12 103"},
    {"Ruang B12 104"},
    {"Ruang B12 105"},
    {"Ruang B12 201"},
    {"Ruang B12 202"},
    {"Ruang B12 203"},
    {"Ruang B12 204"},
    {"Ruang B12 205"},
    {"Aula B12"}
};

vector<Peminjaman> daftarPinjam;

vector<Akun> daftarAkun = {
    {"rafael", "123456", "user"},
    {"admin", "admin123", "admin"}
};

const string PASSWORD_ADMIN = "123321";

// WIB = UTC + 7 jam
const long long OFFSET_WIB = 7 * 3600;

long long offsetSimulasiDetik = 0;

// ==========================================
// 3. FUNGSI INPUT
// ==========================================

int bacaInt(string pesan) {
    int nilai;

    cout << pesan;

    while (!(cin >> nilai)) {
        cout << "Input harus berupa angka!\n";

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << pesan;
    }

    return nilai;
}

void bersihkanInput() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// ==========================================
// 4. SISTEM WAKTU
// ==========================================

// Mengambil waktu sekarang dalam WIB
long long waktuSekarang() {
    return static_cast<long long>(time(nullptr))
           + OFFSET_WIB
           + offsetSimulasiDetik;
}

// Konversi tanggal ke jumlah hari sejak 1970
long long hariSejakEpoch(int tahun, int bulan, int hari) {
    tahun -= bulan <= 2;

    const int era =
        (tahun >= 0 ? tahun : tahun - 399) / 400;

    const unsigned yoe =
        static_cast<unsigned>(tahun - era * 400);

    const unsigned doy =
        (153 * (bulan + (bulan > 2 ? -3 : 9)) + 2)
        / 5 + hari - 1;

    const unsigned doe =
        yoe * 365 + yoe / 4 - yoe / 100 + doy;

    return era * 146097LL
           + static_cast<long long>(doe)
           - 719468LL;
}

bool tahunKabisat(int tahun) {
    return (tahun % 4 == 0 && tahun % 100 != 0)
           || tahun % 400 == 0;
}

int jumlahHariBulan(int tahun, int bulan) {
    if (bulan == 2) {
        return tahunKabisat(tahun) ? 29 : 28;
    }

    if (bulan == 4 || bulan == 6 ||
        bulan == 9 || bulan == 11) {
        return 30;
    }

    return 31;
}

// ==========================================
// 5. VALIDASI TANGGAL DAN JAM
// ==========================================

bool parseTanggal(
    string tanggal,
    int& tahun,
    int& bulan,
    int& hari
) {
    if (tanggal.length() != 10 ||
        tanggal[4] != '-' ||
        tanggal[7] != '-') {
        return false;
    }

    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;

        if (tanggal[i] < '0' || tanggal[i] > '9') {
            return false;
        }
    }

    tahun = stoi(tanggal.substr(0, 4));
    bulan = stoi(tanggal.substr(5, 2));
    hari = stoi(tanggal.substr(8, 2));

    if (tahun < 1970 || bulan < 1 || bulan > 12) {
        return false;
    }

    return hari >= 1 &&
           hari <= jumlahHariBulan(tahun, bulan);
}

bool parseJam(
    string jamInput,
    int& jam,
    int& menit
) {
    if (jamInput.length() != 5 ||
        jamInput[2] != ':') {
        return false;
    }

    for (int i = 0; i < 5; i++) {
        if (i == 2) continue;

        if (jamInput[i] < '0' || jamInput[i] > '9') {
            return false;
        }
    }

    jam = stoi(jamInput.substr(0, 2));
    menit = stoi(jamInput.substr(3, 2));

    return jam >= 0 && jam <= 23 &&
           menit >= 0 && menit <= 59;
}

// Menggabungkan tanggal dan jam menjadi detik
long long buatWaktu(
    int tahun,
    int bulan,
    int hari,
    int jam,
    int menit
) {
    return hariSejakEpoch(tahun, bulan, hari) * 86400LL
           + jam * 3600LL
           + menit * 60LL;
}

// ==========================================
// 6. FORMAT TANGGAL DAN WAKTU
// ==========================================

string formatWaktu(long long waktu) {
    time_t waktuT = static_cast<time_t>(waktu);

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

string formatTanggal(long long waktu) {
    time_t waktuT = static_cast<time_t>(waktu);

    tm waktuTm = {};

#if defined(_WIN32) || defined(_WIN64)
    gmtime_s(&waktuTm, &waktuT);
#else
    gmtime_r(&waktuT, &waktuTm);
#endif

    ostringstream oss;

    oss << put_time(&waktuTm, "%Y-%m-%d");

    return oss.str();
}

string formatJam(long long waktu) {
    time_t waktuT = static_cast<time_t>(waktu);

    tm waktuTm = {};

#if defined(_WIN32) || defined(_WIN64)
    gmtime_s(&waktuTm, &waktuT);
#else
    gmtime_r(&waktuT, &waktuTm);
#endif

    ostringstream oss;

    oss << put_time(&waktuTm, "%H:%M");

    return oss.str();
}

// ==========================================
// 7. SISTEM DETEKSI BENTROK
// ==========================================

// Memeriksa apakah dua jadwal saling bertabrakan
bool jadwalBentrok(
    const Peminjaman& a,
    const Peminjaman& b
) {
    if (a.namaKelas != b.namaKelas) {
        return false;
    }

    if (formatTanggal(a.waktuMulai) !=
        formatTanggal(b.waktuMulai)) {
        return false;
    }

    return a.waktuMulai < b.waktuTutup &&
           b.waktuMulai < a.waktuTutup;
}

// Memeriksa bentrok dengan peminjaman yang sudah ACC
bool bentrokDenganDisetujui(
    const Peminjaman& peminjaman,
    int indeksDiabaikan = -1
) {
    for (size_t i = 0; i < daftarPinjam.size(); i++) {

        if (static_cast<int>(i) == indeksDiabaikan) {
            continue;
        }

        if (daftarPinjam[i].status != DISETUJUI) {
            continue;
        }

        if (jadwalBentrok(peminjaman, daftarPinjam[i])) {
            return true;
        }
    }

    return false;
}

// ==========================================
// 8. STATUS PEMINJAMAN
// ==========================================

string statusKeString(const Peminjaman& p) {

    if (p.status == MENUNGGU) {
        return "Menunggu";
    }

    if (p.status == DITOLAK) {
        return "Ditolak";
    }

    if (waktuSekarang() >= p.waktuTutup) {
        return "Selesai";
    }

    if (waktuSekarang() >= p.waktuMulai) {
        return "Digunakan";
    }

    return "Disetujui";
}

// ==========================================
// 9. CEK RUANGAN SEDANG DIGUNAKAN
// ==========================================

bool ruanganSedangDipakai(string namaRuang) {

    long long sekarang = waktuSekarang();

    for (size_t i = 0; i < daftarPinjam.size(); i++) {

        if (daftarPinjam[i].namaKelas == namaRuang &&
            daftarPinjam[i].status == DISETUJUI) {

            if (sekarang >= daftarPinjam[i].waktuMulai &&
                sekarang < daftarPinjam[i].waktuTutup) {

                return true;
            }
        }
    }

    return false;
}

// ==========================================
// 10. CEK RUANGAN TERSEDIA
// ==========================================

void tampilkanDanCariKelasKosong() {

    sort(
        daftarKelas.begin(),
        daftarKelas.end(),
        [](const Kelas& a, const Kelas& b) {
            return a.namaKelas < b.namaKelas;
        }
    );

    int halaman = 0;
    const int jumlahPerHalaman = 5;

    int pilihan;

    do {
        int totalHalaman =
            (daftarKelas.size() + jumlahPerHalaman - 1)
            / jumlahPerHalaman;

        cout << "\n========== DAFTAR RUANGAN ==========\n";

        cout << "Waktu sekarang: "
             << formatWaktu(waktuSekarang()) << " WIB\n";

        cout << "Halaman " << halaman + 1
             << " dari " << totalHalaman << "\n\n";

        cout << left
             << setw(5) << "No"
             << setw(22) << "Nama Ruangan"
             << "Status\n";

        cout << string(45, '-') << endl;

        int awal = halaman * jumlahPerHalaman;

        int akhir = min(
            awal + jumlahPerHalaman,
            static_cast<int>(daftarKelas.size())
        );

        for (int i = awal; i < akhir; i++) {

            bool dipakai =
                ruanganSedangDipakai(
                    daftarKelas[i].namaKelas
                );

            cout << left
                 << setw(5) << i + 1
                 << setw(22) << daftarKelas[i].namaKelas
                 << (dipakai ? "Sedang Digunakan" : "Kosong")
                 << endl;
        }

        cout << string(45, '-') << endl;

        cout << "1. Halaman Berikutnya\n";
        cout << "2. Halaman Sebelumnya\n";
        cout << "3. Cari Ruangan\n";
        cout << "0. Kembali\n";

        pilihan = bacaInt("Pilih: ");

        if (pilihan == 1) {

            if (halaman < totalHalaman - 1) {
                halaman++;
            } else {
                cout << "Sudah halaman terakhir!\n";
            }

        } else if (pilihan == 2) {

            if (halaman > 0) {
                halaman--;
            } else {
                cout << "Sudah halaman pertama!\n";
            }

        } else if (pilihan == 3) {

            string kataKunci;

            cout << "Masukkan nama ruangan: ";
            cin >> ws;
            getline(cin, kataKunci);

            bool ketemu = false;

            cout << "\nHASIL PENCARIAN:\n";

            for (size_t i = 0; i < daftarKelas.size(); i++) {

                if (daftarKelas[i].namaKelas.find(kataKunci)
                    != string::npos) {

                    bool dipakai =
                        ruanganSedangDipakai(
                            daftarKelas[i].namaKelas
                        );

                    cout << "- "
                         << daftarKelas[i].namaKelas
                         << " ["
                         << (dipakai ? "DIGUNAKAN" : "KOSONG")
                         << "]\n";

                    ketemu = true;
                }
            }

            if (!ketemu) {
                cout << "Ruangan tidak ditemukan!\n";
            }
        }

    } while (pilihan != 0);
}

// ==========================================
// 11. AJUKAN PEMINJAMAN
// ==========================================

void ajukanPeminjaman(const string& username) {

    cout << "\n========== AJUKAN PEMINJAMAN ==========\n";

    cout << "Waktu sistem: "
         << formatWaktu(waktuSekarang()) << " WIB\n\n";

    cout << "DAFTAR RUANGAN:\n";

    for (size_t i = 0; i < daftarKelas.size(); i++) {

        bool dipakai =
            ruanganSedangDipakai(daftarKelas[i].namaKelas);

        cout << i + 1 << ". "
             << daftarKelas[i].namaKelas
             << " - "
             << (dipakai ? "Sedang Digunakan" : "Kosong")
             << endl;
    }

    int pilih = bacaInt("\nPilih nomor ruangan (0 batal): ");

    if (pilih == 0) return;

    if (pilih < 1 ||
        pilih > static_cast<int>(daftarKelas.size())) {

        cout << "Pilihan tidak valid!\n";
        return;
    }

    string namaRuang = daftarKelas[pilih - 1].namaKelas;

    string keperluan;

    cout << "Keperluan peminjaman: ";
    cin >> ws;
    getline(cin, keperluan);

    // INPUT TANGGAL

    string tanggalInput;

    cout << "Tanggal peminjaman (YYYY-MM-DD): ";
    cin >> tanggalInput;

    int tahun, bulan, hari;

    if (!parseTanggal(
        tanggalInput,
        tahun,
        bulan,
        hari
    )) {
        cout << "Format tanggal tidak valid!\n";
        return;
    }

    // INPUT JAM BUKA

    string jamBukaInput;

    cout << "Jam ruangan dibuka (HH:MM): ";
    cin >> jamBukaInput;

    int jamBuka, menitBuka;

    if (!parseJam(
        jamBukaInput,
        jamBuka,
        menitBuka
    )) {
        cout << "Format jam buka tidak valid!\n";
        return;
    }

    // INPUT JAM TUTUP

    string jamTutupInput;

    cout << "Jam ruangan ditutup (HH:MM): ";
    cin >> jamTutupInput;

    int jamTutup, menitTutup;

    if (!parseJam(
        jamTutupInput,
        jamTutup,
        menitTutup
    )) {
        cout << "Format jam tutup tidak valid!\n";
        return;
    }

    long long mulai =
        buatWaktu(tahun, bulan, hari, jamBuka, menitBuka);

    long long tutup =
        buatWaktu(tahun, bulan, hari, jamTutup, menitTutup);

    // VALIDASI RENTANG JAM

    if (tutup <= mulai) {
        cout << "\n[GAGAL] Jam tutup harus lebih besar dari jam buka!\n";
        return;
    }

    // VALIDASI WAKTU

    if (mulai <= waktuSekarang()) {
        cout << "\n[GAGAL] Jadwal peminjaman sudah dimulai atau terlewati!\n";
        return;
    }

    // MEMBUAT DATA PEMINJAMAN

    Peminjaman dataBaru = {
        username,
        namaRuang,
        keperluan,
        mulai,
        tutup,
        MENUNGGU
    };

    // CEK BENTROK DENGAN JADWAL YANG SUDAH DISETUJUI

    if (bentrokDenganDisetujui(dataBaru)) {

        dataBaru.status = DITOLAK;

        daftarPinjam.push_back(dataBaru);

        cout << "\n[DITOLAK OTOMATIS]\n";
        cout << "Ruangan sudah memiliki jadwal peminjaman "
             << "yang bertabrakan.\n";

        return;
    }

    daftarPinjam.push_back(dataBaru);

    cout << "\n====================================\n";
    cout << "PERMOHONAN BERHASIL DIKIRIM!\n";
    cout << "====================================\n";

    cout << "Peminjam : " << username << endl;
    cout << "Ruangan  : " << namaRuang << endl;
    cout << "Tanggal  : " << formatTanggal(mulai) << endl;
    cout << "Jam Buka : " << formatJam(mulai) << endl;
    cout << "Jam Tutup: " << formatJam(tutup) << endl;
    cout << "Status   : Menunggu persetujuan admin\n";
}

// ==========================================
// 12. RIWAYAT PEMINJAMAN
// ==========================================

void riwayatPeminjaman(const string& username) {

    int pilihan;

    do {

        cout << "\n========== RIWAYAT PEMINJAMAN ==========\n";

        cout << "1. Semua Riwayat\n";
        cout << "2. Riwayat Disetujui\n";
        cout << "3. Riwayat Ditolak\n";
        cout << "4. Riwayat Menunggu\n";
        cout << "0. Kembali\n";

        pilihan = bacaInt("Pilih filter: ");

        if (pilihan == 0) break;

        if (pilihan < 1 || pilihan > 4) {
            cout << "Pilihan tidak valid!\n";
            continue;
        }

        cout << "\n========== HASIL RIWAYAT ==========\n";

        bool adaRiwayat = false;
        int nomor = 1;

        for (size_t i = 0; i < daftarPinjam.size(); i++) {

            Peminjaman& p = daftarPinjam[i];

            if (p.namaPeminjam != username) {
                continue;
            }

            bool sesuaiFilter = false;

            if (pilihan == 1) {
                sesuaiFilter = true;
            }
            else if (pilihan == 2 &&
                     p.status == DISETUJUI) {
                sesuaiFilter = true;
            }
            else if (pilihan == 3 &&
                     p.status == DITOLAK) {
                sesuaiFilter = true;
            }
            else if (pilihan == 4 &&
                     p.status == MENUNGGU) {
                sesuaiFilter = true;
            }

            if (!sesuaiFilter) continue;

            cout << "\nNomor      : " << nomor++;
            cout << "\nRuangan    : " << p.namaKelas;
            cout << "\nKeperluan  : " << p.keperluan;
            cout << "\nTanggal    : " << formatTanggal(p.waktuMulai);
            cout << "\nJam Buka   : " << formatJam(p.waktuMulai);
            cout << "\nJam Tutup  : " << formatJam(p.waktuTutup);
            cout << "\nStatus     : " << statusKeString(p);
            cout << "\n------------------------------------\n";

            adaRiwayat = true;
        }

        if (!adaRiwayat) {
            cout << "Tidak ada riwayat peminjaman.\n";
        }

    } while (pilihan != 0);
}

// ==========================================
// 13. ADMIN: PERSETUJUAN PEMINJAMAN
// ==========================================

void permohonanPeminjaman() {

    cout << "\n========== PERMOHONAN PEMINJAMAN ==========\n";

    vector<int> indeksMenunggu;

    for (size_t i = 0; i < daftarPinjam.size(); i++) {

        if (daftarPinjam[i].status == MENUNGGU) {

            indeksMenunggu.push_back(i);

            Peminjaman& p = daftarPinjam[i];

            cout << "\n" << indeksMenunggu.size()
                 << ". Peminjam : " << p.namaPeminjam;

            cout << "\n   Ruangan  : " << p.namaKelas;
            cout << "\n   Keperluan: " << p.keperluan;
            cout << "\n   Tanggal  : " << formatTanggal(p.waktuMulai);
            cout << "\n   Jam      : " << formatJam(p.waktuMulai)
                 << " - " << formatJam(p.waktuTutup);

            cout << "\n   Status   : Menunggu\n";
        }
    }

    if (indeksMenunggu.empty()) {
        cout << "Tidak ada permohonan aktif.\n";
        return;
    }

    int nomor = bacaInt("\nPilih nomor permohonan (0 batal): ");

    if (nomor == 0) return;

    if (nomor < 1 ||
        nomor > static_cast<int>(indeksMenunggu.size())) {

        cout << "Nomor tidak valid!\n";
        return;
    }

    int index = indeksMenunggu[nomor - 1];

    Peminjaman& dipilih = daftarPinjam[index];

    int keputusan;

    cout << "\n1. Terima (ACC)\n";
    cout << "2. Tolak\n";

    keputusan = bacaInt("Keputusan: ");

    if (keputusan == 1) {

        // CEK APAKAH JADWAL SUDAH LEWAT

        if (dipilih.waktuMulai <= waktuSekarang()) {

            dipilih.status = DITOLAK;

            cout << "\nJadwal sudah dimulai atau terlewati.\n";
            cout << "Permohonan otomatis ditolak.\n";

            return;
        }

        // CEK BENTROK DENGAN PEMINJAMAN ACC LAIN

        if (bentrokDenganDisetujui(dipilih, index)) {

            dipilih.status = DITOLAK;

            cout << "\nJadwal bertabrakan dengan peminjaman "
                 << "yang sudah disetujui.\n";

            cout << "Permohonan otomatis ditolak.\n";

            return;
        }

        // SETUJUI PEMINJAMAN

        dipilih.status = DISETUJUI;

        cout << "\nPeminjaman berhasil disetujui!\n";

        // AUTO-TOLAK PERMOHONAN LAIN YANG BENTROK

        int jumlahDitolak = 0;

        for (size_t i = 0; i < daftarPinjam.size(); i++) {

            if (static_cast<int>(i) == index) {
                continue;
            }

            if (daftarPinjam[i].status == MENUNGGU &&
                jadwalBentrok(dipilih, daftarPinjam[i])) {

                daftarPinjam[i].status = DITOLAK;

                jumlahDitolak++;

                cout << "Permohonan milik "
                     << daftarPinjam[i].namaPeminjam
                     << " otomatis ditolak karena jadwal bentrok.\n";
            }
        }

        cout << "\nTotal permohonan otomatis ditolak: "
             << jumlahDitolak << endl;

    }
    else if (keputusan == 2) {

        dipilih.status = DITOLAK;

        cout << "Peminjaman berhasil ditolak.\n";

    }
    else {

        cout << "Pilihan tidak valid!\n";
    }
}

// ==========================================
// 14. SIMULASI WAKTU
// ==========================================

void menuUjiCobaWaktu() {

    int pilihan;

    do {

        cout << "\n========== UJI COBA WAKTU ==========\n";

        cout << "Waktu sistem: "
             << formatWaktu(waktuSekarang())
             << " WIB\n";

        cout << "Offset simulasi: "
             << offsetSimulasiDetik << " detik\n";

        cout << "\n1. Majukan waktu +1 jam\n";
        cout << "2. Majukan waktu +1 hari\n";
        cout << "3. Reset waktu\n";
        cout << "4. Cek status semua ruangan\n";
        cout << "0. Kembali\n";

        pilihan = bacaInt("Pilih: ");

        if (pilihan == 1) {

            offsetSimulasiDetik += 3600;

            cout << "Waktu berhasil dimajukan 1 jam.\n";

        }
        else if (pilihan == 2) {

            offsetSimulasiDetik += 86400;

            cout << "Waktu berhasil dimajukan 1 hari.\n";

        }
        else if (pilihan == 3) {

            offsetSimulasiDetik = 0;

            cout << "Waktu kembali ke waktu asli.\n";

        }
        else if (pilihan == 4) {

            cout << "\nSTATUS RUANGAN:\n";

            for (size_t i = 0; i < daftarKelas.size(); i++) {

                cout << daftarKelas[i].namaKelas
                     << " : "
                     << (ruanganSedangDipakai(
                            daftarKelas[i].namaKelas
                        ) ? "Sedang Digunakan" : "Kosong")
                     << endl;
            }
        }

    } while (pilihan != 0);
}

// ==========================================
// 15. LOGIN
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

            userAktif = username;

            if (daftarAkun[i].role == "user") {

                cout << "Login berhasil sebagai User!\n";

                return 1;
            }

            if (daftarAkun[i].role == "admin") {

                cout << "Login berhasil sebagai Admin!\n";

                return 2;
            }
        }
    }

    cout << "Username atau password salah!\n";

    return 0;
}

// ==========================================
// 16. TAMBAH AKUN
// ==========================================

void tambahAkun() {

    string username, password;
    string kodeAdmin;
    string role;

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

    cout << "\n1. User Biasa\n";
    cout << "2. Admin\n";

    int pilihan = bacaInt("Pilih jenis akun: ");

    if (pilihan == 1) {

        role = "user";

    }
    else if (pilihan == 2) {

        cout << "Password khusus admin: ";
        cin >> kodeAdmin;

        if (kodeAdmin != PASSWORD_ADMIN) {

            cout << "Password admin salah!\n";

            return;
        }

        role = "admin";

    }
    else {

        cout << "Pilihan tidak valid!\n";

        return;
    }

    daftarAkun.push_back({
        username,
        password,
        role
    });

    cout << "\nAkun berhasil dibuat!\n";
    cout << "Username: " << username << endl;
    cout << "Role: " << role << endl;
}

// ==========================================
// 17. MENU USER
// ==========================================

void menuUser(const string& username) {

    int pilihan;

    do {

        cout << "\n========== MENU USER ==========\n";

        cout << "Login sebagai: " << username << endl;

        cout << "1. Cek & Cari Ruang Tersedia\n";
        cout << "2. Ajukan Peminjaman Ruang\n";
        cout << "3. Riwayat Peminjaman\n";
        cout << "4. Logout\n";

        pilihan = bacaInt("Pilih menu: ");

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
// 18. MENU ADMIN
// ==========================================

void menuAdmin(const string& username) {

    int pilihan;

    do {

        cout << "\n========== MENU ADMIN ==========\n";

        cout << "Login sebagai: " << username << endl;

        cout << "1. Persetujuan Pinjaman\n";
        cout << "2. Logout\n";

        pilihan = bacaInt("Pilih menu: ");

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
// 19. PROGRAM UTAMA
// ==========================================

int main() {

    int pilihan;

    do {

        cout << "\n====================================\n";
        cout << "          A.R.C ROOM SYSTEM         \n";
        cout << "====================================\n";

        cout << "Waktu Sistem: "
             << formatWaktu(waktuSekarang())
             << " WIB\n";

        cout << "------------------------------------\n";

        cout << "1. Login\n";
        cout << "2. Tambah Akun\n";
        cout << "3. Uji Coba Waktu (Simulasi)\n";
        cout << "4. Keluar Program\n";

        pilihan = bacaInt("Pilih menu: ");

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

                cout << "\nTerima kasih telah menggunakan A.R.C!\n";

                break;

            default:

                cout << "Pilihan tidak valid!\n";
        }

    } while (pilihan != 4);

    return 0;
}
