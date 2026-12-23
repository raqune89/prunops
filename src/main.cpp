// prunops — Prosperous Universe base planner and operations center.
// Dev update-checker verification bump (0.3.0-dev.3).

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
#include <QUrl>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#ifndef PRUNOPS_VERSION
#define PRUNOPS_VERSION "0.3.0"
#endif

#include "backend.h"
#include "focusfilter.h"
#include "theme.h"
#include "translator.h"

namespace {

bool isCliInvocation(int argc, char *argv[]) {
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QStringLiteral("--help") || arg == QStringLiteral("-h")
            || arg == QStringLiteral("--version") || arg == QStringLiteral("-v")
            || arg == QStringLiteral("--status") || arg == QStringLiteral("--sim")
            || arg == QStringLiteral("--advise") || arg == QStringLiteral("--assess"))
            return true;
    }
    return false;
}

int runCli(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    app.setApplicationName("prunops");
    app.setApplicationVersion(QStringLiteral(PRUNOPS_VERSION));

    QStringList args;
    for (int i = 1; i < argc; ++i)
        args << QString::fromLocal8Bit(argv[i]);

    QTextStream out(stdout);
    if (args.contains(QStringLiteral("--help")) || args.contains(QStringLiteral("-h"))) {
        out << "PrUn Ops (prunops) — Prosperous Universe base planner and operations center\n\n"
            << "Usage:\n"
            << "  prunops                 Launch the APEX desktop GUI\n"
            << "  prunops --status        Print cached company KPIs and active plans\n"
            << "  prunops --sim           Print simulation summary for all saved base plans\n"
            << "  prunops --advise        Preview prioritized goals without modifying saved goals\n"
            << "  prunops --assess        Replace active goals with up to 10 system-assessed goals\n"
            << "  prunops --json          Output --status, --sim, --advise, or --assess as JSON\n"
            << "  prunops --version       Print version\n";
        return 0;
    }
    if (args.contains(QStringLiteral("--version")) || args.contains(QStringLiteral("-v"))) {
        out << "prunops " << app.applicationVersion() << "\n";
        return 0;
    }

    const bool asJson = args.contains(QStringLiteral("--json"));
    Backend backend({}, {}, false);

    if (args.contains(QStringLiteral("--assess"))) {
        backend.autoAssessGoals(true);
        if (asJson) {
            QJsonObject root;
            root[QStringLiteral("company")] = backend.companyLabel();
            root[QStringLiteral("goals")] = QJsonArray::fromVariantList(backend.goalsList());
            out << QJsonDocument(root).toJson(QJsonDocument::Indented);
            return 0;
        }
        out << "PrUn Ops Auto-Assessment — generated " << backend.goalsList().size()
            << " goals for " << backend.companyLabel() << ":\n";
        for (const QVariant &v : backend.goalsList()) {
            const QVariantMap m = v.toMap();
            out << "  " << m.value("id").toString() << " [" << m.value("phase").toString() << "] "
                << m.value("title").toString() << " (" << qRound(m.value("pct").toDouble()) << "%)\n"
                << "       " << m.value("notes").toString() << "\n";
        }
        return 0;
    }

    if (args.contains(QStringLiteral("--advise"))) {
        backend.refreshGoalSuggestions();
        if (asJson) {
            QJsonObject root;
            root[QStringLiteral("company")] = backend.companyLabel();
            root[QStringLiteral("suggestions")] = QJsonArray::fromVariantList(backend.suggestedGoals());
            out << QJsonDocument(root).toJson(QJsonDocument::Indented);
            return 0;
        }
        out << "PrUn Ops Goal Advisor — " << backend.companyLabel() << " (" << backend.exchange() << ")\n";
        for (const QVariant &v : backend.suggestedGoals()) {
            const QVariantMap m = v.toMap();
            out << "  [" << m.value("severity").toString() << "] " << m.value("title").toString() << "\n"
                << "           " << m.value("rationale").toString() << "\n";
        }
        return 0;
    }

    if (args.contains(QStringLiteral("--sim"))) {
        if (asJson) {
            QJsonObject root;
            root[QStringLiteral("exchange")] = backend.exchange();
            root[QStringLiteral("plans")] = QJsonArray::fromVariantList(backend.planComparison());
            root[QStringLiteral("empire")] = QJsonObject::fromVariantMap(backend.empireSummary());
            out << QJsonDocument(root).toJson(QJsonDocument::Indented);
            return 0;
        }
        out << "PrUn Ops Simulation (" << backend.exchange() << " | Buy " << backend.buyMode()
            << " / Sell " << backend.sellMode() << ")\n";
        for (const QVariant &v : backend.planComparison()) {
            const QVariantMap m = v.toMap();
            out << "  - " << m.value("name").toString() << " [" << m.value("planetId").toString() << "]: "
                << m.value("areaUsed").toInt() << "A | Net "
                << qRound(m.value("dailyNetProfit").toDouble()) << " AIC/d | CapEx "
                << qRound(m.value("totalCapEx").toDouble()) << " | Payback "
                << QString::number(m.value("paybackDays").toDouble(), 'f', 1) << "d\n";
        }
        return 0;
    }

    // --status
    if (asJson) {
        QJsonObject root;
        root[QStringLiteral("company")] = backend.companyLabel();
        root[QStringLiteral("kpis")] = QJsonObject::fromVariantMap(backend.kpis());
        root[QStringLiteral("burn")] = QJsonArray::fromVariantList(backend.burnList());
        root[QStringLiteral("fleet")] = QJsonArray::fromVariantList(backend.fleetList());
        out << QJsonDocument(root).toJson(QJsonDocument::Indented);
        return 0;
    }
    const QVariantMap k = backend.kpis();
    out << backend.companyLabel() << " (" << backend.exchange() << ")\n"
        << "  Spendable AIC: " << qRound(k.value("spendableAic").toDouble()) << "\n"
        << "  Daily Net:     " << qRound(k.value("dailyCashflow").toDouble()) << " AIC/d\n"
        << "  Liquidation:   " << qRound(k.value("liquidationValue").toDouble()) << " AIC\n"
        << "  Goals:         " << k.value("goalsDone").toInt() << " / " << k.value("goalsTotal").toInt() << "\n";
    return 0;
}

} // namespace

