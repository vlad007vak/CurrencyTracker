#include "MainWindow.h"

#include <QFile>
#include <QPixmap>
#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QDebug>
#include <QDirIterator> 
#include <QFileDialog> 
#include <QTextStream> 

#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupUi();
    populateCodes();
    initChart();

    // Set a professional window title for your portfolio
    this->setWindowTitle("Currency & FX Tracker - Developed by Vladyslav Vakula");

    syncChartCurrencyAuto();
    requestChart(currentRange_);
}

void MainWindow::setupUi()
{
    resize(1100, 550);

    const int fontId = QFontDatabase::addApplicationFont(":/Montserrat-Bold.ttf");
    if (fontId >= 0) {
        const QString family = QFontDatabase::applicationFontFamilies(fontId).value(0);
        if (!family.isEmpty()) {
            QFont f(family);
            QApplication::setFont(f);
        }
    }

    QWidget* central = new QWidget(this);
    setCentralWidget(central);
    central->setObjectName("central");

    central->setAttribute(Qt::WA_StyledBackground, true);
    central->setStyleSheet("#central { border-image: url(:/bg.jpg) 0 0 0 0 stretch stretch; }");

    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(14);

    // Left Panel Setup
    QWidget* leftPanel = new QWidget(central);
    leftPanel->setObjectName("leftPanel");
    leftPanel->setStyleSheet(
        "#leftPanel { background: rgba(0,0,0,0.6); border-radius: 18px; }"
        "QLabel { color: white; }"
        "QComboBox, QLineEdit, QDoubleSpinBox { background: rgba(0,0,0,0.35); color: white; "
        " border: 1px solid rgba(255,255,255,0.15); border-radius: 10px; padding: 6px; }"
        "QPushButton { background: rgba(255,255,255,0.10); color: white; "
        " border: 1px solid rgba(255,255,255,0.15); border-radius: 10px; padding: 8px 12px; }"
        "QPushButton:hover { background: rgba(255,255,255,0.18); }"
        "QPushButton:pressed { background: rgba(255,255,255,0.25); }"
    );

    auto* left = new QVBoxLayout(leftPanel);
    left->setContentsMargins(16, 16, 16, 16);
    left->setSpacing(10);

    auto* topRow = new QHBoxLayout();
    topRow->setSpacing(10);

    topRow->addWidget(new QLabel("From:"));
    fromBox_ = new QComboBox();
    fromBox_->setMinimumWidth(70);
    topRow->addWidget(fromBox_);

    // Upgraded Swap Button: Circular, stylized, and modern
    swapBtn_ = new QPushButton("↔");
    swapBtn_->setFixedSize(34, 34);
    swapBtn_->setStyleSheet(
        "QPushButton { font-size: 18px; font-weight: bold; border-radius: 17px; "
        "background-color: rgba(255,255,255,0.15); border: 1px solid rgba(255,255,255,0.4); padding: 0px; }"
        "QPushButton:hover { background-color: rgba(255,255,255,0.3); border: 1px solid white; }"
        "QPushButton:pressed { background-color: rgba(255,255,255,0.4); }"
    );
    topRow->addWidget(swapBtn_);

    topRow->addWidget(new QLabel("To:"));
    toBox_ = new QComboBox();
    toBox_->setMinimumWidth(70);
    topRow->addWidget(toBox_);

    topRow->addWidget(new QLabel("Amount:"));
    amountEdit_ = new QLineEdit("1");
    amountEdit_->setFixedWidth(70);
    topRow->addWidget(amountEdit_);

    QPushButton* convertBtn = new QPushButton("Convert");
    topRow->addWidget(convertBtn);

    left->addLayout(topRow);

    auto* row2 = new QHBoxLayout();
    row2->setSpacing(10);

    row2->addWidget(new QLabel("Commission:"));
    commissionSpin_ = new QDoubleSpinBox();
    commissionSpin_->setRange(0.0, 50.0);
    commissionSpin_->setDecimals(2);
    // Changed step to exactly 1.0 per user request
    commissionSpin_->setSingleStep(1.0);
    commissionSpin_->setSuffix(" %");
    commissionSpin_->setValue(0.0);
    commissionSpin_->setFixedWidth(120);
    row2->addWidget(commissionSpin_);

    updateBtn_ = new QPushButton("Update Rates (NBP)");
    row2->addWidget(updateBtn_);
    row2->addStretch(1);

    left->addLayout(row2);

    resultLabel_ = new QLabel("Result: —");
    resultLabel_->setStyleSheet("font-size: 18px; font-weight: 700; color: white;");
    left->addWidget(resultLabel_);

    effLabel_ = new QLabel("Effective: —");
    left->addWidget(effLabel_);

    QLabel* status = new QLabel("Ready");
    status->setObjectName("statusLabel");
    left->addWidget(status);

    logoLabel_ = new QLabel("FINANCAT");
    logoLabel_->setStyleSheet("font-size: 28px; font-weight: 900; letter-spacing: 1px;");
    left->addStretch(1);
    left->addWidget(logoLabel_);

    // Right Panel Setup
    QWidget* rightPanel = new QWidget(central);
    rightPanel->setObjectName("rightPanel");
    rightPanel->setStyleSheet(
        "#rightPanel { background: rgba(0,0,0,0.6); border-radius: 18px; }"
        "QLabel { color: white; }"
        "QComboBox { background: rgba(0,0,0,0.35); color: white; border: 1px solid rgba(255,255,255,0.15); "
        " border-radius: 10px; padding: 6px; }"
        "QPushButton { background: rgba(255,255,255,0.10); color: white; border: 1px solid rgba(255,255,255,0.15); "
        " border-radius: 10px; padding: 8px 12px; }"
        "QPushButton:hover { background: rgba(255,255,255,0.18); }"
        "QPushButton:pressed { background: rgba(255,255,255,0.25); }"
        "QProgressBar { border: 1px solid rgba(255,255,255,0.2); border-radius: 5px; text-align: center; color: transparent; background: rgba(0,0,0,0.3); }"
        "QProgressBar::chunk { background-color: #4CAF50; width: 20px; }"
    );

    auto* right = new QVBoxLayout(rightPanel);
    right->setContentsMargins(16, 16, 16, 16);
    right->setSpacing(10);

    auto* chartCtl = new QHBoxLayout();
    chartCtl->setSpacing(8);

    chartCtl->addWidget(new QLabel("Chart:"));
    chartCurrencyBox_ = new QComboBox();
    chartCurrencyBox_->setMinimumWidth(80);
    chartCtl->addWidget(chartCurrencyBox_);

    // Trend Label UI
    trendLabel_ = new QLabel("");
    trendLabel_->setStyleSheet("font-size: 14px;");
    chartCtl->addWidget(trendLabel_);

    chartCtl->addSpacing(10);

    dayBtn_ = new QPushButton("Day");
    weekBtn_ = new QPushButton("Week");
    monthBtn_ = new QPushButton("Month");
    yearBtn_ = new QPushButton("Year");

    chartCtl->addWidget(dayBtn_);
    chartCtl->addWidget(weekBtn_);
    chartCtl->addWidget(monthBtn_);
    chartCtl->addWidget(yearBtn_);

    chartCtl->addStretch(1);

    // Loading Bar UI
    loadingBar_ = new QProgressBar();
    loadingBar_->setRange(0, 0);
    loadingBar_->setFixedWidth(80);
    loadingBar_->setFixedHeight(20);
    loadingBar_->setVisible(false);
    chartCtl->addWidget(loadingBar_);

    // Export CSV UI
    exportCsvBtn_ = new QPushButton("Export CSV");
    chartCtl->addWidget(exportCsvBtn_);

    reloadChartBtn_ = new QPushButton("Reload");
    chartCtl->addWidget(reloadChartBtn_);

    right->addLayout(chartCtl);

    chartView_ = new QChartView(rightPanel);
    chartView_->setRenderHint(QPainter::Antialiasing);
    chartView_->setStyleSheet("background: rgba(0,0,0,0.25); border-radius: 14px;");
    right->addWidget(chartView_, 1);

    root->addWidget(leftPanel, 1);
    root->addWidget(rightPanel, 2);

    // Connections
    connect(convertBtn, &QPushButton::clicked, this, &MainWindow::onConvert);
    connect(swapBtn_, &QPushButton::clicked, this, &MainWindow::onSwapCurrencies);
    connect(updateBtn_, &QPushButton::clicked, this, &MainWindow::onUpdateRates);
    connect(exportCsvBtn_, &QPushButton::clicked, this, &MainWindow::onExportCsv);

    connect(&conv_, &Converter::ratesUpdated, this, &MainWindow::onRatesUpdated);

    // REAL-TIME UPDATES: Connect spinbox arrows and text edit to auto-convert
    connect(commissionSpin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onConvert);
    connect(amountEdit_, &QLineEdit::textChanged, this, &MainWindow::onConvert);

    connect(chartCurrencyBox_, QOverload<int>::of(&QComboBox::currentIndexChanged),
        this, &MainWindow::onChartCurrencyChanged);

    connect(dayBtn_, &QPushButton::clicked, this, &MainWindow::onRangeDay);
    connect(weekBtn_, &QPushButton::clicked, this, &MainWindow::onRangeWeek);
    connect(monthBtn_, &QPushButton::clicked, this, &MainWindow::onRangeMonth);
    connect(yearBtn_, &QPushButton::clicked, this, &MainWindow::onRangeYear);
    connect(reloadChartBtn_, &QPushButton::clicked, this, &MainWindow::onReloadChart);
}

