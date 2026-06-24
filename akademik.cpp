#include "akademik.h"

// ============================================================
//  IMPLEMENTASI EXCEPTION
// ============================================================
MahasiswaTidakDitemukan::MahasiswaTidakDitemukan(const string& nim)
    : pesan("Mahasiswa dengan NIM " + nim + " tidak ditemukan.") {}
const char* MahasiswaTidakDitemukan::what() const noexcept { return pesan.c_str(); }

NilaiTidakValid::NilaiTidakValid(double n)
    : pesan("Nilai " + to_string(n) + " tidak valid (harus 0-100).") {}
const char* NilaiTidakValid::what() const noexcept { return pesan.c_str(); }

NIMDuplikat::NIMDuplikat(const string& nim)
    : pesan("NIM " + nim + " sudah terdaftar.") {}
const char* NIMDuplikat::what() const noexcept { return pesan.c_str(); }

FileError::FileError(const string& namaFile)
    : pesan("Gagal membuka file: " + namaFile) {}
const char* FileError::what() const noexcept { return pesan.c_str(); }

// ============================================================
//  NAMESPACE UTILS
// ============================================================
namespace Utils {
inline bool lulusAtauTidak(double nilai) { return nilai >= 60.0; }
inline void cetakGaris(char c, int panjang) { cout << string(panjang, c) << "\n"; }

string konversiGrade(double nilai) {
    if (nilai >= 85) return "A";
    else if (nilai >= 75) return "B+";
    else if (nilai >= 70) return "B";
    else if (nilai >= 65) return "C+";
    else if (nilai >= 60) return "C";
    else if (nilai >= 50) return "D";
    else return "E";
}

double hitungRataRata(const vector<double>& nilai) {
    if (nilai.empty()) return 0.0;
    double total = 0.0;
    for (auto it = nilai.begin(); it != nilai.end(); ++it) total += *it;
    return total / nilai.size();
}
}

// ============================================================
//  NAMESPACE AKADEMIK
// ============================================================
namespace Akademik {
vector<Mahasiswa> dataMahasiswa;

void tambahMahasiswa(const string& nim, const string& nama, bool aktif) {
    auto it = find_if(dataMahasiswa.begin(), dataMahasiswa.end(),
                      [&nim](const Mahasiswa& m) { return m.nim == nim; });
    if (it != dataMahasiswa.end()) throw NIMDuplikat(nim);

    Mahasiswa mhs;
    mhs.nim   = nim;
    mhs.nama  = nama;
    mhs.aktif = aktif;
    dataMahasiswa.push_back(mhs);
    cout << "Mahasiswa " << nama << " berhasil ditambahkan.\n";
}

Mahasiswa* findByNIM(const string& nim) {
    for (auto& m : dataMahasiswa)
        if (m.nim == nim) return &m;
    return nullptr;
}

void editNama(Mahasiswa& mhs, const string& namaBaru) {
    string log = "[EDIT] Nama diubah: " + mhs.nama + " -> " + namaBaru;
    mhs.historiPerubahan.push_back(log);
    mhs.nama = namaBaru;
}

void inputNilai(Mahasiswa& mhs, const MataKuliah& mk, double nilaiInput) {
    if (nilaiInput < 0 || nilaiInput > 100) throw NilaiTidakValid(nilaiInput);

    for (size_t i = 0; i < mhs.mataKuliah.size(); ++i) {
        if (mhs.mataKuliah[i].kode == mk.kode) {
            string log = "[EDIT] Nilai " + mk.nama +
                         " diubah: " + to_string(mhs.nilai[i]) +
                         " -> " + to_string(nilaiInput);
            mhs.historiPerubahan.push_back(log);
            mhs.nilai[i] = nilaiInput;
            cout << "Nilai berhasil diperbarui.\n";
            return;
        }
    }
    mhs.mataKuliah.push_back(mk);
    mhs.nilai.push_back(nilaiInput);
    string log = "[INPUT] Nilai " + mk.nama + ": " + to_string(nilaiInput);
    mhs.historiPerubahan.push_back(log);
    cout << "Nilai berhasil ditambahkan.\n";
}

double hitungRataRata(const Mahasiswa& mhs) {
    return Utils::hitungRataRata(mhs.nilai);
}

string tentukanGrade(const Mahasiswa& mhs) {
    return Utils::konversiGrade(hitungRataRata(mhs));
}
}

