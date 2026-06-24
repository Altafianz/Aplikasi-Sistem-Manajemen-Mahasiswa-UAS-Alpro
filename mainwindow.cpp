#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QDateTime>
#include <QMenuBar>
#include <QApplication>
#include <QVBoxLayout>
#include <QLabel>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QChart>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    try {
        loadDariFile();
    } catch (...) {
        inisialisasiDataDummy();
    }

    muatSemuaMahasiswa();
    muatRanking();
    ui->tabWidget->setCurrentIndex(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ============================================================
//  SET LOGIN INFO
// ============================================================
void MainWindow::setLoginInfo(const QString &username, const QString &role)
{
    currentUsername = username;
    currentRole = role;
    loginTime = QDateTime::currentDateTime();

    QString statusMsg = QString("Login sebagai: %1 (%2) | Login pada: %3")
                            .arg(currentUsername)
                            .arg(currentRole)
                            .arg(loginTime.toString("dd-MM-yyyy hh:mm:ss"));
    statusBar()->showMessage(statusMsg, 5000);

    QMenu *menuFile = menuBar()->findChild<QMenu*>("menuFile");
    if (menuFile) {
        QAction *actionLogout = menuFile->findChild<QAction*>("actionLogout");
        if (!actionLogout) {
            menuFile->addSeparator();
            QAction *logoutAct = new QAction("Logout", this);
            logoutAct->setObjectName("actionLogout");
            connect(logoutAct, &QAction::triggered, this, &MainWindow::on_actionLogout_triggered);
            menuFile->addAction(logoutAct);
        }
    }
}

// ============================================================
//  MUAT DATA KE TABEL
// ============================================================
void MainWindow::muatSemuaMahasiswa()
{
    auto &data = Akademik::dataMahasiswa;
    ui->tableSemua->setRowCount(data.size());
    ui->tableSemua->setColumnCount(5);
    ui->tableSemua->setHorizontalHeaderLabels({"NIM", "Nama", "Aktif", "Rata-rata", "Grade"});
    for (int i = 0; i < (int)data.size(); ++i) {
        const auto &m = data[i];
        ui->tableSemua->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(m.nim)));
        ui->tableSemua->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(m.nama)));
        ui->tableSemua->setItem(i, 2, new QTableWidgetItem(m.aktif ? "Aktif" : "Tidak"));
        double rata = Akademik::hitungRataRata(m);
        ui->tableSemua->setItem(i, 3, new QTableWidgetItem(QString::number(rata, 'f', 2)));
        ui->tableSemua->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(Utils::konversiGrade(rata))));
    }
    ui->tableSemua->resizeColumnsToContents();
    if (data.size() > 0) {
        ui->tableSemua->selectRow(0);
        on_tableSemua_itemSelectionChanged();
    }
}

void MainWindow::muatRanking()
{
    auto data = Akademik::dataMahasiswa;
    sort(data.begin(), data.end(), [](const Mahasiswa& a, const Mahasiswa& b) {
        return Akademik::hitungRataRata(a) > Akademik::hitungRataRata(b);
    });

    ui->tableRanking->setRowCount(data.size());
    ui->tableRanking->setColumnCount(5);
    ui->tableRanking->setHorizontalHeaderLabels({"Rank", "NIM", "Nama", "Rata-rata", "Grade"});
    for (int i = 0; i < (int)data.size(); ++i) {
        const auto &m = data[i];
        double rata = Akademik::hitungRataRata(m);
        ui->tableRanking->setItem(i, 0, new QTableWidgetItem(QString::number(i+1)));
        ui->tableRanking->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(m.nim)));
        ui->tableRanking->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(m.nama)));
        ui->tableRanking->setItem(i, 3, new QTableWidgetItem(QString::number(rata, 'f', 2)));
        ui->tableRanking->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(Utils::konversiGrade(rata))));
    }
    ui->tableRanking->resizeColumnsToContents();
}

