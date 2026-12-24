#pragma once
// tools.h — which programs there are (tools.json), which are beside this one, and in which version.

#include <QByteArray>
#include <QMap>
#include <QString>
#include <QStringList>
#include <optional>
#include <vector>

namespace lu_tools {

struct Tool {
    QString repo, title, about;
    QString window, app, linux_name;  // the program's file: Windows and Linux, macOS, Linux if it has another name there
    QStringList commands;
    QString file() const;             // on this system
};
std::vector<Tool> read_tools(const QByteArray& json);

// versions.json: repository to version, "v1.1.0".
QMap<QString, QString> read_versions(const QByteArray& json);

// Whether `there` is newer than `here`: "v1.10.0" than "v1.9.2", "v1.0.0" than "v1.0.0-beta.3".
// What is no version is never newer.
bool is_newer(const QString& there, const QString& here);

// Of GitHub's list of releases, the newest that somebody with `here` would want: a beta only if
// `here` is one too, or if there is nothing else.
struct Release { QString version, page; };
std::optional<Release> newest_release(const QByteArray& json, const QString& here);

} // namespace lu_tools
