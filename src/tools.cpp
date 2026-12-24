#include "tools.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVersionNumber>

namespace lu_tools {

QString Tool::file() const {
#if defined(Q_OS_MACOS)
    return app;
#elif defined(Q_OS_WIN)
    return window + ".exe";
#else
    return linux_name.isEmpty() ? window : linux_name;
#endif
}

std::vector<Tool> read_tools(const QByteArray& json) {
    std::vector<Tool> out;
    for (const QJsonValue& v : QJsonDocument::fromJson(json).array()) {
        const QJsonObject o = v.toObject();
        Tool t{o["repo"].toString(), o["title"].toString(), o["about"].toString(), o["window"].toString(), o["app"].toString(), o["linux"].toString(), {}};
        for (const QJsonValue& c : o["commands"].toArray()) t.commands << c.toString();
        out.push_back(std::move(t));
    }
    return out;
}

QMap<QString, QString> read_versions(const QByteArray& json) {
    QMap<QString, QString> out;
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    for (auto i = o.begin(); i != o.end(); ++i) out[i.key()] = i.value().toString();
    return out;
}

namespace {
struct Version {
    QVersionNumber number;
    QString beta;  // "beta.3"; empty: finished
};
Version parsed(QString text) {
    if (text.startsWith('v')) text.remove(0, 1);
    text = text.section('+', 0, 0);
    return {QVersionNumber::fromString(text.section('-', 0, 0)), text.section('-', 1)};
}
int compared(const QString& a, const QString& b) {  // "beta.10" and "beta.9"
    const QStringList x = a.split('.'), y = b.split('.');
    for (qsizetype i = 0; i < std::min(x.size(), y.size()); ++i) {
        bool n = false, m = false;
        const int p = x[i].toInt(&n), q = y[i].toInt(&m);
        const int c = n && m ? (p > q) - (p < q) : n ? -1 : m ? 1 : x[i].compare(y[i]);
        if (c) return c;
    }
    return static_cast<int>(x.size() - y.size());
}
} // namespace

bool is_newer(const QString& there, const QString& here) {
    const Version a = parsed(there), b = parsed(here);
    if (a.number.isNull() || b.number.isNull()) return false;
    if (const int c = QVersionNumber::compare(a.number, b.number)) return c > 0;
    if (a.beta.isEmpty() || b.beta.isEmpty()) return a.beta.isEmpty() && !b.beta.isEmpty();
    return compared(a.beta, b.beta) > 0;
}

std::optional<Release> newest_release(const QByteArray& json, const QString& here) {
    std::optional<Release> finished, beta;
    for (const QJsonValue& v : QJsonDocument::fromJson(json).array()) {
        const QJsonObject o = v.toObject();
        if (o["draft"].toBool()) continue;
        const Release r{o["tag_name"].toString(), o["html_url"].toString()};
        if (parsed(r.version).number.isNull()) continue;
        auto& best = o["prerelease"].toBool() ? beta : finished;
        if (!best || is_newer(r.version, best->version)) best = r;
    }
    if (!finished || (beta && here.contains('-') && is_newer(beta->version, finished->version))) return beta ? beta : finished;
    return finished;
}

} // namespace lu_tools