void MainWindow::muatDetailMahasiswa(const Mahasiswa& mhs)
{
    ui->labelNIMValue->setText(QString::fromStdString(mhs.nim));
    ui->labelNamaValue->setText(QString::fromStdString(mhs.nama));
    ui->labelStatusValue->setText(mhs.aktif ? "Aktif" : "Tidak Aktif");

    ui->tableNilai->setRowCount(mhs.mataKuliah.size());
    ui->tableNilai->setColumnCount(5);
    ui->tableNilai->setHorizontalHeaderLabels({"Kode", "Mata Kuliah", "SKS", "Nilai", "Grade"});
    for (size_t i = 0; i < mhs.mataKuliah.size(); ++i) {
        ui->tableNilai->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(mhs.mataKuliah[i].kode)));
        ui->tableNilai->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(mhs.mataKuliah[i].nama)));
        ui->tableNilai->setItem(i, 2, new QTableWidgetItem(QString::number(mhs.mataKuliah[i].sks)));
        ui->tableNilai->setItem(i, 3, new QTableWidgetItem(QString::number(mhs.nilai[i], 'f', 1)));
        ui->tableNilai->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(Utils::konversiGrade(mhs.nilai[i]))));
    }
    ui->tableNilai->resizeColumnsToContents();

    double rata = Akademik::hitungRataRata(mhs);
    ui->labelRataValue->setText(QString::number(rata, 'f', 2));
    ui->labelGradeValue->setText(QString::fromStdString(Utils::konversiGrade(rata)));
}

// ============================================================
//  STATISTIK DENGAN PIE CHART
// ============================================================
void MainWindow::muatStatistik()
{
    auto &data = Akademik::dataMahasiswa;
    if (data.empty()) {
        QMessageBox::information(this, "Info", "Tidak ada data mahasiswa.");
        return;
    }

    // Hitung data
    int lulus = 0, tidakLulus = 0;
    int gradeA=0, gradeBplus=0, gradeB=0, gradeCplus=0, gradeC=0, gradeD=0, gradeE=0;

    for (const auto &m : data) {
        double rata = Akademik::hitungRataRata(m);
        if (Utils::lulusAtauTidak(rata)) lulus++;
        else tidakLulus++;

        string g = Utils::konversiGrade(rata);
        if (g == "A") gradeA++;
        else if (g == "B+") gradeBplus++;
        else if (g == "B") gradeB++;
        else if (g == "C+") gradeCplus++;
        else if (g == "C") gradeC++;
        else if (g == "D") gradeD++;
        else if (g == "E") gradeE++;
    }

    // Buat container widget di tab Statistik jika belum ada
    QWidget *container = ui->tabStatistik->findChild<QWidget*>("statistikContainer");
    if (!container) {
        container = new QWidget(ui->tabStatistik);
        container->setObjectName("statistikContainer");
        QVBoxLayout *layout = new QVBoxLayout(container);
        if (!ui->tabStatistik->layout()) {
            ui->tabStatistik->setLayout(new QVBoxLayout);
        }
        ui->tabStatistik->layout()->addWidget(container);
    }

    QLayout *lay = container->layout();
    if (!lay) {
        lay = new QVBoxLayout(container);
        container->setLayout(lay);
    }
    // Hapus semua child widget di container
    while (lay->count() > 0) {
        QLayoutItem *item = lay->takeAt(0);
        if (item->widget()) delete item->widget();
        delete item;
    }

    // --- Pie Chart 1: Lulus vs Tidak Lulus ---
    QPieSeries *seriesLulus = new QPieSeries();
    seriesLulus->append("Lulus (" + QString::number(lulus) + ")", lulus);
    seriesLulus->append("Tidak Lulus (" + QString::number(tidakLulus) + ")", tidakLulus);
    seriesLulus->slices().at(0)->setColor(Qt::green);
    seriesLulus->slices().at(1)->setColor(Qt::red);

    QChart *chartLulus = new QChart();
    chartLulus->addSeries(seriesLulus);
    chartLulus->setTitle("Status Kelulusan");
    chartLulus->setAnimationOptions(QChart::SeriesAnimations);
    chartLulus->setTheme(QChart::ChartThemeLight);
    QChartView *viewLulus = new QChartView(chartLulus);
    viewLulus->setRenderHint(QPainter::Antialiasing);

    // --- Pie Chart 2: Distribusi Grade ---
    QPieSeries *seriesGrade = new QPieSeries();
    if (gradeA > 0) seriesGrade->append("A (" + QString::number(gradeA) + ")", gradeA);
    if (gradeBplus > 0) seriesGrade->append("B+ (" + QString::number(gradeBplus) + ")", gradeBplus);
    if (gradeB > 0) seriesGrade->append("B (" + QString::number(gradeB) + ")", gradeB);
    if (gradeCplus > 0) seriesGrade->append("C+ (" + QString::number(gradeCplus) + ")", gradeCplus);
    if (gradeC > 0) seriesGrade->append("C (" + QString::number(gradeC) + ")", gradeC);
    if (gradeD > 0) seriesGrade->append("D (" + QString::number(gradeD) + ")", gradeD);
    if (gradeE > 0) seriesGrade->append("E (" + QString::number(gradeE) + ")", gradeE);

    QList<QColor> colors = {Qt::blue, Qt::cyan, Qt::darkCyan, Qt::magenta, Qt::gray, Qt::darkRed, Qt::darkMagenta};
    for (int i=0; i<seriesGrade->slices().size() && i<colors.size(); ++i) {
        seriesGrade->slices().at(i)->setColor(colors.at(i));
    }

    QChart *chartGrade = new QChart();
    chartGrade->addSeries(seriesGrade);
    chartGrade->setTitle("Distribusi Grade");
    chartGrade->setAnimationOptions(QChart::SeriesAnimations);
    chartGrade->setTheme(QChart::ChartThemeLight);
    QChartView *viewGrade = new QChartView(chartGrade);
    viewGrade->setRenderHint(QPainter::Antialiasing);

    // --- Tambahkan ke container ---
    lay->addWidget(viewLulus);
    lay->addWidget(viewGrade);

    // Tambahkan info teks
    QLabel *info = new QLabel();
    info->setText(QString("Total Mahasiswa: %1\nLulus: %2, Tidak Lulus: %3")
                      .arg(data.size()).arg(lulus).arg(tidakLulus));
    lay->addWidget(info);

    ui->tabWidget->setCurrentIndex(2);
}