// ============================================================
//  IMPLEMENTASI tampilkanNilai (overloading)
// ============================================================
void tampilkanNilai(const Mahasiswa& mhs) {
    Utils::cetakGaris();
    cout << "NIM    : " << mhs.nim << "\n";
    cout << "Nama   : " << mhs.nama << "\n";
    cout << "Status : " << (mhs.aktif ? "Aktif" : "Tidak Aktif") << "\n";
    Utils::cetakGaris('-', 60);
    cout << left << setw(8) << "Kode"
         << setw(25) << "Mata Kuliah"
         << setw(5) << "SKS"
         << setw(8) << "Nilai"
         << setw(6) << "Grade" << "\n";
    Utils::cetakGaris('-', 60);

    for (size_t i = 0; i < mhs.mataKuliah.size(); ++i) {
        cout << left << setw(8) << mhs.mataKuliah[i].kode
             << setw(25) << mhs.mataKuliah[i].nama
             << setw(5) << mhs.mataKuliah[i].sks
             << setw(8) << fixed << setprecision(1) << mhs.nilai[i]
             << setw(6) << Utils::konversiGrade(mhs.nilai[i]) << "\n";
    }

    Utils::cetakGaris('-', 60);
    double rata = Akademik::hitungRataRata(mhs);
    cout << "Rata-rata : " << fixed << setprecision(2) << rata << "\n";
    cout << "Grade     : " << Utils::konversiGrade(rata) << "\n";
    cout << "Status    : " << (Utils::lulusAtauTidak(rata) ? "LULUS" : "TIDAK LULUS") << "\n";
    Utils::cetakGaris();
}

void tampilkanNilai(const vector<Mahasiswa>& daftar) {
    if (daftar.empty()) {
        cout << "Tidak ada data mahasiswa.\n";
        return;
    }
    for (auto it = daftar.begin(); it != daftar.end(); ++it)
        tampilkanNilai(*it);
}

// ============================================================
//  NAMESPACE LAPORAN
// ============================================================
namespace Laporan {
void tampilkanRanking() {
    if (Akademik::dataMahasiswa.empty()) {
        cout << "Tidak ada data mahasiswa.\n";
        return;
    }
    vector<Mahasiswa> sorted = Akademik::dataMahasiswa;
    sort(sorted.begin(), sorted.end(), [](const Mahasiswa& a, const Mahasiswa& b) {
        return Akademik::hitungRataRata(a) > Akademik::hitungRataRata(b);
    });

    Utils::cetakGaris();
    cout << left << setw(5) << "Rank"
         << setw(15) << "NIM"
         << setw(25) << "Nama"
         << setw(10) << "Rata-rata"
         << setw(6) << "Grade" << "\n";
    Utils::cetakGaris('-', 60);

    int rank = 1;
    for (auto it = sorted.begin(); it != sorted.end(); ++it) {
        double rata = Akademik::hitungRataRata(*it);
        cout << left << setw(5) << rank++
             << setw(15) << it->nim
             << setw(25) << it->nama
             << setw(10) << fixed << setprecision(2) << rata
             << setw(6) << Utils::konversiGrade(rata) << "\n";
    }
    Utils::cetakGaris();
}

void tampilkanHistori(const Mahasiswa& mhs) {
    cout << "Histori - " << mhs.nama << " (" << mhs.nim << ")\n";
    Utils::cetakGaris('-', 60);
    if (mhs.historiPerubahan.empty()) {
        cout << "Tidak ada histori perubahan.\n";
        return;
    }
    for (auto it = mhs.historiPerubahan.rbegin(); it != mhs.historiPerubahan.rend(); ++it)
        cout << *it << "\n";
    Utils::cetakGaris('-', 60);
}

void exportRanking(const string& namaFile) {
    ofstream file(namaFile);
    if (!file.is_open()) throw FileError(namaFile);

    vector<Mahasiswa> sorted = Akademik::dataMahasiswa;
    sort(sorted.begin(), sorted.end(), [](const Mahasiswa& a, const Mahasiswa& b) {
        return Akademik::hitungRataRata(a) > Akademik::hitungRataRata(b);
    });

    file << "LAPORAN RANKING NILAI MAHASISWA\n";
    file << string(60, '=') << "\n";
    file << left << setw(5) << "Rank"
         << setw(15) << "NIM"
         << setw(25) << "Nama"
         << setw(10) << "Rata-rata"
         << setw(6) << "Grade" << "\n";
    file << string(60, '-') << "\n";

    int rank = 1;
    for (auto it = sorted.begin(); it != sorted.end(); ++it) {
        double rata = Akademik::hitungRataRata(*it);
        file << left << setw(5) << rank++
             << setw(15) << it->nim
             << setw(25) << it->nama
             << setw(10) << fixed << setprecision(2) << rata
             << setw(6) << Utils::konversiGrade(rata) << "\n";
    }

    file << string(60, '=') << "\n";

    int jumlahLulus = count_if(sorted.begin(), sorted.end(), [](const Mahasiswa& m) {
        return Utils::lulusAtauTidak(Akademik::hitungRataRata(m));
    });
    int jumlahGradeA = count_if(sorted.begin(), sorted.end(), [](const Mahasiswa& m) {
        return Utils::konversiGrade(Akademik::hitungRataRata(m)) == "A";
    });

    file << "Total Mahasiswa : " << sorted.size() << "\n";
    file << "Lulus           : " << jumlahLulus << "\n";
    file << "Tidak Lulus     : " << (sorted.size() - jumlahLulus) << "\n";
    file << "Grade A         : " << jumlahGradeA << "\n";
    file.close();
    cout << "Laporan berhasil diekspor ke " << namaFile << "\n";
}

void simpanLog(const string& nim, const string& pesan) {
    ofstream file("log_perubahan.txt", ios::app);
    if (!file.is_open()) throw FileError("log_perubahan.txt");
    file << "[" << nim << "] " << pesan << "\n";
    file.close();
}
}