void MainWindow::populateCodes()
{
    fromBox_->clear();
    toBox_->clear();
    chartCurrencyBox_->clear();

    conv_.ensurePLN();
    const QStringList codes = conv_.currencyCodes();

    fromBox_->addItems(codes);
    toBox_->addItems(codes);

    QStringList chartCodes = codes;
    chartCodes.removeAll("PLN");
    chartCurrencyBox_->addItems(chartCodes);

    int iFrom = fromBox_->findText("PLN");
    if (iFrom >= 0) fromBox_->setCurrentIndex(iFrom);
    int iTo = toBox_->findText("EUR");
    if (iTo >= 0) toBox_->setCurrentIndex(iTo);

    syncChartCurrencyAuto();
}

void MainWindow::showStatus(const QString& msg)
{
    if (statusLabel_) statusLabel_->setText(msg);
}

void MainWindow::onSwapCurrencies()
{
    const int fromIdx = fromBox_->currentIndex();
    const int toIdx = toBox_->currentIndex();

    fromBox_->setCurrentIndex(toIdx);
    toBox_->setCurrentIndex(fromIdx);

    onConvert();
}

void MainWindow::onConvert()
{
    QString textAmount = amountEdit_->text().trimmed();
    if (textAmount.isEmpty()) {
        resultLabel_->setText("Result: —");
        return;
    }

    bool ok = false;
    const double amount = textAmount.toDouble(&ok);
    if (!ok) {
        resultLabel_->setText("Result: invalid amount");
        return;
    }

    conv_.setCommissionPct(commissionSpin_->value());

    const QString from = fromBox_->currentText().trimmed();
    const QString to = toBox_->currentText().trimmed();

    const double res = conv_.convert(amount, from, to);
    resultLabel_->setText("Result: " + QString::number(res, 'f', 2) + " " + to);
    effLabel_->setText("Effective: " + conv_.lastEffectiveDate().toString(Qt::ISODate));

    syncChartCurrencyAuto();
}