void MainWindow::tampilkanHistori(const Mahasiswa& mhs)
{
    QString teks = "Histori perubahan untuk " + QString::fromStdString(mhs.nama) + " (" +
                   QString::fromStdString(mhs.nim) + ")\n";
    teks += "----------------------------------------\n";
    if (mhs.historiPerubahan.empty()) {
        teks += "Tidak ada histori.\n";
    } else {
        for (auto it = mhs.historiPerubahan.rbegin(); it != mhs.historiPerubahan.rend(); ++it) {
            teks += QString::fromStdString(*it) + "\n";
        }
    }
    QMessageBox::information(this, "Histori Perubahan", teks);
}

// ============================================================
//  SLOT TOMBOL
// ============================================================
void MainWindow::on_btnTambahMahasiswa_clicked()
{
    bool ok;
    QString nim = QInputDialog::getText(this, "Tambah Mahasiswa", "NIM:", QLineEdit::Normal, "", &ok);
    if (!ok || nim.isEmpty()) return;
    QString nama = QInputDialog::getText(this, "Tambah Mahasiswa", "Nama:", QLineEdit::Normal, "", &ok);
    if (!ok || nama.isEmpty()) return;
    bool aktif = (QMessageBox::question(this, "Status", "Apakah mahasiswa aktif?",
                                        QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes);

    try {
        Akademik::tambahMahasiswa(nim.toStdString(), nama.toStdString(), aktif);
        muatSemuaMahasiswa();
        muatRanking();
        statusBar()->showMessage("Mahasiswa berhasil ditambahkan", 3000);
    } catch (const exception &e) {
        QMessageBox::warning(this, "Error", e.what());
    }
}

void MainWindow::on_btnEditNama_clicked()
{
    QString nim = ui->labelNIMValue->text();
    if (nim.isEmpty()) {
        QMessageBox::information(this, "Info", "Pilih mahasiswa terlebih dahulu.");
        return;
    }
    bool ok;
    QString namaBaru = QInputDialog::getText(this, "Edit Nama", "Nama baru:", QLineEdit::Normal, "", &ok);
    if (!ok || namaBaru.isEmpty()) return;

    Mahasiswa* mhs = Akademik::findByNIM(nim.toStdString());
    if (!mhs) {
        QMessageBox::warning(this, "Error", "Mahasiswa tidak ditemukan.");
        return;
    }
    try {
        Akademik::editNama(*mhs, namaBaru.toStdString());
        muatSemuaMahasiswa();
        muatRanking();
        muatDetailMahasiswa(*mhs);
        statusBar()->showMessage("Nama berhasil diubah", 3000);
    } catch (const exception &e) {
        QMessageBox::warning(this, "Error", e.what());
    }
}

void MainWindow::on_btnInputNilai_clicked()
{
    QString nim = ui->labelNIMValue->text();
    if (nim.isEmpty()) {
        QMessageBox::information(this, "Info", "Pilih mahasiswa terlebih dahulu.");
        return;
    }
    Mahasiswa* mhs = Akademik::findByNIM(nim.toStdString());
    if (!mhs) {
        QMessageBox::warning(this, "Error", "Mahasiswa tidak ditemukan.");
        return;
    }

    bool ok;
    QString kode = QInputDialog::getText(this, "Input Nilai", "Kode MK:", QLineEdit::Normal, "", &ok);
    if (!ok || kode.isEmpty()) return;
    QString namaMK = QInputDialog::getText(this, "Input Nilai", "Nama MK:", QLineEdit::Normal, "", &ok);
    if (!ok || namaMK.isEmpty()) return;
    int sks = QInputDialog::getInt(this, "Input Nilai", "SKS:", 2, 1, 6, 1, &ok);
    if (!ok) return;
    double nilai = QInputDialog::getDouble(this, "Input Nilai", "Nilai (0-100):", 0, 0, 100, 1, &ok);
    if (!ok) return;

    MataKuliah mk;
    mk.kode = kode.toStdString();
    mk.nama = namaMK.toStdString();
    mk.sks = sks;

    try {
        Akademik::inputNilai(*mhs, mk, nilai);
        Laporan::simpanLog(nim.toStdString(), "Input nilai " + mk.nama + ": " + to_string(nilai));
        muatSemuaMahasiswa();
        muatRanking();
        muatDetailMahasiswa(*mhs);
        statusBar()->showMessage("Nilai berhasil ditambahkan/diperbarui", 3000);
    } catch (const exception &e) {
        QMessageBox::warning(this, "Error", e.what());
    }
}

void MainWindow::on_btnHapusMahasiswa_clicked()
{
    QString nim = ui->labelNIMValue->text();
    if (nim.isEmpty()) {
        QMessageBox::information(this, "Info", "Pilih mahasiswa terlebih dahulu.");
        return;
    }
    int ret = QMessageBox::question(this, "Hapus Mahasiswa",
                                    "Yakin ingin menghapus mahasiswa dengan NIM " + nim + "?",
                                    QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes) return;

    auto it = find_if(Akademik::dataMahasiswa.begin(), Akademik::dataMahasiswa.end(),
                      [&nim](const Mahasiswa& m) { return m.nim == nim.toStdString(); });
    if (it != Akademik::dataMahasiswa.end()) {
        Akademik::dataMahasiswa.erase(it);
        muatSemuaMahasiswa();
        muatRanking();
        ui->labelNIMValue->clear();
        ui->labelNamaValue->clear();
        ui->labelStatusValue->clear();
        ui->tableNilai->setRowCount(0);
        ui->labelRataValue->clear();
        ui->labelGradeValue->clear();
        statusBar()->showMessage("Mahasiswa berhasil dihapus", 3000);
    } else {
        QMessageBox::warning(this, "Error", "Mahasiswa tidak ditemukan.");
    }
}

void MainWindow::on_btnRefresh_clicked()
{
    muatSemuaMahasiswa();
    muatRanking();
    int row = ui->tableSemua->currentRow();
    if (row >= 0) {
        QString nim = ui->tableSemua->item(row, 0)->text();
        Mahasiswa* mhs = Akademik::findByNIM(nim.toStdString());
        if (mhs) muatDetailMahasiswa(*mhs);
    }
    statusBar()->showMessage("Data diperbarui", 2000);
}

void MainWindow::on_btnExport_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Simpan Laporan Nilai",
                                                    "laporan_nilai.txt",
                                                    "Text Files (*.txt);;All Files (*)");
    if (fileName.isEmpty()) return;

    try {
        Laporan::exportRanking(fileName.toStdString());
        QMessageBox::information(this, "Export Berhasil",
                                 "Laporan berhasil disimpan di:\n" + fileName);
        statusBar()->showMessage("Laporan diekspor ke " + fileName, 3000);
    } catch (const exception &e) {
        QMessageBox::warning(this, "Error", e.what());
    }
}

