#pragma once
#include <QObject>
#include <QMap>
#include <QString>
#include <QDate>

class QNetworkAccessManager;
class QNetworkReply;

class Converter : public QObject {
    Q_OBJECT
public:
    explicit Converter(QObject* parent = nullptr);

    void ensurePLN();

    double convert(double amount, const QString& from, const QString& to) const;
    double rate(const QString& from, const QString& to) const;

    void   setCommissionPct(double pct);
    double commissionPct() const;

    QStringList currencyCodes() const;
    bool hasCode(const QString& code) const;

    bool saveToFile(const QString& path) const;
    bool loadFromFile(const QString& path);

    void updateFromNBP();
    QDate lastEffectiveDate() const;

signals:
    void ratesUpdated(bool ok, int count, QDate effective);

private:
    void startFetchTable(const QString& table);
    void handleReply(QNetworkReply* reply);

    QMap<QString, double>   plnPerUnit_;
    QMap<QString, QString>  names_;
    double                  commissionPct_ = 0.0;
    QDate                   lastDate_;

    QNetworkAccessManager*  nam_ = nullptr;
    int                     pending_ = 0;
    int                     updatedCount_ = 0;
};