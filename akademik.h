#ifndef AKADEMIK_H
#define AKADEMIK_H

#include <iostream>
#include <vector>
#include <list>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <stdexcept>
#include <iomanip>
#include <limits>
using namespace std;

struct MataKuliah {
    string kode;
    string nama;
    int sks;
};

struct Mahasiswa {
    string nim;
    string nama;
    bool aktif;
    vector<MataKuliah> mataKuliah;
    vector<double> nilai;
    list<string> historiPerubahan;
};

class MahasiswaTidakDitemukan : public exception {
    string pesan;
public:
    MahasiswaTidakDitemukan(const string& nim);
    const char* what() const noexcept override;
};

class NilaiTidakValid : public exception {
    string pesan;
public:
    NilaiTidakValid(double n);
    const char* what() const noexcept override;
};

class NIMDuplikat : public exception {
    string pesan;
public:
    NIMDuplikat(const string& nim);
    const char* what() const noexcept override;
};

class FileError : public exception {
    string pesan;
public:
    FileError(const string& namaFile);
    const char* what() const noexcept override;
};

namespace Utils {
inline bool lulusAtauTidak(double nilai);
inline void cetakGaris(char c = '=', int panjang = 60);
string konversiGrade(double nilai);
double hitungRataRata(const vector<double>& nilai);
}

namespace Akademik {
extern vector<Mahasiswa> dataMahasiswa;
void tambahMahasiswa(const string& nim, const string& nama, bool aktif = true);
Mahasiswa* findByNIM(const string& nim);
void editNama(Mahasiswa& mhs, const string& namaBaru);
void inputNilai(Mahasiswa& mhs, const MataKuliah& mk, double nilaiInput);
double hitungRataRata(const Mahasiswa& mhs);
string tentukanGrade(const Mahasiswa& mhs);
}

template <typename T, typename Pred>
T* cariData(vector<T>& data, Pred predicate) {
    auto it = find_if(data.begin(), data.end(), predicate);
    if (it != data.end()) return &(*it);
    return nullptr;
}

void tampilkanNilai(const Mahasiswa& mhs);
void tampilkanNilai(const vector<Mahasiswa>& daftar);

namespace Laporan {
void tampilkanRanking();
void tampilkanHistori(const Mahasiswa& mhs);
void exportRanking(const string& namaFile = "laporan_nilai.txt");
void simpanLog(const string& nim, const string& pesan);
}

void simpanKeFile(const string& namaFile = "data_mahasiswa.csv");
void loadDariFile(const string& namaFile = "data_mahasiswa.csv");
void inisialisasiDataDummy();
void tampilkanStatistik();
void clearInput();
int inputPilihan(int min, int max);

#endif // AKADEMIK_H