void MainWindow::on_btnStatistik_clicked()
{
    muatStatistik();
}

void MainWindow::on_btnCari_clicked()
{
    QString kata = ui->lineCari->text().trimmed();
    if (kata.isEmpty()) {
        QMessageBox::information(this, "Info", "Masukkan kata kunci pencarian.");
        return;
    }
    int mode = ui->comboCari->currentIndex();
    ui->tableCari->setRowCount(0);
    ui->tableCari->setColumnCount(5);
    ui->tableCari->setHorizontalHeaderLabels({"NIM", "Nama", "Aktif", "Rata-rata", "Grade"});

    for (const auto &m : Akademik::dataMahasiswa) {
        bool cocok = false;
        if (mode == 0 && QString::fromStdString(m.nim).contains(kata, Qt::CaseInsensitive))
            cocok = true;
        else if (mode == 1 && QString::fromStdString(m.nama).contains(kata, Qt::CaseInsensitive))
            cocok = true;

        if (cocok) {
            int row = ui->tableCari->rowCount();
            ui->tableCari->insertRow(row);
            ui->tableCari->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(m.nim)));
            ui->tableCari->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(m.nama)));
            ui->tableCari->setItem(row, 2, new QTableWidgetItem(m.aktif ? "Aktif" : "Tidak"));
            double rata = Akademik::hitungRataRata(m);
            ui->tableCari->setItem(row, 3, new QTableWidgetItem(QString::number(rata, 'f', 2)));
            ui->tableCari->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(Utils::konversiGrade(rata))));
        }
    }
    ui->tabWidget->setCurrentIndex(3);
    statusBar()->showMessage("Pencarian selesai", 2000);
}

