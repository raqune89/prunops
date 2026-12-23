#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>

#include "advisor.h"
#include "backend.h"
#include "fioclient.h"
#include "flightengine.h"
#include "focusfilter.h"
#include "galaxyindex.h"
#include "planstore.h"
#include "simulation.h"
#include "theme.h"
#include "translator.h"
#include "updatechecker.h"

namespace {

bool write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

QQuickItem *item(QQuickItem *from, const QString &name) {
    for (auto *child : from->childItems()) {
        if (child->objectName() == name)
            return child;
        if (auto *found = item(child, name))
            return found;
    }
    return nullptr;
}

QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

QStringList placeholders(const QString &text) {
    static const QRegularExpression placeholder("%L?(?:[1-9][0-9]?|n)");
    QStringList found;
    for (auto it = placeholder.globalMatch(text); it.hasNext();)
        found << it.next().captured();
    found.sort();
    return found;
}

QMap<QString, bool> translatables(const QString &folder, QStringList *problems) {
    QMap<QString, bool> found;
    for (const QFileInfo &info : QDir(folder).entryInfoList({"*.qml", "*.js", "*.cpp", "*.h"}, QDir::Files)) {
        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString code = QString::fromUtf8(file.readAll());
        qsizetype i = 0;
        auto literal = [&](QString *text) {
            const QChar quote = code[i++];
            for (; i < code.size() && code[i] != quote; ++i) {
                if (code[i] == '\\' && i + 1 < code.size()) {
                    const QChar escaped = code[++i];
                    const int digits = escaped == 'u' ? 4 : escaped == 'x' ? 2 : 0;
                    bool hex = false;
                    const ushort unit = code.mid(i + 1, digits).toUShort(&hex, 16);
                    if (digits && hex) {
                        *text += QChar(unit);
                        i += digits;
                    } else {
                        *text += escaped == 'n' ? QChar('\n') : escaped == 't' ? QChar('\t') : escaped;
                    }
                } else {
                    *text += code[i];
                }
            }
            ++i;
        };
        auto skipSpace = [&] {
            while (i < code.size() && code[i].isSpace())
                ++i;
        };
        while (i < code.size()) {
            const QChar c = code[i];
            if (code.mid(i, 2) == "//") {
                i = code.indexOf('\n', i);
                if (i < 0)
                    break;
            } else if (code.mid(i, 2) == "/*") {
                i = code.indexOf("*/", i + 2);
                if (i < 0)
                    break;
                i += 2;
            } else if (c == '"' || c == '\'') {
                QString skipped;
                literal(&skipped);
            } else if (c.isLetter() || c == '_') {
                const qsizetype start = i;
                while (i < code.size() && (code[i].isLetterOrNumber() || code[i] == '_'))
                    ++i;
                const QString word = code.mid(start, i - start);
                skipSpace();
                if ((word != "qsTr" && word != "tr") || i >= code.size() || code[i] != '(')
                    continue;
                ++i;
                skipSpace();
                if (i >= code.size() || (code[i] != '"' && code[i] != '\'')) {
                    *problems << info.fileName() + ": not a literal: " + code.mid(start, 40);
                    continue;
                }
                QString text;
                do {
                    literal(&text);
                    skipSpace();
                } while (i < code.size() && code[i] == '"');
                int depth = 0, commas = 0;
                while (i < code.size()) {
                    const QChar d = code[i];
                    if (d == '"' || d == '\'') {
                        QString skipped;
                        literal(&skipped);
                        continue;
                    }
                    if (d == '(' || d == '[' || d == '{')
                        ++depth;
                    else if ((d == ')' || d == ']' || d == '}') && depth-- == 0)
                        break;
                    else if (d == ',' && depth == 0)
                        ++commas;
                    ++i;
                }
                found[text] = found.value(text) || commas >= 2;
            } else {
                ++i;
            }
        }
    }
    return found;
}

} // namespace

class PrunOpsTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { QQuickStyle::setStyle("Material"); }

    void simulationMathMatchesPrunFormulas() {
        using namespace prun;
        // Harmonia fertility (-0.103745) -> 96.86%
        const double fert = SimulationEngine::fertilityEfficiency(-0.103745);
        QVERIFY(std::abs(fert - 0.96856) < 0.001);
        QCOMPARE(SimulationEngine::fertilityEfficiency(-1.0), 0.0);

        // Pioneer satisfaction weights
        const double baseSat = SimulationEngine::workforceSatisfaction(true, false, false);
        QVERIFY(std::abs(baseSat - (143.0 / 180.0)) < 0.0001);
        const double fullSat = SimulationEngine::workforceSatisfaction(true, true, true);
        QVERIFY(std::abs(fullSat - 1.0) < 0.0001);

        // Experts curve
        QCOMPARE(SimulationEngine::expertMultiplier(0), 1.0);
        QCOMPARE(SimulationEngine::expertMultiplier(1), 1.0306);
        QCOMPARE(SimulationEngine::expertMultiplier(5), 1.2840);

        // Harsh environment building mats
        PlanetInfo harsh;
        harsh.surface = false;     // gaseous -> AEF ceil(30/3) = 10
        harsh.pressure = 0.1;      // low -> SEA = 30
        harsh.gravity = 3.0;       // high -> BL = 1
        harsh.temperature = -40.0; // cold -> INS = 300
        const auto env = SimulationEngine::environmentalCosts(harsh, 30);
        QHash<QString, double> byT;
        for (const auto &m : env) byT[m.ticker] = m.amount;
        QCOMPARE(byT.value("AEF"), 10.0);
        QCOMPARE(byT.value("SEA"), 30.0);
        QCOMPARE(byT.value("BL"), 1.0);
        QCOMPARE(byT.value("INS"), 300.0);
    }

    void backendSimulatesHarmoniaAndPersistsPlans() {
        QTemporaryDir dir;
        Backend backend(dir.path(), dir.path() + "/.env", false);

        // Clean install starts with 0 plans
        QCOMPARE(backend.plansList().size(), 0);

        // Create a Harmonia plan (CM 25 + HB1x2 20 + FRMx2 60 + FPx1 12 + RIGx2 20 = 137 Area)
        backend.createPlan("Harmonia - Current", "ZV-896b");
        backend.setPlanBuildingCount("HB1", 2);
        backend.setPlanBuildingCount("FRM", 2);
        backend.setPlanBuildingCount("FP", 1);
        backend.setPlanBuildingCount("RIG", 2);
        QCOMPARE(backend.plansList().size(), 1);
        QCOMPARE(backend.activeSimulation().value("areaUsed").toInt(), 137);
        QVERIFY(backend.activeSimulation().value("dailyNetProfit").toDouble() > 5000.0);

        // Clone to Wave 1 (+1 HB1, +2 FRM -> 207 Area) and verify higher profit
        backend.cloneSelectedPlan();
        backend.adjustPlanBuildingCount("HB1", 1);
        backend.adjustPlanBuildingCount("FRM", 2);
        QCOMPARE(backend.activeSimulation().value("areaUsed").toInt(), 207);
        QVERIFY(backend.activeSimulation().value("dailyNetProfit").toDouble() > 10000.0);

        // Adjust building count, rename, and verify persistence across reload
        backend.adjustPlanBuildingCount("FRM", 1);
        backend.renameSelectedPlan("Harmonia - Wave 2");
        backend.setShipAlias("AVI-07SJN", "Hauler Alpha");
        QCOMPARE(backend.activeSimulation().value("areaUsed").toInt(), 237);
        QCOMPARE(backend.activePlan().value("name").toString(), QString("Harmonia - Wave 2"));

        Backend reloaded(dir.path(), dir.path() + "/.env", false);
        reloaded.setSelectedPlanIndex(1);
        QCOMPARE(reloaded.activeSimulation().value("areaUsed").toInt(), 237);
        QCOMPARE(reloaded.activePlan().value("name").toString(), QString("Harmonia - Wave 2"));
    }

    void cleanInstallAndDemoModeIsolation() {
        QTemporaryDir dir;
        Backend backend(dir.path(), {}, false);

        // Brand-new clean install has ZERO prior user data
        QCOMPARE(backend.plansList().size(), 0);
        QCOMPARE(backend.goalsList().size(), 0);
        QCOMPARE(backend.metricsList().size(), 0);
        QCOMPARE(backend.haulItems().size(), 0);
        QCOMPARE(backend.shoppingItems().size(), 0);
        QVERIFY(backend.settingsMap().value("companyCode").toString().isEmpty());
        QVERIFY(backend.settingsMap().value("homePlanet").toString().isEmpty());
        QVERIFY(backend.needsOnboarding());
        QVERIFY(!backend.demoMode());

        // Start in-memory Demo Mode -> rich mock company across all 6 screens
        backend.startDemoMode();
        QVERIFY(backend.demoMode());
        QCOMPARE(backend.plansList().size(), 2);
        QVERIFY(backend.goalsList().size() >= 3);
        QVERIFY(backend.completedGoalsList().size() >= 1);
        QVERIFY(backend.metricsList().size() >= 3);
        QCOMPARE(backend.haulItems().size(), 0);
        QVERIFY(backend.shoppingItems().size() > 0);
        QVERIFY(backend.repairSummary().value("dueCount").toInt() >= 1);
        QVERIFY(backend.recipeLeaderboard().size() >= 15);
        QVERIFY(backend.marketList().size() >= 25);

        // Mutating demo data must NOT write any files to disk
        backend.adjustPlanBuildingCount("FRM", 2);
        backend.addGoal("Phase 9", "Temp Demo Goal", "Milestone", 1, 0, false, "");
        backend.packSurplusIntoHaul();
        QVERIFY(backend.haulItems().size() > 0);
        backend.fitShoppingToBudgetAndHold();
        backend.logTodaySnapshot("Demo note");
        QVERIFY(!QFileInfo::exists(dir.filePath("plans.json")));
        QVERIFY(!QFileInfo::exists(dir.filePath("goals.json")));
        QVERIFY(!QFileInfo::exists(dir.filePath("metrics.json")));
        QVERIFY(!QFileInfo::exists(dir.filePath("haul.json")));
        QVERIFY(!QFileInfo::exists(dir.filePath("shopping.json")));

        // Exiting Demo Mode restores clean blank workspace
        backend.exitDemoMode();
        QVERIFY(!backend.demoMode());
        QCOMPARE(backend.plansList().size(), 0);
        QCOMPARE(backend.goalsList().size(), 0);
        QCOMPARE(backend.metricsList().size(), 0);
        QCOMPARE(backend.haulItems().size(), 0);
        QCOMPARE(backend.shoppingItems().size(), 0);

        // Marking onboarding seen persists across reload
        backend.markOnboardingSeen();
        QVERIFY(!backend.needsOnboarding());
        Backend reloaded(dir.path(), {}, false);
        QVERIFY(!reloaded.needsOnboarding());
    }

    void tourSavesAndRestoresSyncedLiveState() {
        QTemporaryDir dir;
        Backend backend(dir.path(), {}, false);

        // Simulate an already-synced real user with live settings, plans, goals, haul, shopping & metrics
        backend.saveSettings("livepilot", "readonly-key-123", "OPTC", "ZV-896b", "AI1", "Ask", "Bid", 500, 500, 252, 136);
        backend.createPlan("OPTC Harmonia Live", "ZV-896b");
        backend.createPlan("OPTC Wave 2", "ZV-896b");
        backend.setSelectedPlanIndex(1);
        backend.addGoal("Phase 1", "Real OPTC Milestone", "AIC", 250000, 50000, false, "Keep safe");
        backend.addHaulItem("RAT", 42);
        backend.addShoppingItem("COF", 15, "MANUAL", 1);
        backend.logTodaySnapshot("Pre-tour live snapshot");

        QVERIFY(!backend.demoMode());
        QCOMPARE(backend.plansList().size(), 2);
        QCOMPARE(backend.selectedPlanIndex(), 1);
        QCOMPARE(backend.goalsList().size(), 1);
        QCOMPARE(backend.haulItems().size(), 1);
        QCOMPARE(backend.shoppingItems().size(), 1);
        QCOMPARE(backend.metricsList().size(), 1);

        // Enter Tour / Demo Mode -> live state is saved & replaced by DEMO data
        backend.startDemoMode();
        QVERIFY(backend.demoMode());
        QVERIFY(backend.hasSavedLiveState());
        QCOMPARE(backend.settingsMap().value("companyCode").toString(), QString("DEMO"));
        QCOMPARE(backend.selectedPlanIndex(), 0);

        // Heavily mutate Demo Mode state during the tour
        backend.addGoal("Phase 9", "Demo Tour Junk Goal", "Milestone", 1, 0, false, "");
        backend.packSurplusIntoHaul();
        backend.addShoppingItem("MCG", 99, "MANUAL", 2);
        backend.logTodaySnapshot("Demo tour junk log");
        backend.createPlan("Demo Junk Plan", "ZV-896b");

        // Exit Demo Mode -> exact live OPTC state restored with ZERO trace of Demo data!
        backend.exitDemoMode();
        QVERIFY(!backend.demoMode());
        QVERIFY(!backend.hasSavedLiveState());
        QCOMPARE(backend.settingsMap().value("companyCode").toString(), QString("OPTC"));
        QCOMPARE(backend.fioUsername(), QString("livepilot"));
        QCOMPARE(backend.plansList().size(), 2);
        QCOMPARE(backend.plansList().at(0).toMap().value("name").toString(), QString("OPTC Harmonia Live"));
        QCOMPARE(backend.plansList().at(1).toMap().value("name").toString(), QString("OPTC Wave 2"));
        QCOMPARE(backend.selectedPlanIndex(), 1);
        QCOMPARE(backend.goalsList().size(), 1);
        QCOMPARE(backend.goalsList().at(0).toMap().value("title").toString(), QString("Real OPTC Milestone"));
        QCOMPARE(backend.haulItems().size(), 1);
        QCOMPARE(backend.haulItems().at(0).toMap().value("ticker").toString(), QString("RAT"));
        QCOMPARE(backend.haulItems().at(0).toMap().value("qty").toDouble(), 42.0);
        QCOMPARE(backend.shoppingItems().size(), 1);
        QCOMPARE(backend.shoppingItems().at(0).toMap().value("ticker").toString(), QString("COF"));
        QCOMPARE(backend.metricsList().size(), 1);
        QCOMPARE(backend.metricsList().at(0).toMap().value("notes").toString(), QString("Pre-tour live snapshot"));

        // Verify disk also has zero trace of Demo data by loading a fresh Backend from the same dir
        Backend reloaded(dir.path(), {}, false);
        QCOMPARE(reloaded.settingsMap().value("companyCode").toString(), QString("OPTC"));
        QCOMPARE(reloaded.plansList().size(), 2);
        QCOMPARE(reloaded.goalsList().size(), 1);
        QCOMPARE(reloaded.metricsList().size(), 1);
    }

    void advisorGeneratedGoalsAutoUpdateAndResolve() {
        QTemporaryDir dir;
        Backend backend(dir.path(), {}, false);

        // Create an active Harmonia base with FRM buildings and 0 Agriculture experts
        backend.saveSettings("pilot", "key", "OPTC", "ZV-896b", "AI1", "Ask", "Bid", 500, 500, 252, 136);
        backend.createPlan("Harmonia Live", "ZV-896b");
        backend.setPlanMeta("Harmonia Live", "ZV-896b", 500, true, "AUTO", 0.0, "");
        backend.setPlanBuildingCount("HB1", 2);
        backend.setPlanBuildingCount("FRM", 4);

        // Run auto-assess -> should include an expert goal (Assign 1st AGRICULTURE Expert)
        backend.autoAssessGoals(true);
        int expIdx = -1;
        for (int i = 0; i < backend.goalsList().size(); ++i) {
            const auto g = backend.goalsList().at(i).toMap();
            if (g.value("type").toString() == "Expert") {
                expIdx = i;
                QCOMPARE(g.value("readyToAck").toBool(), false);
                QCOMPARE(g.value("pct").toDouble(), 0.0);
                break;
            }
        }
        QVERIFY(expIdx >= 0);

        // Assigning the 1st AGRICULTURE expert automatically resolves the generated goal to 100% / Ready!
        backend.setPlanExpert("AGRICULTURE", 1);
        const auto resolved = backend.goalsList().at(expIdx).toMap();
        QCOMPARE(resolved.value("readyToAck").toBool(), true);
        QCOMPARE(resolved.value("pct").toDouble(), 100.0);
        QCOMPARE(resolved.value("status").toString(), QString("Ready ✓"));

        // Running AUTO-ASSESS again must PRESERVE the green Ready ✓ goal until user clicks ACK or X!
        const QString resolvedId = resolved.value("id").toString();
        backend.autoAssessGoals(true);
        bool stillPresentAndReady = false;
        for (const auto &v : backend.goalsList()) {
            const auto m = v.toMap();
            if (m.value("id").toString() == resolvedId && m.value("readyToAck").toBool())
                stillPresentAndReady = true;
        }
        QVERIFY(stillPresentAndReady);

        // Verify live FIO production efficiency accurately infers exact active experts (0-5)
        prun::CompanySnapshot snap;
        prun::ProductionLineInfo frm;
        frm.planetId = "ZV-896b"; frm.type = "farm"; frm.capacity = 4;
        frm.efficiency = 1.247367; frm.condition = 0.999408;
        prun::ProductionLineInfo fp;
        fp.planetId = "ZV-896b"; fp.type = "foodProcessor"; fp.capacity = 1;
        fp.efficiency = 1.068903; fp.condition = 0.999390;
        prun::ProductionLineInfo rig;
        rig.planetId = "ZV-896b"; rig.type = "rig"; rig.capacity = 2;
        rig.efficiency = 0.999390; rig.condition = 0.999390;
        snap.productionLines = {frm, fp, rig};

        prun::PlanetInfo harm;
        harm.naturalId = "ZV-896b";
        harm.fertility = -0.103745;
        harm.activeCogc = "ADVERTISING_AGRICULTURE";

        prun::GameData gd;
        gd.buildings["FRM"] = prun::BuildingInfo{"FRM", "farm", 30, "AGRICULTURE", {50, 0, 0, 0, 0}, {}, {}};
        gd.buildings["FP"]  = prun::BuildingInfo{"FP", "foodProcessor", 12, "FOOD_INDUSTRIES", {40, 0, 0, 0, 0}, {}, {}};
        gd.buildings["RIG"] = prun::BuildingInfo{"RIG", "rig", 10, "RESOURCE_EXTRACTION", {30, 0, 0, 0, 0}, {}, {}};

        const auto inferred = prun::SimulationEngine::inferLiveExpertsForPlanet("ZV-896b", snap, harm, gd);
        QCOMPARE(inferred.value("AGRICULTURE", -1), 1);
        QCOMPARE(inferred.value("FOOD_INDUSTRIES", -1), 2);
        QCOMPARE(inferred.value("RESOURCE_EXTRACTION", -1), 0);

        // Verify burn:watch stays open even if a consumable worsens below 7d (never falsely resolves!)
        snap.burnRows = {{"ZV-896b", "Harmonia", "COF", 1.5, 6.0, 4.0, false}}; // 4.0d (<7d)
        prun::AppSettings st;
        st.exchange = "AI1";
        const auto severeIssues = prun::AdvisorEngine::suggestGoals(snap, {}, gd, st, {}, 50);
        bool hasBurnUrgent = false, hasBurnWatch = false;
        for (const auto &s : severeIssues) {
            if (s.key == "burn:ZV-896b:COF") hasBurnUrgent = true;
            if (s.key == "burn:watch") hasBurnWatch = true;
        }
        QVERIFY(hasBurnUrgent);
        QVERIFY(hasBurnWatch);

        // Verify tier:settlers resolves directly from a live FIO HB2 site even before plan sync
        prun::SiteInfo settlerSite;
        settlerSite.planetId = "ZV-896b";
        settlerSite.buildingCounts["HB2"] = 1;
        snap.sites = {settlerSite};
        const auto afterSettler = prun::AdvisorEngine::suggestGoals(snap, {}, gd, st, {}, 50);
        for (const auto &s : afterSettler)
            QVERIFY(s.key != "tier:settlers");
    }

    void inspectorReturnsRichDetailsForAllEntities() {
        QTemporaryDir dir;
        Backend backend(dir.path(), {}, false);
        backend.startDemoMode();

        // Goal inspector
        const auto g = backend.inspectGoal(0);
        QVERIFY(!g.value("title").toString().isEmpty());
        QVERIFY(!g.value("detailLines").toStringList().isEmpty());

        // Material inspector (COF has live burn, holdings, CX prices, recipes)
        const auto m = backend.inspectMaterial("COF");
        QCOMPARE(m.value("ticker").toString(), QString("COF"));
        QVERIFY(m.value("ask").toDouble() > 0.0);
        QVERIFY(m.value("totalOwned").toDouble() > 0.0);
        QVERIFY(m.value("hasBurn").toBool());
        QVERIFY(!m.value("producedBy").toList().isEmpty());

        // Building inspector (FRM has capEx, costs, live instances, recipes)
        const auto b = backend.inspectBuilding("FRM");
        QCOMPARE(b.value("ticker").toString(), QString("FRM"));
        QVERIFY(b.value("capEx").toDouble() > 0.0);
        QVERIFY(b.value("liveCount").toInt() >= 4);
        QVERIFY(!b.value("recipes").toList().isEmpty());

        // Ship inspector (DMO-01AA)
        const auto sh = backend.inspectShip("DMO-01AA");
        QCOMPARE(sh.value("registration").toString(), QString("DMO-01AA"));
        QVERIFY(sh.value("ftlFuel").toDouble() > 0.0);

        // Planet inspector (ZV-896b Harmonia)
        const auto pl = backend.inspectPlanet("ZV-896b");
        QCOMPARE(pl.value("naturalId").toString(), QString("ZV-896b"));
        QVERIFY(pl.value("hasLiveBase").toBool());
        QVERIFY(!pl.value("resources").toList().isEmpty());

        // Active contract appears differentiated at top of Goals and opens CONTD inspector
        QVERIFY(backend.activeContractCount() >= 1);
        const auto firstGoalRow = backend.goalsList().at(0).toMap();
        QCOMPARE(firstGoalRow.value("isContract").toBool(), true);
        QCOMPARE(firstGoalRow.value("phase").toString(), QString("CONTRACT"));
        const auto cont = backend.inspectContract(firstGoalRow.value("contractId").toString());
        QCOMPARE(cont.value("contractLocalId").toString(), QString("401"));
        QCOMPARE(cont.value("totalCount").toInt(), 3);
        QCOMPARE(cont.value("fulfilledCount").toInt(), 1);

        // Verify FioClient::parseContractsJson parses PrUn CLOSED (active) + fulfilled contracts accurately
        prun::CompanySnapshot cSnap;
        const QByteArray sampleJson = R"JSON([
            {"ContractLocalId":"EJMUQDM","Name":null,"Party":"CUSTOMER","Status":"CLOSED",
             "PartnerName":"Antares Chief Scientist","DueDateEpochMs":1999999999000,
             "Conditions":[
                {"ConditionIndex":2,"Type":"COMEX_PURCHASE_PICKUP","Party":"CUSTOMER","Status":"PENDING","MaterialTicker":"BTA","MaterialAmount":7,"Address":"Harmonia (ZV-896b)"},
                {"ConditionIndex":0,"Type":"EXPLORATION","Party":"CUSTOMER","Status":"PENDING","Address":"Halcyon (YK-005d)"}
             ]},
            {"ContractLocalId":"776","Name":"Old Done","Party":"PROVIDER","Status":"FULFILLED","Conditions":[]}
        ])JSON";
        prun::FioClient::parseContractsJson(sampleJson, cSnap);
        QCOMPARE(cSnap.contracts.size(), 2);
        QCOMPARE(cSnap.contracts.at(0).contractLocalId, QString("EJMUQDM"));
        QCOMPARE(cSnap.contracts.at(0).status, QString("CLOSED"));
        // Conditions must be sorted by ConditionIndex ascending (0 before 2)
        QCOMPARE(cSnap.contracts.at(0).conditions.at(0).conditionIndex, 0);
        QCOMPARE(cSnap.contracts.at(0).conditions.at(0).type, QString("EXPLORATION"));
        QCOMPARE(cSnap.contracts.at(0).conditions.at(1).materialTicker, QString("BTA"));
        QCOMPARE(cSnap.contracts.at(0).conditions.at(1).materialAmount, 7);

        backend.exitDemoMode();
    }

    void planStoreImportsDotEnvReadOnly() {
        QTemporaryDir dir;
        const QString envFile = dir.filePath(".env");
        QVERIFY(write(envFile, "FIO_USERNAME=Raqune\nFIO_API_KEY=\"secret-key\"\nEXCHANGE=AI1\n"));

        prun::PlanStore store(dir.filePath("data"), envFile);
        const auto settings = store.loadSettings();
        QCOMPARE(settings.fioUsername, QString("Raqune"));
        QCOMPARE(settings.fioApiKey, QString("secret-key"));
        QCOMPARE(settings.exchange, QString("AI1"));
    }

    void advisorSuggestsGoalsAndDetectsExchange() {
        using namespace prun;
        QHash<QString, double> cisBalances{{QStringLiteral("CIS"), 120000.0}, {QStringLiteral("AIC"), 5000.0}};
        QCOMPARE(AdvisorEngine::detectExchangeFromBalances(cisBalances), QString("CI1"));

        QTemporaryDir dir;
        Backend backend(dir.path(), dir.path() + "/.env", false);
        backend.createPlan("Harmonia", "ZV-896b");
        backend.setPlanMeta("Harmonia", "ZV-896b", 500, true, "AUTO", 0.0, "");
        backend.setPlanBuildingCount("HB1", 2);
        backend.setPlanBuildingCount("FRM", 2);
        // Goals are NEVER auto-generated until requested by the user
        QCOMPARE(backend.goalsList().size(), 0);

        // User requests AUTO-ASSESS -> generates up to 10 goals
        backend.autoAssessGoals(true);
        QVERIFY(backend.goalsList().size() > 0);
        QVERIFY(backend.goalsList().size() <= 10);

        // Edit and step manual goal
        backend.updateGoal(0, "Phase 2", "Updated Goal", "Expert", 3, 1, false, "In Progress", "Edited");
        QCOMPARE(backend.goalsList().at(0).toMap().value("title").toString(), QString("Updated Goal"));
        backend.adjustGoalCurrent(0, 1);
        QCOMPARE(backend.goalsList().at(0).toMap().value("current").toDouble(), 2.0);

        // Acknowledge completion -> moves to Completed archive with date, then restore
        const int activeBefore = backend.goalsList().size();
        backend.acknowledgeGoal(0);
        QCOMPARE(backend.goalsList().size(), activeBefore - 1);
        QCOMPARE(backend.completedGoalsList().size(), 1);
        QVERIFY(!backend.completedGoalsList().at(0).toMap().value("completedDate").toString().isEmpty());

        const int origIdx = backend.completedGoalsList().at(0).toMap().value("index").toInt();
        backend.restoreGoal(origIdx);
        QCOMPARE(backend.completedGoalsList().size(), 0);
        QCOMPARE(backend.goalsList().size(), activeBefore);
    }

    void productionQueueInputsAndSafeSell() {
        using namespace prun;
        // Verify FioClient::parseProductionJson sums inputs ONLY for unstarted (queued) orders
        const QByteArray prodJson = R"([
            {
                "PlanetNaturalId": "ZV-896b",
                "PlanetName": "Harmonia",
                "Type": "foodProcessor",
                "Capacity": 1,
                "Efficiency": 1.07,
                "Orders": [
                    {
                        "StartedEpochMs": 1700000000000,
                        "DurationMs": 20000000,
                        "Inputs": [{"MaterialTicker": "GRN", "MaterialAmount": 10}],
                        "Outputs": [{"MaterialTicker": "RAT", "MaterialAmount": 10}]
                    },
                    {
                        "StartedEpochMs": null,
                        "DurationMs": 20000000,
                        "Inputs": [
                            {"MaterialTicker": "GRN", "MaterialAmount": 2},
                            {"MaterialTicker": "VEG", "MaterialAmount": 2}
                        ],
                        "Outputs": [{"MaterialTicker": "RAT", "MaterialAmount": 10}]
                    },
                    {
                        "StartedEpochMs": 0,
                        "DurationMs": 8000000,
                        "Inputs": [{"MaterialTicker": "H2O", "MaterialAmount": 10}],
                        "Outputs": [{"MaterialTicker": "DW", "MaterialAmount": 7}]
                    }
                ]
            },
            {
                "PlanetNaturalId": "ZV-896b",
                "PlanetName": "Harmonia",
                "Type": "farm",
                "Capacity": 2,
                "Efficiency": 1.21,
                "Orders": [
                    {
                        "StartedEpochMs": 1700000000000,
                        "DurationMs": 20000000,
                        "Inputs": [{"MaterialTicker": "H2O", "MaterialAmount": 4}],
                        "Outputs": [{"MaterialTicker": "GRN", "MaterialAmount": 20}]
                    }
                ]
            }
        ])";
        CompanySnapshot snap;
        FioClient::parseProductionJson(prodJson, snap);
        const auto &lines = snap.productionLines;
        QCOMPARE(lines.size(), 2);
        QCOMPARE(lines.first().activeOrders, 1);
        QCOMPARE(lines.first().queuedOrders, 2);
        // Active order's 10 GRN is already consumed on start; only queued orders count
        QCOMPARE(lines.first().queuedInputs.value("GRN"), 2.0);
        QCOMPARE(lines.first().queuedInputs.value("VEG"), 2.0);
        QCOMPARE(lines.first().queuedInputs.value("H2O"), 10.0);
        QVERIFY(lines.first().dailyInputs.value("H2O") > 0.0);
        QVERIFY(lines.at(1).dailyOutputs.value("GRN") > lines.first().dailyInputs.value("GRN"));

        // Verify Backend computes queued + safeSell + packSurplusIntoHaul using LIVE production
        QTemporaryDir dir;
        const QString cacheDir = dir.filePath("cache");
        QDir().mkpath(cacheDir);
        QVERIFY(write(cacheDir + "/company_production.json", prodJson));
        QVERIFY(write(cacheDir + "/company_storage.json", R"([
            {
                "Type": "STORE",
                "AddressableId": "site-1",
                "Name": "ZV-896b",
                "StorageItems": [
                    {"MaterialTicker": "GRN", "MaterialAmount": 200},
                    {"MaterialTicker": "VEG", "MaterialAmount": 1},
                    {"MaterialTicker": "SF",  "MaterialAmount": 500}
                ]
            }
        ])"));
        QVERIFY(write(cacheDir + "/company_sites.json", R"([
            {"SiteId": "site-1", "PlanetIdentifier": "ZV-896b", "PlanetName": "Harmonia", "Buildings": []}
        ])"));

        Backend backend(dir.path(), dir.path() + "/.env", false);
        QVariantMap grnRow, vegRow, pgRow;
        for (const QVariant &v : backend.burnList()) {
            const auto m = v.toMap();
            if (m.value("ticker").toString() == "GRN") grnRow = m;
            if (m.value("ticker").toString() == "VEG") vegRow = m;
            if (m.value("ticker").toString() == "PG") pgRow = m;
        }
        // PG is NOT in live production orders -> must NOT appear in live burn!
        QVERIFY(pgRow.isEmpty());
        QVERIFY(!grnRow.isEmpty());
        QVERIFY(!vegRow.isEmpty());
        QCOMPARE(grnRow.value("queued").toDouble(), 2.0);
        QVERIFY(grnRow.value("safeSell").toInt() > 0);
        // VEG has 1 in stock but 2 needed for queued FP orders -> SHORT Q! and 0 safeSell
        QCOMPARE(vegRow.value("status").toString(), QString("SHORT Q!"));
        QCOMPARE(vegRow.value("safeSell").toInt(), 0);

        // Pack surplus loads GRN (and never loads fuel SF)
        backend.packSurplusIntoHaul();
        bool hasGrn = false, hasSf = false;
        for (const QVariant &v : backend.haulItems()) {
            const QString t = v.toMap().value("ticker").toString();
            if (t == "GRN") hasGrn = true;
            if (t == "SF") hasSf = true;
        }
        QVERIFY(hasGrn);
        QVERIFY(!hasSf);
    }

    void roundTripShoppingAndBudgetFit() {
        QTemporaryDir dir;
        const QString cacheDir = dir.filePath("cache");
        QDir().mkpath(cacheDir);
        // Company has 20,000 AIC liquid cash
        QVERIFY(write(cacheDir + "/company_balances.json", R"([{"Currency":"AIC","Amount":20000}])"));

        Backend backend(dir.path(), dir.path() + "/.env", false);
        backend.clearHaul();
        backend.addHaulItem("RAT", 200); // ~47,400 AIC outbound sales -> buying power ~67,400 AIC

        // Add urgent fuel (prio 0) and a huge manual order (prio 2) that exceeds cash & hold
        backend.addShoppingItem("FF", 100, "FUEL", 0);
        backend.addShoppingItem("COF", 500, "MANUAL", 2); // 500 * 1300 = 650,000 AIC -> OVER BUDGET

        QCOMPARE(backend.tripSummary().value("verdict").toString(), QString("OVER BUDGET"));
        QVERIFY(backend.tripSummary().value("cashAfterShop").toDouble() < 0.0);

        // Fit to budget & hold: FF (priority 0) stays intact at 100, COF scales down to what fits
        backend.fitShoppingToBudgetAndHold();
        QVERIFY(backend.tripSummary().value("cashAfterShop").toDouble() >= 0.0);
        QVERIFY(backend.tripSummary().value("inHoldPct").toDouble() <= 100.0);
        QVERIFY(backend.tripSummary().value("verdict").toString() == QString("WORTH IT")
                || backend.tripSummary().value("verdict").toString() == QString("OK TRIP"));

        // Verify shopping list persisted to disk across reload
        Backend reloaded(dir.path(), dir.path() + "/.env", false);
        QVERIFY(reloaded.shoppingItems().size() >= 1);
        QCOMPARE(reloaded.shoppingItems().at(0).toMap().value("ticker").toString(), QString("FF"));
        QCOMPARE(reloaded.shoppingItems().at(0).toMap().value("qty").toDouble(), 100.0);

        // Verify ticker-based +1/+10/+100 and -1/-10/-100 shopping adjustments & quick info
        reloaded.adjustShoppingTicker("FF", 10.0, "MANUAL", 2);
        QCOMPARE(reloaded.shoppingQtyForTicker("FF"), 110.0);
        reloaded.adjustShoppingTicker("FF", -100.0, "MANUAL", 2);
        QCOMPARE(reloaded.shoppingQtyForTicker("FF"), 10.0);
        const QVariantMap qinfo = reloaded.materialQuickInfo("FF");
        QCOMPARE(qinfo.value("ticker").toString(), QString("FF"));
        QCOMPARE(qinfo.value("inShopping").toDouble(), 10.0);
        reloaded.adjustShoppingTicker("FF", -10.0, "MANUAL", 2);
        QCOMPARE(reloaded.shoppingQtyForTicker("FF"), 0.0);

        // Verify Outbound Haul custom & +/-100 stepper adjustments + UI zoom persistence
        reloaded.adjustHaulTicker("RAT", 100.0);
        QCOMPARE(reloaded.haulItems().at(0).toMap().value("qty").toDouble(), 300.0);
        reloaded.adjustHaulTicker("RAT", -100.0);
        QCOMPARE(reloaded.haulItems().at(0).toMap().value("qty").toDouble(), 200.0);
        reloaded.adjustUiZoom(0.20);
        QCOMPARE(reloaded.uiZoom(), 1.20);
        reloaded.setUiZoom(9.0);
        QCOMPARE(reloaded.uiZoom(), 1.50);
        Backend reloadedZoom(dir.path(), dir.path() + "/.env", false);
        QCOMPARE(reloadedZoom.uiZoom(), 1.50);
    }

    void liveProductionAutoFillsPlanRecipes() {
        QTemporaryDir dir;
        const QString cacheDir = dir.filePath("cache");
        QDir().mkpath(cacheDir);
        QVERIFY(write(cacheDir + "/company_production.json", R"([
            {
                "PlanetNaturalId": "ZV-896b",
                "PlanetName": "Harmonia",
                "Type": "foodProcessor",
                "Capacity": 1,
                "Efficiency": 1.07,
                "Orders": [
                    {
                        "StartedEpochMs": 1700000000000,
                        "DurationMs": 8100000,
                        "Inputs": [{"MaterialTicker": "H2O", "MaterialAmount": 10}],
                        "Outputs": [{"MaterialTicker": "DW", "MaterialAmount": 7}]
                    },
                    {
                        "StartedEpochMs": null,
                        "DurationMs": 20200000,
                        "Inputs": [
                            {"MaterialTicker": "BEA", "MaterialAmount": 1},
                            {"MaterialTicker": "GRN", "MaterialAmount": 1},
                            {"MaterialTicker": "VEG", "MaterialAmount": 1}
                        ],
                        "Outputs": [{"MaterialTicker": "RAT", "MaterialAmount": 10}]
                    }
                ]
            },
            {
                "PlanetNaturalId": "ZV-896b",
                "PlanetName": "Harmonia",
                "Type": "rig",
                "Capacity": 2,
                "Efficiency": 1.0,
                "Orders": [
                    {
                        "StartedEpochMs": 1700000000000,
                        "DurationMs": 20160000,
                        "Inputs": [],
                        "Outputs": [{"MaterialTicker": "H2O", "MaterialAmount": 6}]
                    }
                ]
            }
        ])"));

        Backend backend(dir.path(), dir.path() + "/.env", false);
        backend.createPlan("Harmonia", "ZV-896b");
        backend.setPlanBuildingCount("FP", 1);
        backend.setPlanBuildingCount("RIG", 2);
        backend.setPlanSyncLiveRecipes(true);
        const auto recs = backend.activePlanRecipes();
        QCOMPARE(recs.size(), 3); // FP DW + FP RAT + RIG H2O
        QStringList ids;
        for (const QVariant &v : recs)
            ids << v.toMap().value("recipeId").toString();
        QVERIFY(ids.contains("FP:10xH2O=>7xDW"));
        QVERIFY(ids.contains("FP:1xBEA-1xGRN-1xVEG=>10xRAT"));
        QVERIFY(ids.contains("RIG:H2O"));
        QVERIFY(!ids.contains("FP:10xH2O-1xPG=>10xDW"));

        // Manual edit automatically pauses auto-sync so future syncs don't overwrite user tweaks
        backend.removePlanRecipe(0);
        QCOMPARE(backend.activePlan().value("syncLiveRecipes").toBool(), false);
        QCOMPARE(backend.activePlanRecipes().size(), 2);

        // One-click SYNC LIVE restores exact live mix on demand
        backend.syncActivePlanRecipesFromLive();
        QCOMPARE(backend.activePlanRecipes().size(), 3);
    }

    void repairsTrackingAndShopping() {
        QTemporaryDir dir;
        const QString cacheDir = dir.filePath("cache");
        QDir().mkpath(cacheDir);

        // One degraded FRM (75% -> REPAIR!), one healthy HB1 (98% -> OK), and one degraded ship (78% -> REPAIR!)
        QVERIFY(write(cacheDir + "/company_sites.json", R"([
            {
                "SiteId": "site-1",
                "PlanetIdentifier": "ZV-896b",
                "PlanetName": "Harmonia",
                "Buildings": [
                    {
                        "BuildingTicker": "FRM",
                        "Condition": 0.75,
                        "RepairMaterials": [
                            {"MaterialTicker": "BBH", "MaterialAmount": 2},
                            {"MaterialTicker": "MCG", "MaterialAmount": 10}
                        ]
                    },
                    {
                        "BuildingTicker": "HB1",
                        "Condition": 0.98,
                        "RepairMaterials": [
                            {"MaterialTicker": "BDE", "MaterialAmount": 1}
                        ]
                    }
                ]
            }
        ])"));
        QVERIFY(write(cacheDir + "/company_ships.json", R"({
            "Ships": [
                {
                    "ShipId": "ship-1",
                    "Registration": "AVI-07SJN",
                    "Name": "Hauler 1",
                    "Location": "Harmonia",
                    "Condition": 0.78,
                    "RepairMaterials": [
                        {"MaterialTicker": "BHP", "Amount": 3}
                    ]
                }
            ]
        })"));
        // Base Store already has 10 MCG (covers FRM's MCG) and 0 BBH
        QVERIFY(write(cacheDir + "/company_storage.json", R"([
            {
                "Type": "STORE",
                "AddressableId": "site-1",
                "Name": "ZV-896b",
                "StorageItems": [{"MaterialTicker": "MCG", "MaterialAmount": 10}]
            }
        ])"));

        Backend backend(dir.path(), dir.path() + "/.env", false);
        QCOMPARE(backend.repairSummary().value("dueCount").toInt(), 2);
        QCOMPARE(backend.repairList().size(), 3);
        // Most degraded asset sorted first (FRM at 75%)
        QCOMPARE(backend.repairList().at(0).toMap().value("asset").toString(), QString("FRM"));
        QCOMPARE(backend.repairList().at(0).toMap().value("status").toString(), QString("REPAIR!"));

        // Add due repairs (<=80%) -> should add 2 BBH + 3 BHP (MCG covered by base store, BDE skipped at 98%)
        backend.addRepairsToShopping(80.0);
        QHash<QString, int> shopped;
        for (const QVariant &v : backend.shoppingItems())
            shopped[v.toMap().value("ticker").toString()] = v.toMap().value("qty").toInt();
        QCOMPARE(shopped.value("BBH"), 2);
        QCOMPARE(shopped.value("BHP"), 3);
        QVERIFY(!shopped.contains("MCG"));
        QVERIFY(!shopped.contains("BDE"));
    }

    void galaxyIndexComputesBfsJumpsAndFilters() {
        using namespace prun;
        GalaxyIndex idx;
        idx.setSystems({
            {"sys-hub", "ZV-307", "Antares I", 0.0, 0.0, 0.0, {}, {"sys-1"}},
            {"sys-1", "ZV-896", "Antares IV", 0.0, 0.0, 0.0, {}, {"sys-hub", "sys-2"}},
            {"sys-2", "XX-001", "Far Star", 0.0, 0.0, 0.0, {}, {"sys-1"}}
        });

        PlanetInfo p1;
        p1.naturalId = "ZV-896b";
        p1.name = "Harmonia";
        p1.systemId = "sys-1";
        p1.fertility = -0.1;
        p1.surface = true;
        p1.gravity = 1.39;
        p1.temperature = 17.3;
        p1.pressure = 1.44;
        p1.activeCogc = "ADVERTISING_AGRICULTURE";
        p1.resources = {{QString(), "H2O", "LIQUID", 0.367}};

        PlanetInfo p2;
        p2.naturalId = "XX-001a";
        p2.name = "Ice Rock";
        p2.systemId = "sys-2";
        p2.fertility = -1.0;
        p2.surface = true;
        p2.gravity = 1.0;
        p2.temperature = -60.0; // harsh
        p2.pressure = 1.0;
        p2.resources = {{QString(), "FEO", "MINERAL", 0.5}};

        idx.setPlanets({p1, p2});

        PlanetFilter f;
        f.exchange = "AI1";
        f.normalEnvOnly = true;
        f.fertileOnly = true;
        f.resourceTicker = "H2O";
        f.maxJumps = 1;
        const auto res = idx.search(f);
        QCOMPARE(res.size(), 1);
        QCOMPARE(res.first().naturalId, QString("ZV-896b"));
        QCOMPARE(res.first().jumpsToExchange, 1);
    }

    void themeExposesCrossPlatformApexPalette() {
        Theme theme;
        QCOMPARE(theme.accent(), QColor("#f7a600"));
        QCOMPARE(theme.accentForeground(), QColor("#1a1a1a"));
        QCOMPARE(theme.background(), QColor("#1c1f24"));
        QCOMPARE(theme.header(), QColor("#26343e"));
        QVERIFY(!theme.light());
        QCOMPARE(theme.radius(), 0);
        // Category-colored ticker chips differ by industry
        QVERIFY(theme.tickerBg("RAT") != theme.tickerBg("GRN"));
        QVERIFY(theme.tickerBg("H2O") != theme.tickerBg("MCG"));
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "pt-BR\n"));
        QVERIFY(write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})"));
        QVERIFY(write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void updateCheckerParsesReleasesAndVerifiesSha256() {
        QCOMPARE(prun::UpdateChecker::normalizeVersion("v0.1.7"), QString("0.1.7"));
        QVERIFY(prun::UpdateChecker::isNewerVersion("v0.1.7", "0.1.6"));
        QVERIFY(prun::UpdateChecker::isNewerVersion("0.1.10", "0.1.9"));
        QVERIFY(prun::UpdateChecker::isNewerVersion("0.2.0", "0.1.99"));
        QVERIFY(!prun::UpdateChecker::isNewerVersion("v0.1.6", "0.1.6"));
        QVERIFY(!prun::UpdateChecker::isNewerVersion("v0.1.5", "0.1.6"));
        // SemVer 2.0 pre-release comparison (Dev track)
        QVERIFY(prun::UpdateChecker::isNewerVersion("0.3.0-dev.3", "0.3.0-dev.2"));
        QVERIFY(prun::UpdateChecker::isNewerVersion("0.3.0-dev.10", "0.3.0-dev.2"));
        QVERIFY(prun::UpdateChecker::isNewerVersion("0.3.0", "0.3.0-dev.3"));
        QVERIFY(!prun::UpdateChecker::isNewerVersion("0.3.0-dev.3", "0.3.0"));
        QVERIFY(!prun::UpdateChecker::isNewerVersion("0.3.0-dev.2", "0.3.0-dev.3"));

        const QByteArray relArrayJson =
            "["
            "{\"tag_name\":\"v0.3.0-dev.3\",\"draft\":false,\"prerelease\":true,"
            "\"html_url\":\"https://github.com/raqune89/prunops-dev/releases/tag/v0.3.0-dev.3\","
            "\"body\":\"Dev test release\",\"assets\":[]}"
            "]";
        const QVariantMap devParsed = prun::UpdateChecker::parseLatestReleaseJson(relArrayJson, "0.3.0-dev.2", true);
        QCOMPARE(devParsed.value("valid").toBool(), true);
        QCOMPARE(devParsed.value("hasUpdate").toBool(), true);
        QCOMPARE(devParsed.value("version").toString(), QString("0.3.0-dev.3"));
        const QVariantMap prodIgnored = prun::UpdateChecker::parseLatestReleaseJson(relArrayJson, "0.3.0-dev.2", false);
        QCOMPARE(prodIgnored.value("valid").toBool(), false);

#ifdef PRUNOPS_DEV_BUILD
#ifdef __linux__
        const QByteArray relJson =
            "{"
            "\"tag_name\":\"v0.1.7\","
            "\"draft\":false,"
            "\"prerelease\":false,"
            "\"html_url\":\"https://github.com/raqune89/prunops-dev/releases/tag/v0.1.7\","
            "\"body\":\"### Added\\n- Auto-update support\","
            "\"assets\":["
            "  {\"name\":\"prunops-dev-linux-x86_64\",\"size\":34446729,\"url\":\"https://api.example.invalid/assets/1\",\"browser_download_url\":\"https://example.invalid/setup.exe\"},"
            "  {\"name\":\"SHA256SUMS.txt\",\"size\":188,\"url\":\"https://api.example.invalid/assets/2\",\"browser_download_url\":\"https://example.invalid/SHA256SUMS.txt\"}"
            "]"
            "}";
#else
        const QByteArray relJson =
            "{"
            "\"tag_name\":\"v0.1.7\","
            "\"draft\":false,"
            "\"prerelease\":false,"
            "\"html_url\":\"https://github.com/raqune89/prunops-dev/releases/tag/v0.1.7\","
            "\"body\":\"### Added\\n- Auto-update support\","
            "\"assets\":["
            "  {\"name\":\"prunops-dev-windows-x64-setup.exe\",\"size\":34446729,\"url\":\"https://api.example.invalid/assets/1\",\"browser_download_url\":\"https://example.invalid/setup.exe\"},"
            "  {\"name\":\"SHA256SUMS.txt\",\"size\":188,\"url\":\"https://api.example.invalid/assets/2\",\"browser_download_url\":\"https://example.invalid/SHA256SUMS.txt\"}"
            "]"
            "}";
#endif
#else
#ifdef __linux__
        const QByteArray relJson =
            "{"
            "\"tag_name\":\"v0.1.7\","
            "\"draft\":false,"
            "\"prerelease\":false,"
            "\"html_url\":\"https://github.com/raqune89/prunops/releases/tag/v0.1.7\","
            "\"body\":\"### Added\\n- Auto-update support\","
            "\"assets\":["
            "  {\"name\":\"prunops-linux-x86_64\",\"size\":34446729,\"url\":\"https://api.example.invalid/assets/1\",\"browser_download_url\":\"https://example.invalid/setup.exe\"},"
            "  {\"name\":\"SHA256SUMS.txt\",\"size\":188,\"url\":\"https://api.example.invalid/assets/2\",\"browser_download_url\":\"https://example.invalid/SHA256SUMS.txt\"}"
            "]"
            "}";
#else
        const QByteArray relJson =
            "{"
            "\"tag_name\":\"v0.1.7\","
            "\"draft\":false,"
            "\"prerelease\":false,"
            "\"html_url\":\"https://github.com/raqune89/prunops/releases/tag/v0.1.7\","
            "\"body\":\"### Added\\n- Auto-update support\","
            "\"assets\":["
            "  {\"name\":\"prunops-windows-x64-setup.exe\",\"size\":34446729,\"url\":\"https://api.example.invalid/assets/1\",\"browser_download_url\":\"https://example.invalid/setup.exe\"},"
            "  {\"name\":\"SHA256SUMS.txt\",\"size\":188,\"url\":\"https://api.example.invalid/assets/2\",\"browser_download_url\":\"https://example.invalid/SHA256SUMS.txt\"}"
            "]"
            "}";
#endif
#endif
        const QVariantMap parsed = prun::UpdateChecker::parseLatestReleaseJson(relJson, "0.1.6");
        QCOMPARE(parsed.value("valid").toBool(), true);
        QCOMPARE(parsed.value("hasUpdate").toBool(), true);
        QCOMPARE(parsed.value("version").toString(), QString("0.1.7"));
        QCOMPARE(parsed.value("setupUrl").toString(), QString("https://example.invalid/setup.exe"));
        QCOMPARE(parsed.value("setupApiUrl").toString(), QString("https://api.example.invalid/assets/1"));
        QCOMPARE(parsed.value("checksumsUrl").toString(), QString("https://example.invalid/SHA256SUMS.txt"));

        // Verify SHA-256 parsing and file verification
        QTemporaryDir dir;
        const QString dummyExe = dir.filePath("prunops-windows-x64-setup.exe");
        QVERIFY(write(dummyExe, "prunops-test-binary-payload"));
        const QString actualHash = prun::UpdateChecker::sha256FileHex(dummyExe);
        QCOMPARE(actualHash.size(), 64);
        const QByteArray sums = (actualHash + "  prunops-windows-x64-setup.exe\n"
                                 "0000000000000000000000000000000000000000000000000000000000000000  prunops-windows-x64.zip\n").toUtf8();
        QCOMPARE(prun::UpdateChecker::extractExpectedSha256(sums, "prunops-windows-x64-setup.exe"), actualHash);

#ifdef __linux__
        const QString staged = dir.filePath("staged-bin");
        const QString target = dir.filePath("target-bin");
        QVERIFY(write(staged, "new-binary"));
        QVERIFY(write(target, "old-binary"));
        QString repErr;
        QVERIFY2(prun::UpdateChecker::atomicReplaceExecutable(staged, target, &repErr), qPrintable(repErr));
        QFile checkBin(target);
        QVERIFY(checkBin.open(QIODevice::ReadOnly));
        QCOMPARE(checkBin.readAll(), QByteArray("new-binary"));
        QVERIFY(QFileInfo(target).isExecutable());
#endif

        // Verify update preference persists across reload
        Backend backend(dir.filePath("data"), dir.filePath(".env"), false);
        QCOMPARE(backend.checkUpdatesOnLaunch(), true);
        backend.setCheckUpdatesOnLaunch(false);
        Backend reloaded(dir.filePath("data"), dir.filePath(".env"), false);
        QCOMPARE(reloaded.checkUpdatesOnLaunch(), false);

        // Verify changelog extraction since previous version
        const QString md =
            "# Changelog\n\n"
            "## [0.1.2] - 2026-12-22\n"
            "- New feature A\n\n"
            "## [0.1.1] - 2026-12-21\n"
            "- Old feature B\n";
        const QString since = prun::UpdateChecker::extractChangelogSince(md, "0.1.1", "0.1.2");
        QVERIFY(since.contains("0.1.2"));
        QVERIFY(since.contains("New feature A"));
        QVERIFY(!since.contains("Old feature B"));
        QVERIFY(reloaded.fullChangelogText().contains("0.1.2"));
    }

    void englishCatalogListsEveryString() {
        const QString sources = QFileInfo(QFINDTESTDATA("../src/Main.qml")).absolutePath();
        QStringList problems;
        const QMap<QString, bool> used = translatables(sources, &problems);
        const QJsonObject english = readCatalog(sources + "/i18n/en.json");
        for (auto it = used.begin(); it != used.end(); ++it) {
            const QJsonValue value = english.value(it.key());
            if (value.isUndefined())
                problems << "missing from en.json: " + it.key();
            else if (it.value() && (value.toObject().keys() != QStringList{"one", "other"}
                                    || value.toObject().value("other").toString() != it.key()))
                problems << "counted, so needs its one and other forms: " + it.key();
            else if (!it.value() && value.toString() != it.key())
                problems << "should be itself: " + it.key();
        }
        for (const QString &key : english.keys())
            if (!used.contains(key))
                problems << "in en.json but no source translates it: " + key;
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void catalogsMatchTheEnglishOne() {
        const QString folder = QFileInfo(QFINDTESTDATA("../src/i18n/en.json")).absolutePath();
        const QJsonObject english = readCatalog(folder + "/en.json");
        QStringList problems;
        for (const QFileInfo &file : QDir(folder).entryInfoList({"*.json"}, QDir::Files)) {
            const QString code = file.completeBaseName();
            const QJsonObject catalog = readCatalog(file.filePath());
            if (catalog.isEmpty())
                problems << code + ": not a JSON object, or empty";
            QSet<QString> categories{"other", Translator::pluralCategory(code, 1000000)};
            for (long long n = 0; n <= 1000; ++n)
                categories << Translator::pluralCategory(code, n);
            for (auto it = catalog.begin(); it != catalog.end(); ++it) {
                const QString where = code + ": " + it.key() + ": ";
                const QJsonValue source = english.value(it.key());
                if (source.isUndefined()) {
                    problems << where + "not in en.json";
                } else if (source.isString()) {
                    if (!it.value().isString() || it.value().toString().isEmpty())
                        problems << where + "needs a translation";
                    else if (placeholders(it.value().toString()) != placeholders(it.key()))
                        problems << where + "has other placeholders than the English";
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void windowLoadsAndAnswersTheKeyboard() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language");
        QCoreApplication::installTranslator(&translator);
        Theme theme;
        Backend backend(dir.filePath("app"), dir.filePath(".env"), false);

        QQmlApplicationEngine engine;
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
            for (const auto &error : errors)
                warnings << error.toString();
        });
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        window->installEventFilter(new prun::OutsideClickUnfocusFilter(window));
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        // Focus a TextInput -> typing blocks number shortcuts; clicking outside clears focus so 1-6 work again
        std::function<QQuickItem *(QQuickItem *)> findVisibleTextInput = [&](QQuickItem *rootItem) -> QQuickItem * {
            for (QQuickItem *c : rootItem->childItems()) {
                if (!c->isVisible())
                    continue;
                if (c->inherits("QQuickTextInput"))
                    return c;
                if (auto *found = findVisibleTextInput(c))
                    return found;
            }
            return nullptr;
        };
        QQuickItem *textInput = findVisibleTextInput(window->contentItem());
        QVERIFY(textInput);
        textInput->forceActiveFocus();
        QVERIFY(window->property("typing").toBool());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(600, 10));
        QVERIFY(!window->property("typing").toBool());

        // Escape also unfocuses a focused TextInput
        textInput->forceActiveFocus();
        QVERIFY(window->property("typing").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(!window->property("typing").toBool());

        // Switch across all 6 APEX views via keyboard
        QTest::keyClick(window, Qt::Key_2);
        QCOMPARE(window->property("currentView").toInt(), 1);
        QTest::keyClick(window, Qt::Key_3);
        QCOMPARE(window->property("currentView").toInt(), 2);
        QTest::keyClick(window, Qt::Key_4);
        QCOMPARE(window->property("currentView").toInt(), 3);
        QTest::keyClick(window, Qt::Key_5);
        QCOMPARE(window->property("currentView").toInt(), 4);
        QTest::keyClick(window, Qt::Key_6);
        QCOMPARE(window->property("currentView").toInt(), 5);
        QTest::keyClick(window, Qt::Key_1);
        QCOMPARE(window->property("currentView").toInt(), 0);

        // Highlighted sync button caption reads on the accent
        auto *syncBtn = item(window->contentItem(), "syncButton");
        QVERIFY(syncBtn);
        QCOMPARE(syncBtn->property("contentItem").value<QQuickItem *>()->property("color").value<QColor>(),
                 theme.accentForeground());

        // Help overlay opens on '?' and closes on Escape
        auto *help = window->findChild<QObject *>("help");
        QVERIFY(help);
        QTest::keyClick(window, '?');
        QTRY_VERIFY(help->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!help->property("visible").toBool());

        const QString capDir = qEnvironmentVariable("PRUNOPS_CAPTURE_DIR");
        if (!capDir.isEmpty()) {
            QDir().mkpath(capDir);
            backend.startDemoMode();
            if (auto *helpWin = qobject_cast<QQuickWindow *>(help)) {
                QMetaObject::invokeMethod(helpWin, "open");
                QTest::qWait(250);
                helpWin->grabWindow().save(capDir + "/08_help.png");
                helpWin->hide();
            }
            if (auto *insp = qobject_cast<QQuickWindow *>(window->findChild<QObject *>("inspector"))) {
                backend.requestInspect("MAT", "COF");
                QTest::qWait(250);
                insp->grabWindow().save(capDir + "/07_inspector.png");
                insp->hide();
            }
            backend.exitDemoMode();
        }

        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
        QCoreApplication::removeTranslator(&translator);
    }

    void galaxyRouteAndParsecDistance() {
        const QByteArray systemsJson = QByteArray(
            "["
            "{\"SystemId\":\"s1\",\"NaturalId\":\"ZV-896\",\"Name\":\"Antares IV\","
            "\"PositionX\":379.0,\"PositionY\":-168.5,\"PositionZ\":116.5,"
            "\"Connections\":[{\"ConnectingId\":\"s2\"}]},"
            "{\"SystemId\":\"s2\",\"NaturalId\":\"ZV-759\",\"Name\":\"Antares II\","
            "\"PositionX\":283.0,\"PositionY\":-253.6,\"PositionZ\":91.5,"
            "\"Connections\":[{\"ConnectingId\":\"s1\"},{\"ConnectingId\":\"s3\"}]},"
            "{\"SystemId\":\"s3\",\"NaturalId\":\"ZV-307\",\"Name\":\"Antares I\","
            "\"PositionX\":276.1,\"PositionY\":-189.5,\"PositionZ\":89.2,"
            "\"Connections\":[{\"ConnectingId\":\"s2\"}]}"
            "]");
        const auto systems = prun::FioClient::parseSystemsJson(systemsJson);
        QCOMPARE(systems.size(), 3);
        QCOMPARE(systems[0].x, 379.0);

        prun::GalaxyIndex gx;
        gx.setSystems(systems);
        const auto rr = gx.findRoute("s1", "s3");
        QVERIFY(rr.reachable);
        QCOMPARE(rr.jumpCount, 2);
        QCOMPARE(rr.systemNaturalIds, QStringList({"ZV-896", "ZV-759", "ZV-307"}));
        QVERIFY(rr.totalParsecs > 13.0 && rr.totalParsecs < 17.0);

        const auto same = gx.findRoute("s1", "s1");
        QVERIFY(same.reachable && same.sameSystem && same.jumpCount == 0);
    }

    void shipStorageCapacityLinking() {
        prun::CompanySnapshot comp;
        const QByteArray storeJson = QByteArray(
            "["
            "{\"StorageId\":\"hold1\",\"Name\":\"Test Ship\",\"Type\":\"SHIP_STORE\","
            "\"WeightCapacity\":500,\"VolumeCapacity\":500,"
            "\"StorageItems\":[{\"MaterialTicker\":\"RAT\",\"MaterialAmount\":100}]},"
            "{\"StorageId\":\"stl1\",\"Name\":\"Test Ship\",\"Type\":\"STL_FUEL_STORE\","
            "\"WeightCapacity\":90,\"VolumeCapacity\":90,"
            "\"StorageItems\":[{\"MaterialTicker\":\"SF\",\"MaterialAmount\":1200}]},"
            "{\"StorageId\":\"ftl1\",\"Name\":\"Test Ship\",\"Type\":\"FTL_FUEL_STORE\","
            "\"WeightCapacity\":15,\"VolumeCapacity\":3,"
            "\"StorageItems\":[{\"MaterialTicker\":\"FF\",\"MaterialAmount\":220}]}"
            "]");
        const QByteArray shipJson = QByteArray(
            "{\"Ships\":[{\"ShipId\":\"sh1\",\"Registration\":\"AVI-TEST\",\"Name\":\"Test Ship\","
            "\"StoreId\":\"hold1\",\"StlFuelStoreId\":\"stl1\",\"FtlFuelStoreId\":\"ftl1\","
            "\"OperatingEmptyMass\":827.8,\"Volume\":963.0,\"StlFuelFlowRate\":0.015}]}");
        prun::FioClient::parseStorageJson(storeJson, comp);
        prun::FioClient::parseShipsAndFlightsJson(shipJson, QByteArray("[]"), comp);
        QCOMPARE(comp.ships.size(), 1);
        const auto &sh = comp.ships[0];
        QCOMPARE(sh.weightCapacity, 500.0);
        QCOMPARE(sh.volumeCapacity, 500.0);
        QCOMPARE(sh.stlFuelCapacity, 1500.0);
        QCOMPARE(sh.ftlFuelCapacity, 300.0);
        QCOMPARE(sh.stlFuel, 1200.0);
        QCOMPARE(sh.ftlFuel, 220.0);
        QCOMPARE(sh.cargoItems.size(), 1);
        QCOMPARE(sh.cargoItems[0].ticker, QStringLiteral("RAT"));
    }

    void flightEngineMultiLegSimulationAndPersistence() {
        prun::GameData gd;
        gd.materialsByTicker["RAT"] = {"RAT", "m1", "Rations", "Food", 0.21, 0.1};
        gd.materialsByTicker["H2O"] = {"H2O", "m2", "Water", "Liquid", 0.2, 0.2};
        gd.materialsByTicker["SF"] = {"SF", "m3", "STL Fuel", "Fuel", 0.06, 0.06};
        gd.materialsByTicker["FF"] = {"FF", "m4", "FTL Fuel", "Fuel", 0.05, 0.01};
        gd.pricesByExchange["AI1"]["RAT"] = {"RAT", "AI1", 100, 90, 95, 100, 100, 50};
        gd.pricesByExchange["AI1"]["H2O"] = {"H2O", "AI1", 40, 35, 38, 100, 100, 50};
        gd.pricesByExchange["AI1"]["SF"] = {"SF", "AI1", 15, 14, 14.5, 500, 500, 200};
        gd.pricesByExchange["AI1"]["FF"] = {"FF", "AI1", 20, 18, 19, 500, 500, 200};

        prun::PlanetInfo harmonia;
        harmonia.naturalId = "ZV-896b";
        harmonia.name = "Harmonia";
        harmonia.systemId = "s1";
        harmonia.gravity = 1.0;
        gd.planetsById["ZV-896b"] = harmonia;

        const QByteArray systemsJson = QByteArray(
            "["
            "{\"SystemId\":\"s1\",\"NaturalId\":\"ZV-896\",\"Name\":\"Antares IV\","
            "\"PositionX\":379.0,\"PositionY\":-168.5,\"PositionZ\":116.5,"
            "\"Connections\":[{\"ConnectingId\":\"s2\"}]},"
            "{\"SystemId\":\"s2\",\"NaturalId\":\"ZV-759\",\"Name\":\"Antares II\","
            "\"PositionX\":283.0,\"PositionY\":-253.6,\"PositionZ\":91.5,"
            "\"Connections\":[{\"ConnectingId\":\"s1\"},{\"ConnectingId\":\"s3\"}]},"
            "{\"SystemId\":\"s3\",\"NaturalId\":\"ZV-307\",\"Name\":\"Antares I\","
            "\"PositionX\":276.1,\"PositionY\":-189.5,\"PositionZ\":89.2,"
            "\"Connections\":[{\"ConnectingId\":\"s2\"}]}"
            "]");
        prun::GalaxyIndex gx;
        gx.setSystems(prun::FioClient::parseSystemsJson(systemsJson));
        gx.setPlanets({harmonia});

        prun::CompanySnapshot comp;
        comp.balances["AIC"] = 50000.0;
        prun::AppSettings settings;
        settings.exchange = "AI1";
        settings.homePlanet = "ZV-896b";

        // 3-stop round trip with overweight check & fuel override
        prun::FlightPlan fp;
        fp.id = "flt_test";
        fp.name = "Test Loop";
        fp.shipPreset = "STARTER";
        fp.useLiveShipState = false;
        fp.startSf = 1500.0;
        fp.startFf = 300.0;
        fp.stops.push_back({"st1", "ZV-896b", "Harmonia", "s1", "ZV-896", false, "",
                            {{"a1", prun::FlightActionType::Load, "RAT", 3000.0, 0, 0, ""}}, -1, -1});
        fp.stops.push_back({"st2", "AI1", "AI1", "s3", "ZV-307", true, "AI1",
                            {{"a2", prun::FlightActionType::Sell, "RAT", 3000.0, 0, 0, ""},
                             {"a3", prun::FlightActionType::Buy, "H2O", 500.0, 0, 0, ""}}, -1, -1});
        fp.stops.push_back({"st3", "ZV-896b", "Harmonia", "s1", "ZV-896", false, "",
                            {{"a4", prun::FlightActionType::Unload, "H2O", 500.0, 0, 0, ""}}, -1, -1});

        const auto simOver = prun::FlightEngine::simulate(fp, gd, gx, comp, settings, "AIC");
        QCOMPARE(simOver.status, QStringLiteral("BLOCKED"));
        QVERIFY(simOver.stops[0].overweight);

        // Reduce load so trip clears
        fp.stops[0].actions[0].qty = 1000.0;
        fp.stops[1].actions[0].qty = 1000.0;
        const auto simOk = prun::FlightEngine::simulate(fp, gd, gx, comp, settings, "AIC");
        QCOMPARE(simOk.status, QStringLiteral("CLEAR"));
        QCOMPARE(simOk.totalJumps, 4);
        QVERIFY(simOk.totalFfBurn > 100.0 && simOk.totalFfBurn < 200.0);

        // Stranded fuel detection + refuel calculator
        fp.startFf = 50.0;
        const auto simLow = prun::FlightEngine::simulate(fp, gd, gx, comp, settings, "AIC");
        QCOMPARE(simLow.status, QStringLiteral("BLOCKED"));
        const auto refuel = prun::FlightEngine::computeRefuelNeeded(simLow, 0);
        QVERIFY(refuel.ffNeeded > 50.0 && refuel.ffAddable > 50.0);

        // Manual leg fuel override
        fp.stops[0].overrideFf = 10.0;
        const auto simOv = prun::FlightEngine::simulate(fp, gd, gx, comp, settings, "AIC");
        QVERIFY(simOv.legs[0].ffOverridden);
        QCOMPARE(simOv.legs[0].ffBurn, 10.0);

        // Convert Quick Trip & Contract import helpers
        const auto conv = prun::FlightEngine::convertQuickTripToFlight(
            {{"RAT", 100.0}}, {{"H2O", 200.0, "BURN", 1}}, comp, gx, gd, settings);
        QCOMPARE(conv.stops.size(), 3);

        prun::ContractInfo c;
        c.contractLocalId = "C123";
        prun::ContractConditionInfo pick;
        pick.type = "PICKUP_SHIPMENT";
        pick.status = "PENDING";
        pick.address = "ZV-896b";
        pick.weight = 120.0;
        pick.volume = 80.0;
        prun::ContractConditionInfo deliv;
        deliv.type = "DELIVERY_SHIPMENT";
        deliv.status = "PENDING";
        deliv.destination = "AI1";
        deliv.weight = 120.0;
        deliv.volume = 80.0;
        c.conditions = {pick, deliv};
        QVERIFY(prun::FlightEngine::appendContractStops(fp, c, gx, comp, gd));

        // JSON persistence round-trip
        QTemporaryDir dir;
        prun::PlanStore store(dir.path());
        QVERIFY(store.saveFlights({fp}));
        const auto loaded = store.loadFlights();
        QCOMPARE(loaded.size(), 1);
        QCOMPARE(loaded[0].name, QStringLiteral("Test Loop"));
        QCOMPARE(loaded[0].stops[0].overrideFf, 10.0);

        // Verify Demo Mode includes example multi-stop flight + flat even-length jump-lane edges
        Backend demoBackend(dir.path(), {}, false);
        demoBackend.startDemoMode();
        QVERIFY(demoBackend.flightsList().size() >= 1);
        const QVariantMap mapData = demoBackend.galaxyMapData();
        const QVariantList edges = mapData.value(QStringLiteral("edges")).toList();
        QVERIFY(edges.size() >= 2 && edges.size() % 2 == 0);
        const int sysCount = mapData.value(QStringLiteral("systems")).toList().size();
        for (const QVariant &ev : edges) {
            bool ok = false;
            const int idx = ev.toInt(&ok);
            QVERIFY(ok && idx >= 0 && idx < sysCount);
        }
        const QStringList locs = demoBackend.flightLocationOptions();
        QVERIFY(locs.contains(QStringLiteral("Harmonia (ZV-896b)")));
        QVERIFY(locs.contains(QStringLiteral("AI1")));
        QVERIFY(locs.contains(QStringLiteral("Antares IV (ZV-896)")));

        // Demo "Antares Multi-Stop Run" starts scrambled & short on FF, optimizes shorter, and refuels to CLEAR!
        demoBackend.setSelectedFlightIndex(0);
        const QVariantMap simBefore = demoBackend.activeFlightSimulation();
        const int jumpsBefore = simBefore.value(QStringLiteral("totalJumps")).toInt();
        QCOMPARE(simBefore.value(QStringLiteral("status")).toString(), QStringLiteral("BLOCKED"));
        const QVariantMap optPrev = demoBackend.previewOptimizeFlight(0, 4, false, false, true);
        QVERIFY(optPrev.value(QStringLiteral("valid")).toBool());
        QVERIFY(optPrev.value(QStringLiteral("improved")).toBool());
        QVERIFY(optPrev.value(QStringLiteral("newJumps")).toInt() < jumpsBefore);
        demoBackend.applyOptimizeFlight(0, 4, false, false, true);
        const QVariantMap simAfterOpt = demoBackend.activeFlightSimulation();
        QVERIFY(simAfterOpt.value(QStringLiteral("totalJumps")).toInt() < jumpsBefore);
        QCOMPARE(simAfterOpt.value(QStringLiteral("status")).toString(), QStringLiteral("BLOCKED"));
        demoBackend.fillExactFuelForStop(0);
        QVERIFY(demoBackend.activeFlightSimulation().value(QStringLiteral("status")).toString() != QStringLiteral("BLOCKED"));
        demoBackend.exitDemoMode();
    }

    void flightEngineOptimizesMultiStopRoute() {
        prun::GameData gd;
        gd.materialsByTicker["RAT"] = {"RAT", "m1", "Rations", "Food", 0.21, 0.1};
        gd.materialsByTicker["SF"] = {"SF", "m3", "STL Fuel", "Fuel", 0.06, 0.06};
        gd.materialsByTicker["FF"] = {"FF", "m4", "FTL Fuel", "Fuel", 0.05, 0.01};

        // Real Antares/Halas/Core loop: ZV-896 <-> YK-649 <-> YK-005 <-> QJ-149 <-> QJ-684 <-> ZV-307 <-> ZV-759 <-> ZV-896
        const QByteArray systemsJson = QByteArray(
            "["
            "{\"SystemId\":\"s-iv\",\"NaturalId\":\"ZV-896\",\"Name\":\"Antares IV\",\"PositionX\":379.0,\"PositionY\":-168.5,\"PositionZ\":116.5,\"Connections\":[{\"ConnectingId\":\"s-yk\"},{\"ConnectingId\":\"s-ii\"}]},"
            "{\"SystemId\":\"s-yk\",\"NaturalId\":\"YK-649\",\"Name\":\"YK-649\",\"PositionX\":372.8,\"PositionY\":-64.1,\"PositionZ\":100.0,\"Connections\":[{\"ConnectingId\":\"s-iv\"},{\"ConnectingId\":\"s-hl\"}]},"
            "{\"SystemId\":\"s-hl\",\"NaturalId\":\"YK-005\",\"Name\":\"Halas\",\"PositionX\":376.5,\"PositionY\":-96.3,\"PositionZ\":100.0,\"Connections\":[{\"ConnectingId\":\"s-yk\"},{\"ConnectingId\":\"s-co\"}]},"
            "{\"SystemId\":\"s-co\",\"NaturalId\":\"QJ-149\",\"Name\":\"Core\",\"PositionX\":413.7,\"PositionY\":-209.3,\"PositionZ\":100.0,\"Connections\":[{\"ConnectingId\":\"s-hl\"},{\"ConnectingId\":\"s-ac\"}]},"
            "{\"SystemId\":\"s-ac\",\"NaturalId\":\"QJ-684\",\"Name\":\"Acetares\",\"PositionX\":340.0,\"PositionY\":-210.0,\"PositionZ\":95.0,\"Connections\":[{\"ConnectingId\":\"s-co\"},{\"ConnectingId\":\"s-i\"}]},"
            "{\"SystemId\":\"s-i\",\"NaturalId\":\"ZV-307\",\"Name\":\"Antares I\",\"PositionX\":276.1,\"PositionY\":-189.5,\"PositionZ\":89.2,\"Connections\":[{\"ConnectingId\":\"s-ac\"},{\"ConnectingId\":\"s-ii\"}]},"
            "{\"SystemId\":\"s-ii\",\"NaturalId\":\"ZV-759\",\"Name\":\"Antares II\",\"PositionX\":262.1,\"PositionY\":-153.9,\"PositionZ\":91.5,\"Connections\":[{\"ConnectingId\":\"s-i\"},{\"ConnectingId\":\"s-iv\"}]}"
            "]");
        prun::GalaxyIndex gx;
        gx.setSystems(prun::FioClient::parseSystemsJson(systemsJson));
        prun::CompanySnapshot comp;
        prun::AppSettings settings;
        settings.exchange = "AI1";

        // Intentionally scrambled order: Harmonia -> Core -> Halas -> AI1 -> Harmonia (backtracks heavily!)
        prun::FlightPlan fp;
        fp.id = "flt_opt";
        fp.name = "Scrambled Loop";
        fp.shipPreset = "STARTER";
        fp.useLiveShipState = false;
        fp.stops = {
            {"st0", "ZV-896", "Antares IV", "s-iv", "ZV-896", false, "", {}, -1, -1},
            {"st1", "QJ-149", "Core", "s-co", "QJ-149", false, "", {}, -1, -1},
            {"st2", "YK-005", "Halas", "s-hl", "YK-005", false, "", {}, -1, -1},
            {"st3", "AI1", "AI1", "s-i", "ZV-307", true, "AI1", {}, -1, -1},
            {"st4", "ZV-896", "Antares IV", "s-iv", "ZV-896", false, "", {}, -1, -1}
        };

        prun::OptimizeRouteOptions opts;
        opts.startStopIndex = 0;
        opts.endStopIndex = 4;
        opts.minimizeJumps = false;
        opts.respectCargoOrder = false;

        const auto res = prun::FlightEngine::optimizeRoute(fp, opts, gd, gx, comp, settings, "AIC");
        QVERIFY(res.valid);
        QVERIFY(res.improved);
        QVERIFY(res.newJumps < res.oldJumps);
        QVERIFY(res.newFf < res.oldFf);
        QCOMPARE(res.orderedStopIndices.first(), 0);
        QCOMPARE(res.orderedStopIndices.last(), 4);

        // Now enforce pickup-before-dropoff: LOAD RAT at Core (st1), UNLOAD RAT at Halas (st2)
        fp.stops[1].actions.push_back({"a1", prun::FlightActionType::Load, "RAT", 100.0, 0, 0, "Contract 1"});
        fp.stops[2].actions.push_back({"a2", prun::FlightActionType::Unload, "RAT", 100.0, 0, 0, "Contract 1"});
        opts.respectCargoOrder = true;
        const auto resOrd = prun::FlightEngine::optimizeRoute(fp, opts, gd, gx, comp, settings, "AIC");
        QVERIFY(resOrd.valid);
        const int posLoad = resOrd.orderedStopIndices.indexOf(1);
        const int posUnload = resOrd.orderedStopIndices.indexOf(2);
        QVERIFY(posLoad >= 0 && posUnload >= 0 && posLoad < posUnload);

        prun::FlightEngine::applyOptimizedOrder(fp, resOrd);
        QCOMPARE(fp.stops.size(), 5);
        QCOMPARE(fp.stops.first().locationId, QStringLiteral("ZV-896"));
        QCOMPARE(fp.stops.last().locationId, QStringLiteral("ZV-896"));
    }
};

QTEST_MAIN(PrunOpsTests)
#include "prunops_tests.moc"
