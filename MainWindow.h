#pragma once

#include <QLabel>
#include <QMainWindow>
#include <QDate>
#include <QVector>
#include <QPair>
#include <QDateTime>
#include <QProgressBar> // Added for Loading Indicator

#include "Converter.h"

class QComboBox;
class QLineEdit;
class QLabel;
class QPushButton;
class QDoubleSpinBox;
class QNetworkAccessManager;

#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onConvert();
    void onSwapCurrencies();
    void onUpdateRates();
    void onRatesUpdated(bool ok, int count, QDate eff);

    void onChartCurrencyChanged();
    void onRangeDay();
    void onRangeWeek();
    void onRangeMonth();
    void onRangeYear();
    void onReloadChart();

    void onExportCsv(); // Slot for CSV Export

public:
    enum class Range { Day, Week, Month, Year };

private:
    // UI setup and helper methods
    void setupUi();
    void populateCodes();
    void showStatus(const QString& msg);

    void initChart();
    void requestChart(Range r);

    void fetchHistoryNBP(QString code, Range r);
    bool parseNBPHistory(const QByteArray& data, QVector<QPair<QDateTime, double>>& outPoints) const;

protected:
    bool eventFilter(QObject* obj, QEvent* ev) override;
    void applySeriesSafe(const QVector<QPair<QDateTime, double>>& points, const QString& code);

    // Auto chart currency synchronization
    void syncChartCurrencyAuto();
    QString suggestedChartCurrency() const;

private:
    Converter conv_;

    QWidget* central_ = nullptr;

    QComboBox* fromBox_ = nullptr;
    QPushButton* swapBtn_ = nullptr;
    QComboBox* toBox_ = nullptr;

    QLineEdit* amountEdit_ = nullptr;
    QLabel* resultLabel_ = nullptr;
    QDoubleSpinBox* commissionSpin_ = nullptr;
    QPushButton* updateBtn_ = nullptr;
    QLabel* effLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;

    QLabel* logoLabel_ = nullptr;
    QLabel* catLogo_ = nullptr;

    QComboBox* chartCurrencyBox_ = nullptr;
    QLabel* trendLabel_ = nullptr; // Added for Trend Indicator
    QPushButton* dayBtn_ = nullptr;
    QPushButton* weekBtn_ = nullptr;
    QPushButton* monthBtn_ = nullptr;
    QPushButton* yearBtn_ = nullptr;

    QProgressBar* loadingBar_ = nullptr; // Added for Loading Progress
    QPushButton* exportCsvBtn_ = nullptr; // Added for CSV Export
    QPushButton* reloadChartBtn_ = nullptr;

    QChartView* chartView_ = nullptr;
    QChart* chart_ = nullptr;
    QLineSeries* series_ = nullptr;
    QDateTimeAxis* axisX_ = nullptr;
    QValueAxis* axisY_ = nullptr;

    QNetworkAccessManager* chartNam_ = nullptr;

    Range currentRange_ = Range::Month;
    bool chartReady_ = false;
    bool chartInFlight_ = false;
    bool autoChartCurrency_ = true;
};