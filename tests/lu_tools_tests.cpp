#include "window.h"

#include <QApplication>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <cstdio>

using namespace lu_tools;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("%s:%d failed: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    CHECK(is_newer("v1.10.0", "v1.9.2") && !is_newer("v1.9.2", "v1.10.0") && !is_newer("v1.1.0", "v1.1.0"));
    CHECK(is_newer("v1.0.0", "v1.0.0-beta.3") && !is_newer("v1.0.0-beta.3", "v1.0.0") && is_newer("v1.0.0-beta.10", "v1.0.0-beta.9") && is_newer("v1.0.1-beta.1", "v1.0.0"));
    CHECK(!is_newer("nightly", "v1.0.0") && !is_newer("v1.0.0", "") && !is_newer("", ""));

    const QByteArray list = R"([{"tag_name":"nightly","prerelease":true,"html_url":"n"},{"tag_name":"v1.2.0-beta.1","prerelease":true,"html_url":"b"},
        {"tag_name":"v1.1.0","prerelease":false,"html_url":"f"},{"tag_name":"v9.0.0","draft":true},{"tag_name":"v1.0.0","prerelease":false,"html_url":"o"}])";
    CHECK(newest_release(list, "v1.0.0")->version == "v1.1.0" && newest_release(list, "v1.0.0-beta.2")->version == "v1.2.0-beta.1" && !newest_release("[]", "v1.0.0") && !newest_release("{\"message\":\"no\"}", "v1.0.0"));
    CHECK(newest_release(R"([{"tag_name":"v0.9.0-beta.4","prerelease":true}])", "v0.8.0")->version == "v0.9.0-beta.4");

    QTemporaryDir dir;
    auto put = [&](const QString& name, const QByteArray& bytes) { QFile f(dir.filePath(name)); CHECK(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size()); };
    put("versions.json", R"({"model-tools":"v1.0.0","resource-manager":"v1.0.0-beta.3"})");
    QFile resource(":/tools.json");
    CHECK(resource.open(QIODevice::ReadOnly));
    const auto tools = read_tools(resource.readAll());
    CHECK(tools.size() == 13);
    for (const Tool& t : tools) CHECK(!t.repo.isEmpty() && !t.title.isEmpty() && !t.about.isEmpty() && !t.window.isEmpty() && t.app.endsWith(".app"));
    put(tools[0].file(), "");
    Window window(dir.path());
    CHECK(window.tree()->topLevelItemCount() == 13 && window.tree()->topLevelItem(0)->text(3).isEmpty() && window.tree()->topLevelItem(1)->text(3) == "not here");
    window.answer("model-tools", list);
    int told = 0;
    for (int i = 0; i < 13; ++i) told += window.tree()->topLevelItem(i)->text(3) == "v1.1.0 is out";
    CHECK(told == 3);  // its three programs
    if (argc > 1) {
        window.resize(980, 460);
        window.grab().save(argv[1]);
    }
    std::printf(failures ? "%d failed\n" : "all passed\n", failures);
    return failures != 0;
}
