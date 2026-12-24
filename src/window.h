#pragma once
// window.h — the list of all programs: start one, and see whether there are newer versions.

#include "tools.h"

#include <QCheckBox>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QTreeWidget>
#include <QWidget>

namespace lu_tools {

class Window : public QWidget {
    Q_OBJECT
public:
    // folder: where the programs are.
    explicit Window(const QString& folder, QWidget* parent = nullptr);
    // Asks GitHub for the newest release of each tool.
    void look();
    // What it answered for one of them.
    void answer(const QString& repo, const QByteArray& json);
    QTreeWidget* tree() const { return tree_; }
    QString said() const { return said_->text(); }

private:
    void start(const QTreeWidgetItem* item);
    void finished();

    QString folder_;
    std::vector<Tool> tools_;
    QMap<QString, QString> versions_;
    QNetworkAccessManager net_;
    int waiting_ = 0, failed_ = 0, newer_ = 0;
    QTreeWidget* tree_;
    QLabel* said_;
    QPushButton *start_, *look_;
    QCheckBox* daily_;
};

} // namespace lu_tools