void MainWindow::on_btnHistori_clicked()
{
    QString nim = ui->labelNIMValue->text();
    if (nim.isEmpty()) {
        QMessageBox::information(this, "Info", "Pilih mahasiswa terlebih dahulu.");
        return;
    }
    Mahasiswa* mhs = Akademik::findByNIM(nim.toStdString());
    if (mhs) tampilkanHistori(*mhs);
    else QMessageBox::warning(this, "Error", "Mahasiswa tidak ditemukan.");
}

// ============================================================
//  SLOT TABEL
// ============================================================
void MainWindow::on_tableSemua_itemSelectionChanged()
{
    int row = ui->tableSemua->currentRow();
    if (row < 0) return;
    QString nim = ui->tableSemua->item(row, 0)->text();
    Mahasiswa* mhs = Akademik::findByNIM(nim.toStdString());
    if (mhs) muatDetailMahasiswa(*mhs);
}

// ============================================================
//  SLOT MENU
// ============================================================
void MainWindow::on_actionLoad_triggered()
{
    QString fileName = QFileDialog::getOpenFileName(this,
                                                    "Muat Data Mahasiswa",
                                                    "data_mahasiswa.csv",
                                                    "CSV Files (*.csv);;All Files (*)");
    if (fileName.isEmpty()) return;

    try {
        loadDariFile(fileName.toStdString());
        muatSemuaMahasiswa();
        muatRanking();
        statusBar()->showMessage("Data dimuat dari " + fileName, 3000);
    } catch (const exception &e) {
        QMessageBox::warning(this, "Error", e.what());
    }
}

void MainWindow::on_actionSave_triggered()
{
    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Simpan Data Mahasiswa",
                                                    "data_mahasiswa.csv",
                                                    "CSV Files (*.csv);;All Files (*)");
    if (fileName.isEmpty()) return;

    try {
        simpanKeFile(fileName.toStdString());
        statusBar()->showMessage("Data disimpan ke " + fileName, 3000);
    } catch (const exception &e) {
        QMessageBox::warning(this, "Error", e.what());
    }
}

void MainWindow::on_actionExit_triggered()
{
    int ret = QMessageBox::question(this, "Keluar", "Simpan data sebelum keluar?",
                                    QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
    if (ret == QMessageBox::Cancel) return;
    if (ret == QMessageBox::Yes) {
        try { simpanKeFile(); }
        catch (const exception &e) {
            QMessageBox::warning(this, "Error", e.what());
        }
    }
    close();
}

void MainWindow::on_actionTambah_triggered()
{
    on_btnTambahMahasiswa_clicked();
}

void MainWindow::on_actionEditNama_triggered()
{
    on_btnEditNama_clicked();
}

void MainWindow::on_actionInputNilai_triggered()
{
    on_btnInputNilai_clicked();
}

void MainWindow::on_actionSemua_triggered()
{
    ui->tabWidget->setCurrentIndex(0);
}

void MainWindow::on_actionRanking_triggered()
{
    muatRanking();
    ui->tabWidget->setCurrentIndex(1);
}

void MainWindow::on_actionStatistik_triggered()
{
    muatStatistik();
}

void MainWindow::on_actionCari_triggered()
{
    ui->tabWidget->setCurrentIndex(3);
}

void MainWindow::on_actionExport_triggered()
{
    on_btnExport_clicked();
}

void MainWindow::on_actionHistori_triggered()
{
    on_btnHistori_clicked();
}

// ============================================================
//  LOGOUT
// ============================================================
void MainWindow::on_actionLogout_triggered()
{
    int ret = QMessageBox::question(this, "Logout",
                                    "Yakin ingin logout? Data akan disimpan.",
                                    QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        try { simpanKeFile(); }
        catch (const exception &e) {
            QMessageBox::warning(this, "Error", e.what());
        }
        QMessageBox::information(this, "Logout", "Anda telah logout. Aplikasi akan ditutup.");
        QApplication::quit();
    }
}