int main(int argc, char *argv[]) {
    if (isCliInvocation(argc, argv))
        return runCli(argc, argv);

    QGuiApplication app(argc, argv);

    QString customDataDir;
#ifdef PRUNOPS_DEV_BUILD
    bool isDevBuild = true;
    QString customTitle = QStringLiteral("PRUN OPS DEV // APEX");
#else
    bool isDevBuild = false;
    QString customTitle = QStringLiteral("PRUN OPS // APEX");
#endif
    bool smokeTest = false;
    QString smokeLogPath;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        if (args[i] == QStringLiteral("--data-dir") && i + 1 < args.size()) {
            customDataDir = args[++i];
        } else if (args[i].startsWith(QStringLiteral("--data-dir="))) {
            customDataDir = args[i].mid(11);
        } else if (args[i] == QStringLiteral("--title") && i + 1 < args.size()) {
            customTitle = args[++i];
        } else if (args[i].startsWith(QStringLiteral("--title="))) {
            customTitle = args[i].mid(8);
        } else if (args[i] == QStringLiteral("--dev")) {
            isDevBuild = true;
        } else if (args[i] == QStringLiteral("--smoke-test")) {
            smokeTest = true;
        } else if (args[i] == QStringLiteral("--smoke-log") && i + 1 < args.size()) {
            smokeLogPath = args[++i];
        } else if (args[i].startsWith(QStringLiteral("--smoke-log="))) {
            smokeLogPath = args[i].mid(12);
        }
    }

    if (customTitle.contains(QStringLiteral("TEST"), Qt::CaseInsensitive)
        || customTitle.contains(QStringLiteral("DEV"), Qt::CaseInsensitive)) {
        isDevBuild = true;
    }

    app.setApplicationName(isDevBuild ? QStringLiteral("prunops-dev") : QStringLiteral("prunops"));
    app.setApplicationVersion(QStringLiteral(PRUNOPS_VERSION));

    QTemporaryDir smokeTempDir;
    if (smokeTest && customDataDir.isEmpty() && smokeTempDir.isValid())
        customDataDir = smokeTempDir.path();

    app.setDesktopFileName(isDevBuild ? QStringLiteral("prunops-test") : QStringLiteral("prunops"));
    app.setWindowIcon(isDevBuild
                          ? QIcon(QStringLiteral(":/prunops-dev.svg"))
                          : QIcon::fromTheme(QStringLiteral("prunops"), QIcon(QStringLiteral(":/prunops.svg"))));

    QQuickStyle::setStyle("Material");

    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    const bool isLookShot = !qEnvironmentVariable("OMARCHY_LOOK_SCREENSHOT").isEmpty();
    const bool allowAutoOnboarding = !smokeTest && (!isLookShot || qEnvironmentVariableIntValue("PRUNOPS_LOOK_ONBOARDING") == 1);
    Backend backend(customDataDir, {}, !isLookShot && !smokeTest);

    QQmlApplicationEngine engine;
    const QString bundledQmlDir = QCoreApplication::applicationDirPath() + QStringLiteral("/qml");
    if (QDir(bundledQmlDir).exists())
        engine.addImportPath(bundledQmlDir);

    QStringList qmlWarnings;
    QObject::connect(&engine, &QQmlEngine::warnings, &app, [&qmlWarnings](const QList<QQmlError> &errors) {
        for (const auto &e : errors)
            qmlWarnings << e.toString();
    });

    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("appWindowTitle", customTitle);
    engine.rootContext()->setContextProperty("allowAutoOnboarding", allowAutoOnboarding);
    engine.rootContext()->setContextProperty("isDevBuild", isDevBuild);
    engine.rootContext()->setContextProperty("appVersion", QStringLiteral(PRUNOPS_VERSION));
    engine.load(QUrl("qrc:/Main.qml"));

    auto writeTextFile = [](const QString &path, const QString &content) {
        if (path.isEmpty())
            return;
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
            f.write(content.toUtf8());
    };

    if (engine.rootObjects().isEmpty()) {
        const QString report = QStringLiteral(
            "PrUn Ops %1 failed to load QML interface.\n"
            "AppDir: %2\n"
            "LibraryPaths: %3\n"
            "QmlImportPaths: %4\n\n"
            "Errors:\n%5\n")
            .arg(QStringLiteral(PRUNOPS_VERSION),
                 QCoreApplication::applicationDirPath(),
                 QCoreApplication::libraryPaths().join(QStringLiteral("; ")),
                 engine.importPathList().join(QStringLiteral("; ")),
                 qmlWarnings.isEmpty() ? QStringLiteral("(no QML warnings captured)") : qmlWarnings.join(QStringLiteral("\n")));

        QTextStream(stderr) << report;
        if (!smokeLogPath.isEmpty())
            writeTextFile(smokeLogPath, report);

        const QString errLog = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + QStringLiteral("/startup-error.log");
        writeTextFile(errLog, report);

#ifdef _WIN32
        if (!smokeTest) {
            const std::wstring wmsg = report.toStdWString();
            MessageBoxW(nullptr, wmsg.c_str(), L"PrUn Ops — Startup Error", MB_OK | MB_ICONERROR);
        }
#endif
        return 1;
    }

    if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()))
        window->installEventFilter(new prun::OutsideClickUnfocusFilter(window));

    if (smokeTest) {
        QTimer::singleShot(300, &app, [&engine, &qmlWarnings, &smokeLogPath, &writeTextFile]() {
            const bool ok = !engine.rootObjects().isEmpty() && qmlWarnings.isEmpty();
            const QString summary = QStringLiteral(
                "%1\nVersion: %2\nAppDir: %3\nWarnings: %4\n")
                .arg(ok ? QStringLiteral("SMOKE_OK") : QStringLiteral("SMOKE_FAIL"),
                     QStringLiteral(PRUNOPS_VERSION),
                     QCoreApplication::applicationDirPath(),
                     qmlWarnings.isEmpty() ? QStringLiteral("none") : qmlWarnings.join(QStringLiteral("\n")));
            writeTextFile(smokeLogPath, summary);
            if (!ok)
                QTextStream(stderr) << summary;
            QCoreApplication::exit(ok ? 0 : 1);
        });
        return app.exec();
    }

    if (const QString shot = qEnvironmentVariable("OMARCHY_LOOK_SCREENSHOT"); !shot.isEmpty()) {
        const QStringList size = qEnvironmentVariable("OMARCHY_LOOK_SIZE").split('x');
        if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()); window && size.size() == 2)
            window->resize(size[0].toInt(), size[1].toInt());
        const QStringList keys = qEnvironmentVariable("OMARCHY_LOOK_KEYS").split(' ', Qt::SkipEmptyParts);
        for (int i = 0; i < keys.size(); ++i) {
            QTimer::singleShot(800 + i * 300, &app, [&engine, key = QKeySequence(keys[i])] {
                for (QObject *shortcut : engine.rootObjects().constFirst()->findChildren<QObject *>()) {
                    if (qstrcmp(shortcut->metaObject()->className(), "QQuickShortcut") == 0
                        && shortcut->property("enabled").toBool()
                        && QKeySequence(shortcut->property("sequence").toString()) == key) {
                        QMetaObject::invokeMethod(shortcut, "activated");
                        break;
                    }
                }
            });
        }
        const int delay = qEnvironmentVariableIsSet("OMARCHY_LOOK_DELAY_MS") ? qEnvironmentVariableIntValue("OMARCHY_LOOK_DELAY_MS") : 1500;
        QTimer::singleShot(800 + keys.size() * 300 + delay, &app, [&engine, shot] {
            if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()))
                window->grabWindow().save(shot);
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