// ============================================================
//  FILE HANDLING
// ============================================================
void simpanKeFile(const string& namaFile) {
    ofstream file(namaFile);
    if (!file.is_open()) throw FileError(namaFile);

    for (const auto& mhs : Akademik::dataMahasiswa) {
        file << mhs.nim << ";" << mhs.nama << ";" << (mhs.aktif ? 1 : 0) << "\n";
        for (size_t i = 0; i < mhs.mataKuliah.size(); ++i) {
            file << "MK;" << mhs.mataKuliah[i].kode << ";"
                 << mhs.mataKuliah[i].nama << ";"
                 << mhs.mataKuliah[i].sks << ";"
                 << mhs.nilai[i] << "\n";
        }
        for (auto it = mhs.historiPerubahan.begin(); it != mhs.historiPerubahan.end(); ++it) {
            file << "LOG;" << *it << "\n";
        }
        file << "---\n";
    }
    file.close();
    cout << "Data berhasil disimpan ke " << namaFile << "\n";
}

void loadDariFile(const string& namaFile) {
    ifstream file(namaFile);
    if (!file.is_open()) throw FileError(namaFile);

    Akademik::dataMahasiswa.clear();
    string baris;
    Mahasiswa* current = nullptr;

    while (getline(file, baris)) {
        if (baris == "---") {
            current = nullptr;
            continue;
        }
        stringstream ss(baris);
        string token;
        vector<string> tokens;
        while (getline(ss, token, ';')) tokens.push_back(token);
        if (tokens.empty()) continue;

        if (tokens[0] == "MK" && current && tokens.size() == 5) {
            MataKuliah mk;
            mk.kode = tokens[1];
            mk.nama = tokens[2];
            mk.sks  = stoi(tokens[3]);
            current->mataKuliah.push_back(mk);
            current->nilai.push_back(stod(tokens[4]));
        } else if (tokens[0] == "LOG" && current && tokens.size() >= 2) {
            current->historiPerubahan.push_back(tokens[1]);
        } else if (tokens.size() == 3) {
            Mahasiswa mhs;
            mhs.nim   = tokens[0];
            mhs.nama  = tokens[1];
            mhs.aktif = (tokens[2] == "1");
            Akademik::dataMahasiswa.push_back(mhs);
            current = &Akademik::dataMahasiswa.back();
        }
    }
    file.close();
    cout << "Data berhasil dimuat dari " << namaFile << "\n";
}