void MainWindow::onExportCsv()
{
    if (!series_ || series_->count() == 0) {
        showStatus("No chart data to export");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this, "Export Chart Data", "NBP_Chart_Data.csv", "CSV Files (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << "Date,Rate(PLN)\n";

        const auto points = series_->points();
        for (const auto& p : points) {
            QDateTime dt = QDateTime::fromMSecsSinceEpoch(qint64(p.x()));
            out << dt.toString("yyyy-MM-dd") << "," << QString::number(p.y(), 'f', 4) << "\n";
        }

        file.close();
        showStatus("Data exported successfully!");
    }
    else {
        showStatus("Error saving CSV file");
    }
}

void MainWindow::onUpdateRates()
{
    showStatus("Updating NBP rates...");
    conv_.updateFromNBP();
}

void MainWindow::onRatesUpdated(bool ok, int count, QDate eff)
{
    if (!ok) {
        showStatus("NBP update failed");
        return;
    }
    showStatus(QString("NBP updated: %1 rates").arg(count));
    effLabel_->setText("Effective: " + eff.toString(Qt::ISODate));

    populateCodes();
    requestChart(currentRange_);
}

void MainWindow::initChart()
{
    chart_ = new QChart();
    series_ = new QLineSeries();

    chart_->addSeries(series_);
    chart_->legend()->hide();

    chart_->setAnimationOptions(QChart::SeriesAnimations);

    axisX_ = new QDateTimeAxis();
    axisX_->setFormat("dd.MM");
    axisX_->setTitleText("Date");

    axisY_ = new QValueAxis();
    axisY_->setLabelFormat("%.4f");
    axisY_->setTitleText("PLN per 1 unit");

    chart_->addAxis(axisX_, Qt::AlignBottom);
    chart_->addAxis(axisY_, Qt::AlignLeft);

    series_->attachAxis(axisX_);
    series_->attachAxis(axisY_);

    chartView_->setChart(chart_);

    if (!chartNam_) {
        chartNam_ = new QNetworkAccessManager(this);
    }
    chartReady_ = true;
}

