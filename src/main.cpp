// prunops — Prosperous Universe base planner and operations center.

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTextStream>
#include <QTimer>
#include <QUrl>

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
    app.setApplicationVersion("0.2.0");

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
    app.setApplicationName("prunops");
    app.setApplicationVersion("0.2.0");

    QString customDataDir;
    QString customTitle = QStringLiteral("PRUN OPS // APEX");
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
        }
    }

    app.setDesktopFileName("prunops");
    app.setWindowIcon(QIcon::fromTheme("prunops", QIcon(":/prunops.svg")));

    QQuickStyle::setStyle("Material");

    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    const bool isLookShot = !qEnvironmentVariable("OMARCHY_LOOK_SCREENSHOT").isEmpty();
    const bool allowAutoOnboarding = !isLookShot || qEnvironmentVariableIntValue("PRUNOPS_LOOK_ONBOARDING") == 1;
    Backend backend(customDataDir, {}, !isLookShot);

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("appWindowTitle", customTitle);
    engine.rootContext()->setContextProperty("allowAutoOnboarding", allowAutoOnboarding);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()))
        window->installEventFilter(new prun::OutsideClickUnfocusFilter(window));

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
