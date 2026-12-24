#include "window.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QNetworkReply>
#include <QProcess>
#include <QSet>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace lu_tools {

static QByteArray content(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

Window::Window(const QString& folder, QWidget* parent) : QWidget(parent), folder_(folder) {
    setWindowTitle("LU Tools");
    resize(900, 520);
    tools_ = read_tools(content(":/tools.json"));
    versions_ = read_versions(content(QDir(folder).filePath("versions.json")));
    tree_ = new QTreeWidget;
    tree_->setHeaderLabels({"Program", "What it is for", "Version", ""});
    tree_->setRootIsDecorated(false);
    tree_->setAlternatingRowColors(true);
    tree_->header()->setStretchLastSection(false);
    tree_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    for (int c : {0, 2, 3}) tree_->header()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    for (const Tool& t : tools_) {
        const bool there = QFileInfo::exists(QDir(folder).filePath(t.file()));
        auto* item = new QTreeWidgetItem(tree_, {t.title, t.about, versions_.value(t.repo), there ? QString() : QString("not here")});
        item->setToolTip(1, t.about + (t.commands.isEmpty() ? QString() : "\nFor the command line: " + t.commands.join(", ")));
        item->setData(0, Qt::UserRole, t.repo);
        item->setData(1, Qt::UserRole, there ? t.file() : QString());
        QFont bold = tree_->font();
        bold.setBold(true);
        item->setFont(0, bold);
    }
    start_ = new QPushButton("Start");
    look_ = new QPushButton("Look for new versions");
    look_->setToolTip("Asks github.com for the newest release of each program");
    daily_ = new QCheckBox("Once a day by itself");
    daily_->setChecked(QSettings().value("look_daily", true).toBool());
    said_ = new QLabel;
    said_->setWordWrap(true);
    auto* page = new QPushButton("Projects on GitHub");
    connect(page, &QPushButton::clicked, this, [] { QDesktopServices::openUrl(QUrl("https://github.com/LU-Rebuilt")); });
    connect(start_, &QPushButton::clicked, this, [this] { start(tree_->currentItem()); });
    connect(tree_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item, int column) {
        const QString newer = item->data(3, Qt::UserRole).toString();
        if (column == 3 && !newer.isEmpty()) QDesktopServices::openUrl(QUrl(newer));
        else start(item);
    });
    connect(tree_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* item) { start_->setEnabled(item && !item->data(1, Qt::UserRole).toString().isEmpty()); });
    connect(look_, &QPushButton::clicked, this, &Window::look);
    connect(daily_, &QCheckBox::toggled, this, [](bool on) { QSettings().setValue("look_daily", on); });
    auto* buttons = new QHBoxLayout;
    for (QWidget* w : std::initializer_list<QWidget*>{start_, look_, daily_}) buttons->addWidget(w);
    buttons->addStretch();
    buttons->addWidget(page);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(tree_, 1);
    layout->addWidget(said_);
    layout->addLayout(buttons);
    tree_->setCurrentItem(tree_->topLevelItem(0));
    start_->setEnabled(tree_->currentItem() && !tree_->currentItem()->data(1, Qt::UserRole).toString().isEmpty());
}

void Window::start(const QTreeWidgetItem* item) {
    const QString file = item ? item->data(1, Qt::UserRole).toString() : QString();
    if (file.isEmpty()) return;
    const QString path = QDir(folder_).absoluteFilePath(file);
#ifdef Q_OS_MACOS
    const bool ok = QProcess::startDetached("/usr/bin/open", {path});
#else
    const bool ok = QProcess::startDetached(path, {}, folder_);
#endif
    if (!ok) QMessageBox::warning(this, "LU Tools", path + " could not be started.");
}

void Window::look() {
    if (waiting_) return;
    failed_ = newer_ = 0;
    look_->setEnabled(false);
    said_->setText("Asking github.com…");
    QSet<QString> repos;
    for (const Tool& t : tools_) repos << t.repo;
    waiting_ = static_cast<int>(repos.size());
    for (const QString& repo : repos) {
        QNetworkRequest request(QUrl("https://api.github.com/repos/LU-Rebuilt/" + repo + "/releases?per_page=30"));
        request.setRawHeader("Accept", "application/vnd.github+json");
        request.setRawHeader("User-Agent", "lu-tools");  // GitHub wants one
        request.setTransferTimeout(15000);
        auto* reply = net_.get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, repo] {
            reply->deleteLater();
            if (reply->error() == QNetworkReply::NoError) answer(repo, reply->readAll());
            else ++failed_;
            if (--waiting_ == 0) finished();
        });
    }
}

void Window::answer(const QString& repo, const QByteArray& json) {
    const auto newest = newest_release(json, versions_.value(repo));
    if (!newest || !is_newer(newest->version, versions_.value(repo))) return;
    ++newer_;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        auto* item = tree_->topLevelItem(i);
        if (item->data(0, Qt::UserRole).toString() != repo) continue;
        item->setText(3, newest->version + " is out");
        item->setData(3, Qt::UserRole, newest->page);
        item->setForeground(3, palette().link());
        item->setToolTip(3, "Double-click opens " + newest->page);
    }
}

void Window::finished() {
    look_->setEnabled(true);
    if (!failed_) QSettings().setValue("looked", QDateTime::currentDateTimeUtc());
    said_->setText(failed_ && !newer_ ? QString("github.com did not answer for %1 projects. Try again later.").arg(failed_)
                   : newer_           ? QString("New versions: %1. Double-click one in the last column to open its page.").arg(newer_)
                                      : QString("These are the newest versions."));
}

} // namespace lu_tools