QString MainWindow::suggestedChartCurrency() const
{
    const QString from = fromBox_->currentText().trimmed();
    const QString to = toBox_->currentText().trimmed();

    if (!to.isEmpty() && to != "PLN") return to;
    if (!from.isEmpty() && from != "PLN") return from;
    return "EUR";
}

void MainWindow::syncChartCurrencyAuto()
{
    if (!autoChartCurrency_ || !chartCurrencyBox_) return;

    const QString want = suggestedChartCurrency();
    if (want.isEmpty()) return;

    QSignalBlocker b(chartCurrencyBox_);
    const int idx = chartCurrencyBox_->findText(want);
    if (idx >= 0) chartCurrencyBox_->setCurrentIndex(idx);
}

void MainWindow::onChartCurrencyChanged()
{
    if (!chartReady_) return;
    requestChart(currentRange_);
}

void MainWindow::onRangeDay() { currentRange_ = Range::Day;   requestChart(currentRange_); }
void MainWindow::onRangeWeek() { currentRange_ = Range::Week;  requestChart(currentRange_); }
void MainWindow::onRangeMonth() { currentRange_ = Range::Month; requestChart(currentRange_); }
void MainWindow::onRangeYear() { currentRange_ = Range::Year;  requestChart(currentRange_); }
void MainWindow::onReloadChart() { requestChart(currentRange_); }

void MainWindow::requestChart(Range r)
{
    if (!chartReady_ || chartInFlight_) return;
    if (!series_) return;

    const QString code = chartCurrencyBox_ ? chartCurrencyBox_->currentText().trimmed() : QString();
    if (code.isEmpty()) return;

    if (code == "PLN") {
        showStatus("Chart: PLN has no NBP series");
        return;
    }

    series_->clear();
    trendLabel_->setText("");
    chart_->setTitle("Loading NBP chart...");
    showStatus("Chart: loading...");

    if (loadingBar_) loadingBar_->setVisible(true);

    fetchHistoryNBP(code, r);
}

