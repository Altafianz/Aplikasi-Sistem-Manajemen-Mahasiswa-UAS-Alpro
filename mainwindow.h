#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidgetItem>
#include <QDateTime>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include "akademik.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void setLoginInfo(const QString &username, const QString &role);

private slots:
    // ... semua slot yang sudah ada ...
    void on_btnTambahMahasiswa_clicked();
    void on_btnEditNama_clicked();
    void on_btnInputNilai_clicked();
    void on_btnHapusMahasiswa_clicked();
    void on_btnRefresh_clicked();
    void on_btnExport_clicked();
    void on_btnStatistik_clicked();
    void on_btnCari_clicked();
    void on_btnHistori_clicked();
    void on_tableSemua_itemSelectionChanged();

    void on_actionLoad_triggered();
    void on_actionSave_triggered();
    void on_actionExit_triggered();
    void on_actionTambah_triggered();
    void on_actionEditNama_triggered();
    void on_actionInputNilai_triggered();
    void on_actionSemua_triggered();
    void on_actionRanking_triggered();
    void on_actionStatistik_triggered();
    void on_actionCari_triggered();
    void on_actionExport_triggered();
    void on_actionHistori_triggered();
    void on_actionLogout_triggered();

private:
    Ui::MainWindow *ui;
    void muatSemuaMahasiswa();
    void muatRanking();
    void muatDetailMahasiswa(const Mahasiswa& mhs);
    void muatStatistik();
    void tampilkanHistori(const Mahasiswa& mhs);

    QString currentUsername;
    QString currentRole;
    QDateTime loginTime;
};

#endif // MAINWINDOW_H