// ============================================================
//  DATA DUMMY
// ============================================================
void inisialisasiDataDummy() {
    struct DataDummy {
        string nim, nama;
        vector<double> nilai;
    };

    vector<MataKuliah> mk = {
        {"IF101", "Algoritma & Pemrograman", 3},
        {"IF102", "Struktur Data",           3},
        {"IF103", "Basis Data",              3},
        {"IF104", "Jaringan Komputer",       2},
        {"IF105", "Matematika Diskrit",      2}
    };

    vector<DataDummy> dummy = {
        {"2024001", "Andi Pratama",       {88, 82, 90, 75, 85}},
        {"2024002", "Budi Santoso",       {70, 65, 72, 68, 60}},
        {"2024003", "Citra Dewi",         {95, 91, 93, 88, 92}},
        {"2024004", "Deni Kurniawan",     {55, 60, 58, 50, 52}},
        {"2024005", "Eka Putri",          {78, 80, 75, 82, 79}},
        {"2024006", "Fajar Ramadhan",     {62, 58, 65, 60, 55}},
        {"2024007", "Gita Maharani",      {85, 88, 84, 90, 87}},
        {"2024008", "Hendra Wijaya",      {45, 50, 48, 42, 46}},
        {"2024009", "Indah Lestari",      {90, 93, 88, 95, 91}},
        {"2024010", "Joko Susilo",        {72, 68, 74, 70, 65}},
        {"2024011", "Kartika Sari",       {80, 77, 83, 78, 81}},
        {"2024012", "Lukman Hakim",       {58, 55, 60, 52, 57}},
        {"2024013", "Maya Anggraini",     {87, 84, 89, 86, 88}},
        {"2024014", "Nando Saputra",      {65, 70, 63, 68, 66}},
        {"2024015", "Okta Fitriani",      {92, 89, 94, 91, 93}},
        {"2024016", "Prabowo Adi",        {48, 52, 45, 50, 47}},
        {"2024017", "Qori Amelia",        {76, 79, 73, 77, 75}},
        {"2024018", "Rizky Firmansyah",   {83, 86, 81, 84, 82}},
        {"2024019", "Sari Wulandari",     {69, 65, 71, 67, 63}},
        {"2024020", "Teguh Prasetyo",     {91, 88, 90, 93, 89}},
        {"2510511086", "Darius Nainggolan", {99, 99, 99, 99, 99}}
    };

    for (const auto& d : dummy) {
        Mahasiswa mhs;
        mhs.nim   = d.nim;
        mhs.nama  = d.nama;
        mhs.aktif = true;
        for (size_t i = 0; i < mk.size(); ++i) {
            mhs.mataKuliah.push_back(mk[i]);
            mhs.nilai.push_back(d.nilai[i]);
            mhs.historiPerubahan.push_back(
                "[INIT] Nilai awal " + mk[i].nama + ": " + to_string(d.nilai[i])
                );
        }
        Akademik::dataMahasiswa.push_back(mhs);
    }
    cout << "Data dummy 20 mahasiswa berhasil dimuat.\n";
}

// ============================================================
//  STATISTIK (console version)
// ============================================================
void tampilkanStatistik() {
    auto& data = Akademik::dataMahasiswa;
    if (data.empty()) { cout << "Tidak ada data.\n"; return; }

    int lulus = count_if(data.begin(), data.end(), [](const Mahasiswa& m) {
        return Utils::lulusAtauTidak(Akademik::hitungRataRata(m));
    });
    int gradeA = count_if(data.begin(), data.end(), [](const Mahasiswa& m) {
        return Utils::konversiGrade(Akademik::hitungRataRata(m)) == "A";
    });

    Utils::cetakGaris();
    cout << "STATISTIK KELAS\n";
    Utils::cetakGaris('-', 60);
    cout << "Total Mahasiswa : " << data.size() << "\n";
    cout << "Lulus           : " << lulus << "\n";
    cout << "Tidak Lulus     : " << (int)data.size() - lulus << "\n";
    cout << "Grade A         : " << gradeA << "\n";
    Utils::cetakGaris();
}

// ============================================================
//  MENU HELPERS
// ============================================================
void clearInput() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int inputPilihan(int min, int max) {
    int pilihan;
    while (!(cin >> pilihan) || pilihan < min || pilihan > max) {
        cout << "Input tidak valid. Masukkan angka " << min << "-" << max << ": ";
        cin.clear();
        clearInput();
    }
    return pilihan;
}