void MainWindow::fetchHistoryNBP(QString code, Range r)
{
    chartInFlight_ = true;

    auto daysForRange = [r]() -> int {
        switch (r) {
        case Range::Day:   return 14;
        case Range::Week:  return 60;
        case Range::Month: return 180;
        case Range::Year:  return 255;
        }
        return 180;
        };

    const int n = daysForRange();
    const QString urlStr = QString("https://api.nbp.pl/api/exchangerates/rates/A/%1/last/%2/?format=json")
        .arg(code, QString::number(n));

    QNetworkRequest req((QUrl(urlStr)));
    req.setHeader(QNetworkRequest::UserAgentHeader, "qt_currency/1.0");

    QNetworkReply* reply = chartNam_->get(req);

    connect(reply, &QNetworkReply::finished, this, [this, reply, code]() {
        if (loadingBar_) loadingBar_->setVisible(false);

        const QByteArray data = reply->readAll();
        const int httpCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = (reply->error() == QNetworkReply::NoError) && (httpCode == 200);

        reply->deleteLater();

        QVector<QPair<QDateTime, double>> pts;
        if (ok) {
            if (!parseNBPHistory(data, pts)) {
                chartInFlight_ = false;
                chart_->setTitle("NBP: " + code + " (parse error)");
                showStatus("Chart: parse error");
                return;
            }
        }
        else {
            chartInFlight_ = false;
            chart_->setTitle("NBP: " + code + " (no data/error)");
            showStatus("Chart: network error/no data");
            return;
        }

        chartInFlight_ = false;
        applySeriesSafe(pts, code);
        });
}

bool MainWindow::parseNBPHistory(const QByteArray& data, QVector<QPair<QDateTime, double>>& outPoints) const
{
    outPoints.clear();

    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) return false;

    const QJsonObject obj = doc.object();
    const QJsonArray rates = obj.value("rates").toArray();
    if (rates.isEmpty()) return false;

    for (const auto& v : rates) {
        const QJsonObject r = v.toObject();
        const QString dateStr = r.value("effectiveDate").toString();
        const double mid = r.value("mid").toDouble(std::numeric_limits<double>::quiet_NaN());

        if (dateStr.isEmpty() || !qIsFinite(mid)) continue;

        const QDate d = QDate::fromString(dateStr, Qt::ISODate);
        if (!d.isValid()) continue;

        outPoints.push_back({ QDateTime(d, QTime(0,0)), mid });
    }

    return outPoints.size() >= 2;
}

void MainWindow::applySeriesSafe(const QVector<QPair<QDateTime, double>>& pointsIn, const QString& code)
{
    if (!series_ || !chart_ || !axisX_ || !axisY_) return;

    QVector<QPair<QDateTime, double>> points = pointsIn;
    std::sort(points.begin(), points.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
        });

    series_->clear();

    double minY = points.front().second;
    double maxY = points.front().second;

    for (const auto& p : points) {
        const qint64 x = p.first.toMSecsSinceEpoch();
        const double y = p.second;
        if (!qIsFinite(y)) continue;
        series_->append(x, y);
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
    }

    if (series_->count() < 2) {
        series_->clear();
        chart_->setTitle("NBP: " + code + " (no usable data)");
        showStatus("Chart: no usable points");
        return;
    }

    axisX_->setRange(points.front().first, points.back().first);

    double pad = (maxY - minY) * 0.08;
    if (!(pad > 0.0) || !qIsFinite(pad)) pad = std::max(0.0001, maxY * 0.02);
    axisY_->setRange(minY - pad, maxY + pad);

    chart_->setTitle("NBP: " + code + " (PLN per 1 unit) — " + QString::number(series_->count()) + " pts");

    double startVal = points.front().second;
    double endVal = points.back().second;
    double diff = endVal - startVal;
    double pct = (diff / startVal) * 100.0;

    QString sign = pct > 0 ? "+" : "";
    QString color = pct >= 0 ? "#4CAF50" : "#F44336";
    QString arrow = pct >= 0 ? "📈" : "📉";

    trendLabel_->setText(QString("<span style='color:%1; font-weight:bold;'> %2%3% %4</span>")
        .arg(color).arg(sign).arg(QString::number(pct, 'f', 2)).arg(arrow));

    showStatus("Chart loaded");
}

bool MainWindow::eventFilter(QObject* obj, QEvent* ev)
{
    return QMainWindow::eventFilter(obj, ev);
}