#include "Converter.h"
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QIODevice>
#include <QUrl>
#include <QDate>
#include <QtMath>
#include <algorithm>

Converter::Converter(QObject* parent) : QObject(parent) {
    nam_ = new QNetworkAccessManager(this);
    ensurePLN();

    // начальные "фоллбэки", будут перезаписаны API
    plnPerUnit_["EUR"] = 4.30;
    plnPerUnit_["USD"] = 3.95;
    plnPerUnit_["GBP"] = 5.00;
    plnPerUnit_["CHF"] = 4.40;

    names_["PLN"] = "polski złoty";
    names_["EUR"] = "euro";
    names_["USD"] = "US dollar";
    names_["GBP"] = "British pound";
    names_["CHF"] = "Swiss franc";
}

void Converter::ensurePLN() {
    plnPerUnit_["PLN"] = 1.0;
    names_["PLN"] = "polski złoty";
}

double Converter::rate(const QString& from, const QString& to) const {
    if (from == to) return 1.0;
    if (!plnPerUnit_.contains(from) || !plnPerUnit_.contains(to))
        return std::numeric_limits<double>::quiet_NaN();

    const double plnFrom = plnPerUnit_.value(from);
    const double plnTo   = plnPerUnit_.value(to);
    return plnFrom / plnTo;
}

double Converter::convert(double amount, const QString& from, const QString& to) const {
    const double r = rate(from, to);
    if (!qIsFinite(r)) return std::numeric_limits<double>::quiet_NaN();
    double out = amount * r;
    if (commissionPct_ > 0.0) out *= (1.0 - commissionPct_ / 100.0);
    return out;
}

void Converter::setCommissionPct(double pct) {
    commissionPct_ = std::clamp(pct, 0.0, 50.0);
}
double Converter::commissionPct() const { return commissionPct_; }

QStringList Converter::currencyCodes() const {
    QStringList keys = plnPerUnit_.keys();
    std::sort(keys.begin(), keys.end());
    return keys;
}

bool Converter::hasCode(const QString& code) const {
    return plnPerUnit_.contains(code);
}

bool Converter::saveToFile(const QString& path) const {
    QJsonObject root;
    root["commissionPct"] = commissionPct_;

    QJsonObject rates;
    for (auto it = plnPerUnit_.cbegin(); it != plnPerUnit_.cend(); ++it)
        rates[it.key()] = it.value();
    root["rates"] = rates;

    QJsonObject names;
    for (auto it = names_.cbegin(); it != names_.cend(); ++it)
        names[it.key()] = it.value();
    root["names"] = names;

    if (lastDate_.isValid())
        root["effectiveDate"] = lastDate_.toString(Qt::ISODate);

    QJsonDocument doc(root);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(doc.toJson(QJsonDocument::Indented));
    return true;
}

bool Converter::loadFromFile(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const auto doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject()) return false;
    const auto root = doc.object();

    commissionPct_ = root.value("commissionPct").toDouble(0.0);

    plnPerUnit_.clear();
    const auto rates = root.value("rates").toObject();
    for (auto it = rates.begin(); it != rates.end(); ++it)
        plnPerUnit_[it.key()] = it.value().toDouble();

    names_.clear();
    const auto names = root.value("names").toObject();
    for (auto it = names.begin(); it != names.end(); ++it)
        names_[it.key()] = it.value().toString(it.key());

    const auto d = QDate::fromString(root.value("effectiveDate").toString(), Qt::ISODate);
    if (d.isValid()) lastDate_ = d;

    ensurePLN();
    return !plnPerUnit_.isEmpty();
}

void Converter::updateFromNBP() {
    updatedCount_ = 0;
    lastDate_ = QDate(); // сбросим, обновим при ответе
    pending_ = 0;
    startFetchTable("A");
    startFetchTable("B");
}

void Converter::startFetchTable(const QString& table) {
    const QUrl url(QStringLiteral("https://api.nbp.pl/api/exchangerates/tables/%1/?format=json").arg(table));
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, "qt-currency/1.0");
    auto* reply = nam_->get(req);
    pending_++;
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { handleReply(reply); });
}

void Converter::handleReply(QNetworkReply* reply) {
    reply->deleteLater();
    bool ok = false;

    if (reply->error() == QNetworkReply::NoError) {
        const auto bytes = reply->readAll();
        const auto doc = QJsonDocument::fromJson(bytes);
        if (doc.isArray() && !doc.array().isEmpty()) {
            const auto tableObj = doc.array().first().toObject();
            const auto ratesArr = tableObj.value("rates").toArray();
            const auto effDate  = QDate::fromString(tableObj.value("effectiveDate").toString(), Qt::ISODate);
            if (effDate.isValid()) lastDate_ = effDate;

            for (const auto& v : ratesArr) {
                const auto r = v.toObject();
                const QString code = r.value("code").toString();
                const double  mid  = r.value("mid").toDouble(0.0);
                const QString name = r.value("currency").toString(code);
                if (!code.isEmpty() && mid > 0.0) {
                    plnPerUnit_[code] = mid;
                    names_[code]      = name;
                    updatedCount_++;
                }
            }
            ok = true;
        }
    }

    pending_--;
    if (pending_ == 0) {
        ensurePLN();
        emit ratesUpdated(ok, updatedCount_, lastDate_);
    }
}

QDate Converter::lastEffectiveDate() const { return lastDate_; }