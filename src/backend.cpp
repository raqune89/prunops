#include "backend.h"
#include "demodata.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QSysInfo>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QUuid>
#include <QtMath>
#include <algorithm>
#include <numeric>

using namespace prun;

namespace {

QString prettyCogc(const QString &raw) {
    if (raw.isEmpty() || raw == QStringLiteral("NONE"))
        return QStringLiteral("None");
    if (raw == QStringLiteral("AUTO"))
        return QStringLiteral("Auto (Planet)");
    QString s = raw;
    s.replace(QStringLiteral("ADVERTISING_"), QString());
    s.replace(QStringLiteral("WORKFORCE_"), QStringLiteral("WF: "));
    s.replace('_', ' ');
    return s;
}

} // namespace

Backend::Backend(const QString &dataDir, const QString &envImportPath, bool autoSync, QObject *parent)
    : QObject(parent)
    , m_store(dataDir, envImportPath)
    , m_fio(m_store.dataDir() + QStringLiteral("/cache"), this)
    , m_updater(this) {

    m_settings = m_store.loadSettings();
    m_plans = m_store.loadPlans();
    m_goals = m_store.loadGoals();
    m_metrics = m_store.loadMetrics();
    m_haul = m_store.loadHaul();
    m_shopping = m_store.loadShopping();
    m_flights = m_store.loadFlights();

    connect(&m_updater, &UpdateChecker::stateChanged, this, &Backend::updateChanged);
    connect(&m_updater, &UpdateChecker::checkFinished, this,
            [this](bool hasUpdate, const QString &latestVersion, bool userInitiated) {
                if (userInitiated) {
                    emit updatePromptRequested();
                    return;
                }
                if (hasUpdate && !latestVersion.isEmpty() && latestVersion != m_settings.skippedUpdateVersion) {
                    emit updatePromptRequested();
                }
            });
    connect(&m_updater, &UpdateChecker::readyToRestartForInstall, this, []() {
        QCoreApplication::quit();
    });

    connect(&m_fio, &FioClient::syncStateChanged, this, &Backend::syncChanged);
    connect(&m_fio, &FioClient::cacheUpdated, this, &Backend::reloadFromCache);
    connect(&m_fio, &FioClient::planetFetched, this, [this](const QString &, const QByteArray &) {
        reloadFromCache();
    });
    connect(&m_fio, &FioClient::galaxyIndexReady, this, [this](const QVector<PlanetInfo> &planets) {
        m_galaxy.setPlanets(planets);
        for (const auto &p : planets) {
            if (!m_gameData.planetsById.contains(p.naturalId))
                m_gameData.planetsById[p.naturalId] = p;
        }
        searchPlanets(m_lastPlanetFilter.query, m_lastPlanetFilter.resourceTicker,
                      m_lastPlanetFilter.minConcentrationPct, m_lastPlanetFilter.fertileOnly,
                      m_lastPlanetFilter.normalEnvOnly, m_lastPlanetFilter.cogcFilter,
                      m_lastPlanetFilter.maxJumps);
        recomputePlans();
        recomputeFlights();
    });

    reloadFromCache();

    if (autoSync && (hasApiKey() || m_settings.onboardingSeen))
        syncNow();

    if (autoSync && m_settings.checkUpdatesOnLaunch) {
        QTimer::singleShot(2500, this, [this]() {
            if (!m_demoMode && m_settings.checkUpdatesOnLaunch)
                checkForUpdates(false);
        });
    }

    // Detect post-update launch and show What's New changelog once per upgrade
    const QString curVer = UpdateChecker::normalizeVersion(QStringLiteral(PRUNOPS_VERSION));
    const QString prevVer = UpdateChecker::normalizeVersion(m_settings.lastSeenVersion);
    if (!prevVer.isEmpty() && UpdateChecker::isNewerVersion(curVer, prevVer)) {
        const QString fullMd = fullChangelogText();
        QString notes = UpdateChecker::extractChangelogSince(fullMd, prevVer, curVer);
        if (notes.isEmpty())
            notes = UpdateChecker::extractChangelogSince(fullMd, {}, curVer);
        m_postUpdateChangelog = QVariantMap{
            {QStringLiteral("previousVersion"), prevVer},
            {QStringLiteral("currentVersion"), curVer},
            {QStringLiteral("notes"), notes},
            {QStringLiteral("releaseUrl"),
#ifdef PRUNOPS_DEV_BUILD
             QStringLiteral("https://github.com/raqune89/prunops-dev/releases/tag/v%1").arg(curVer)
#else
             QStringLiteral("https://github.com/raqune89/prunops/releases/tag/v%1").arg(curVer)
#endif
            }
        };
        m_settings.lastSeenVersion = curVer;
        m_store.saveSettings(m_settings);
        if (autoSync) {
            QTimer::singleShot(500, this, [this]() {
                if (!m_demoMode)
                    emit postUpdateChangelogReady();
            });
        }
    } else if (prevVer.isEmpty() && autoSync) {
        // Fresh install: record current version quietly without popping What's New
        m_settings.lastSeenVersion = curVer;
        m_store.saveSettings(m_settings);
    }
}

void Backend::seedFallbackGameDataIfEmpty() {
    // Minimal Harmonia + starter Victualler fallback so the app renders useful
    // numbers even before its first internet sync (and in offline tests).
    if (m_gameData.materialsByTicker.isEmpty()) {
        const QVector<MaterialInfo> mats = {
            {QStringLiteral("RAT"), {}, QStringLiteral("Basic Rations"), QStringLiteral("Consumables"), 0.21, 0.1},
            {QStringLiteral("DW"),  {}, QStringLiteral("Drinking Water"), QStringLiteral("Consumables"), 0.1, 0.1},
            {QStringLiteral("OVE"), {}, QStringLiteral("Overalls"), QStringLiteral("Consumables"), 0.02, 0.025},
            {QStringLiteral("COF"), {}, QStringLiteral("Caffeinated Infusion"), QStringLiteral("Consumables"), 0.1, 0.1},
            {QStringLiteral("PWO"), {}, QStringLiteral("Power-Bar"), QStringLiteral("Consumables"), 0.05, 0.05},
            {QStringLiteral("H2O"), {}, QStringLiteral("Water"), QStringLiteral("Liquids"), 0.2, 0.2},
            {QStringLiteral("PG"),  {}, QStringLiteral("Polymer Granulate"), QStringLiteral("Plastics"), 0.002, 0.001},
            {QStringLiteral("GRN"), {}, QStringLiteral("Grain"), QStringLiteral("Agricultural"), 0.9, 1.0},
            {QStringLiteral("VEG"), {}, QStringLiteral("Vegetables"), QStringLiteral("Agricultural"), 1.1, 1.0},
            {QStringLiteral("BEA"), {}, QStringLiteral("Beans"), QStringLiteral("Agricultural"), 0.8, 1.0},
            {QStringLiteral("MCG"), {}, QStringLiteral("Mineral Construction Granulate"), QStringLiteral("Construction"), 0.24, 0.1},
            {QStringLiteral("BBH"), {}, QStringLiteral("Basic Bulkhead"), QStringLiteral("Prefabs"), 0.5, 0.8},
            {QStringLiteral("BSE"), {}, QStringLiteral("Basic Structural Elements"), QStringLiteral("Prefabs"), 0.3, 0.5},
            {QStringLiteral("BDE"), {}, QStringLiteral("Basic Deck Elements"), QStringLiteral("Prefabs"), 0.1, 1.5},
            {QStringLiteral("BTA"), {}, QStringLiteral("Basic Transparent Aperture"), QStringLiteral("Prefabs"), 0.3, 0.4},
            {QStringLiteral("SF"),  {}, QStringLiteral("STL Fuel"), QStringLiteral("Fuel"), 0.06, 0.05},
            {QStringLiteral("FF"),  {}, QStringLiteral("FTL Fuel"), QStringLiteral("Fuel"), 0.04, 0.04},
        };
        for (const auto &m : mats)
            m_gameData.materialsByTicker[m.ticker] = m;
    }

    if (m_gameData.pricesByExchange[m_settings.exchange].isEmpty()) {
        auto addP = [&](const QString &t, double ask, double bid, double avg,
                        int supply, int demand, int traded) {
            PriceInfo p;
            p.ticker = t;
            p.exchange = m_settings.exchange;
            p.ask = ask;
            p.bid = bid;
            p.avg = avg;
            p.supply = supply;
            p.demand = demand;
            p.traded = traded;
            m_gameData.pricesByExchange[m_settings.exchange][t] = p;
        };
        addP(QStringLiteral("RAT"), 239, 237, 239, 48000, 32000, 14500);
        addP(QStringLiteral("DW"),  144, 142, 144, 52000, 36000, 16200);
        addP(QStringLiteral("OVE"), 204, 186, 204, 12400,  8900,  2800);
        addP(QStringLiteral("COF"), 1300, 1230, 1300, 4200, 3100,  940);
        addP(QStringLiteral("PWO"), 899, 598, 899,  6100,  2400,  510);
        addP(QStringLiteral("H2O"), 65.9, 63.9, 66.0, 125000, 94000, 42000);
        addP(QStringLiteral("PG"),  63.9, 62.5, 63.9, 34000, 21000, 6400);
        addP(QStringLiteral("GRN"), 470, 459, 465, 11200,  7800,  2600);
        addP(QStringLiteral("VEG"), 571, 502, 572,  8400,  6200,  2100);
        addP(QStringLiteral("BEA"), 517, 453, 460,  7900,  5400,  1850);
        addP(QStringLiteral("MCG"), 47.7, 45.0, 47.0, 96000, 68000, 22000);
        addP(QStringLiteral("BBH"), 4780, 4500, 4700, 1420,  980,  310);
        addP(QStringLiteral("BSE"), 3730, 3500, 3650, 1860, 1240,  420);
        addP(QStringLiteral("BDE"), 3900, 3700, 3800, 1640, 1100,  360);
        addP(QStringLiteral("BTA"), 2080, 1950, 2000, 2250, 1520,  480);
        addP(QStringLiteral("SF"),  25.8, 25.5, 25.8, 240000, 185000, 65000);
        addP(QStringLiteral("FF"),  25.0, 24.8, 25.0, 190000, 140000, 48000);
    }

    if (m_gameData.buildings.isEmpty()) {
        BuildingInfo hb1{QStringLiteral("HB1"), QStringLiteral("habitationPioneer"), 10, {}, {0, 0, 0, 0, 0},
                         {{QStringLiteral("BBH"), 4}, {QStringLiteral("BSE"), 2}, {QStringLiteral("BDE"), 2}, {QStringLiteral("BTA"), 1}}, {}};
        BuildingInfo frm{QStringLiteral("FRM"), QStringLiteral("farm"), 30, QStringLiteral("AGRICULTURE"), {50, 0, 0, 0, 0},
                         {{QStringLiteral("BBH"), 4}, {QStringLiteral("BSE"), 4}},
                         {
                             {QStringLiteral("FRM:4xH2O=>4xGRN"), QStringLiteral("FRM"), QStringLiteral("4xH2O=>4xGRN"), 9.0, {{QStringLiteral("H2O"), 4}}, {{QStringLiteral("GRN"), 4}}},
                             {QStringLiteral("FRM:3xH2O=>4xVEG"), QStringLiteral("FRM"), QStringLiteral("3xH2O=>4xVEG"), 10.8, {{QStringLiteral("H2O"), 3}}, {{QStringLiteral("VEG"), 4}}},
                             {QStringLiteral("FRM:1xH2O=>2xBEA"), QStringLiteral("FRM"), QStringLiteral("1xH2O=>2xBEA"), 6.0, {{QStringLiteral("H2O"), 1}}, {{QStringLiteral("BEA"), 2}}},
                             {QStringLiteral("FRM:6xH2O=>4xBEA"), QStringLiteral("FRM"), QStringLiteral("6xH2O=>4xBEA"), 9.6, {{QStringLiteral("H2O"), 6}}, {{QStringLiteral("BEA"), 4}}}
                         }};
        BuildingInfo fp{QStringLiteral("FP"), QStringLiteral("foodProcessor"), 12, QStringLiteral("FOOD_INDUSTRIES"), {40, 0, 0, 0, 0},
                        {{QStringLiteral("BBH"), 3}, {QStringLiteral("BSE"), 3}, {QStringLiteral("BDE"), 3}},
                        {
                            {QStringLiteral("FP:1xBEA-1xGRN-1xVEG=>10xRAT"), QStringLiteral("FP"), QStringLiteral("1xBEA 1xGRN 1xVEG=>10xRAT"), 6.0,
                             {{QStringLiteral("BEA"), 1}, {QStringLiteral("GRN"), 1}, {QStringLiteral("VEG"), 1}}, {{QStringLiteral("RAT"), 10}}},
                            {QStringLiteral("FP:10xH2O-1xPG=>10xDW"), QStringLiteral("FP"), QStringLiteral("10xH2O 1xPG=>10xDW"), 4.8,
                             {{QStringLiteral("H2O"), 10}, {QStringLiteral("PG"), 1}}, {{QStringLiteral("DW"), 10}}},
                            {QStringLiteral("FP:10xH2O=>7xDW"), QStringLiteral("FP"), QStringLiteral("10xH2O=>7xDW"), 2.4,
                             {{QStringLiteral("H2O"), 10}}, {{QStringLiteral("DW"), 7}}}
                        }};
        BuildingInfo rig{QStringLiteral("RIG"), QStringLiteral("rig"), 10, QStringLiteral("RESOURCE_EXTRACTION"), {30, 0, 0, 0, 0},
                         {{QStringLiteral("BSE"), 12}}, {}};
        BuildingInfo sto{QStringLiteral("STO"), QStringLiteral("storage"), 15, {}, {0, 0, 0, 0, 0},
                         {{QStringLiteral("BBH"), 6}, {QStringLiteral("BSE"), 2}, {QStringLiteral("BDE"), 6}}, {}};
        m_gameData.buildings[hb1.ticker] = hb1;
        m_gameData.buildings[frm.ticker] = frm;
        m_gameData.buildings[fp.ticker] = fp;
        m_gameData.buildings[rig.ticker] = rig;
        m_gameData.buildings[sto.ticker] = sto;
    }

    if (!m_gameData.planetsById.contains(QStringLiteral("ZV-896b"))) {
        PlanetInfo harmonia;
        harmonia.naturalId = QStringLiteral("ZV-896b");
        harmonia.name = QStringLiteral("Harmonia");
        harmonia.fertility = -0.103745;
        harmonia.gravity = 1.39;
        harmonia.temperature = 17.3;
        harmonia.pressure = 1.44;
        harmonia.surface = true;
        harmonia.activeCogc = QStringLiteral("ADVERTISING_AGRICULTURE");
        harmonia.resources = {{QString(), QStringLiteral("H2O"), QStringLiteral("LIQUID"), 0.367}};
        m_gameData.planetsById[harmonia.naturalId] = harmonia;
    }
}

void Backend::reloadFromCache() {
    if (m_demoMode)
        return;

    QVector<StarSystem> systems;
    QVector<PlanetInfo> galaxyPlanets;
    m_company = CompanySnapshot{};
    m_fio.loadFromCache(m_gameData, m_company, systems, galaxyPlanets);
    seedFallbackGameDataIfEmpty();

    m_galaxy.setSystems(systems);
    if (!galaxyPlanets.isEmpty()) {
        m_galaxy.setPlanets(galaxyPlanets);
    } else if (m_galaxy.planetCount() == 0 && !m_gameData.planetsById.isEmpty()) {
        QVector<PlanetInfo> cached;
        for (auto it = m_gameData.planetsById.cbegin(); it != m_gameData.planetsById.cend(); ++it)
            cached.push_back(it.value());
        m_galaxy.setPlanets(cached);
    }

    // Build sorted list of all available buildings for Base Planner picker
    QVector<BuildingInfo> blds;
    for (auto it = m_gameData.buildings.cbegin(); it != m_gameData.buildings.cend(); ++it)
        blds.push_back(it.value());
    std::sort(blds.begin(), blds.end(), [](const BuildingInfo &a, const BuildingInfo &b) {
        return a.ticker < b.ticker;
    });
    m_availableBuildings.clear();
    for (const auto &b : blds) {
        m_availableBuildings.append(QVariantMap{
            {QStringLiteral("ticker"), b.ticker},
            {QStringLiteral("name"), b.name},
            {QStringLiteral("area"), b.areaCost},
            {QStringLiteral("expertise"), b.expertise},
            {QStringLiteral("pioneers"), b.workforce[Pioneer]},
            {QStringLiteral("settlers"), b.workforce[Settler]}
        });
    }

    // Always sync live company code from FIO so the top bar & Settings never stay blank ("—")
    if (!m_company.companyCode.isEmpty() && m_settings.companyCode != m_company.companyCode) {
        m_settings.companyCode = m_company.companyCode;
        m_store.saveSettings(m_settings);
        emit settingsChanged();
    }

    // First FIO sync on a clean install: auto-import live bases, exchange & company code!
    if (m_plans.isEmpty() && !m_company.sites.isEmpty()) {
        importAllLiveBases();
        return;
    }

    applyLiveRecipesToSyncedPlans();
    recomputeAll();
}

void Backend::recomputeAll() {
    m_availableTickers = m_gameData.materialsByTicker.keys();
    std::sort(m_availableTickers.begin(), m_availableTickers.end());
    recomputePlans();
    recomputeDashboard();
    recomputeHaul();
    recomputeGoals();
    recomputeMetrics();
    recomputeExplorer();
    recomputeFlights();
    searchPlanets(m_lastPlanetFilter.query, m_lastPlanetFilter.resourceTicker,
                  m_lastPlanetFilter.minConcentrationPct, m_lastPlanetFilter.fertileOnly,
                  m_lastPlanetFilter.normalEnvOnly, m_lastPlanetFilter.cogcFilter,
                  m_lastPlanetFilter.maxJumps);
    emit dataChanged();
}

QString Backend::syncStatus() const {
    if (!m_fio.statusMessage().isEmpty())
        return m_fio.statusMessage();
    if (m_company.syncedAtMs > 0)
        return QStringLiteral("Cached");
    return QStringLiteral("Offline (press R to sync)");
}

QString Backend::companyLabel() const {
    if (m_demoMode)
        return QStringLiteral("Demo Logistics Corp (DEMO) [SAMPLE DATA]");
    if (!m_company.companyName.isEmpty())
        return QStringLiteral("%1 (%2)").arg(m_company.companyName, m_company.companyCode);
    if (!m_settings.companyCode.isEmpty())
        return m_settings.companyCode;
    return QStringLiteral("Not connected — open SET or Help → Tour");
}

QString Backend::companyCode() const {
    if (m_demoMode)
        return QStringLiteral("DEMO");
    if (!m_company.companyCode.isEmpty())
        return m_company.companyCode;
    return m_settings.companyCode;
}

QString Backend::currencyCode() const {
    if (m_settings.exchange.startsWith(QStringLiteral("AI"))) return QStringLiteral("AIC");
    if (m_settings.exchange.startsWith(QStringLiteral("CI"))) return QStringLiteral("CIS");
    if (m_settings.exchange.startsWith(QStringLiteral("NC"))) return QStringLiteral("NCC");
    if (m_settings.exchange.startsWith(QStringLiteral("IC"))) return QStringLiteral("ICA");
    return QStringLiteral("AIC");
}

QVariantMap Backend::settingsMap() const {
    return {
        {QStringLiteral("fioUsername"), m_settings.fioUsername},
        {QStringLiteral("fioApiKey"), m_settings.fioApiKey},
        {QStringLiteral("companyCode"), m_settings.companyCode},
        {QStringLiteral("homePlanet"), m_settings.homePlanet},
        {QStringLiteral("exchange"), m_settings.exchange},
        {QStringLiteral("buyMode"), m_settings.buyMode},
        {QStringLiteral("sellMode"), m_settings.sellMode},
        {QStringLiteral("shipWeightCap"), m_settings.shipWeightCap},
        {QStringLiteral("shipVolumeCap"), m_settings.shipVolumeCap},
        {QStringLiteral("roundTripSf"), m_settings.roundTripSf},
        {QStringLiteral("roundTripFf"), m_settings.roundTripFf},
        {QStringLiteral("uiZoom"), m_settings.uiZoom}
    };
}

QStringList Backend::cogcOptions() const {
    QStringList out{QStringLiteral("AUTO"), QStringLiteral("NONE")};
    for (const QString &e : expertiseCategories())
        out << (QStringLiteral("ADVERTISING_") + e);
    out << QStringLiteral("WORKFORCE_PIONEERS") << QStringLiteral("WORKFORCE_SETTLERS")
        << QStringLiteral("WORKFORCE_TECHNICIANS") << QStringLiteral("WORKFORCE_ENGINEERS")
        << QStringLiteral("WORKFORCE_SCIENTISTS");
    return out;
}

PlanetInfo Backend::resolvePlanet(const QString &planetId) const {
    if (m_gameData.planetsById.contains(planetId))
        return m_gameData.planetsById.value(planetId);
    PlanetInfo fallback;
    fallback.naturalId = planetId;
    fallback.name = planetId;
    return fallback;
}

QHash<QString, double> Backend::aggregateOwnedInventory() const {
    QHash<QString, double> inv;
    for (const auto &st : m_company.storages) {
        if (st.type == QStringLiteral("STL_FUEL_STORE") || st.type == QStringLiteral("FTL_FUEL_STORE"))
            continue;
        for (const auto &it : st.items)
            inv[it.ticker] += it.amount;
    }
    return inv;
}

QHash<QString, int> Backend::liveBuildingsForPlanet(const QString &planetId) const {
    for (const auto &s : m_company.sites) {
        if (s.planetId.compare(planetId, Qt::CaseInsensitive) == 0)
            return s.buildingCounts;
    }
    return {};
}

QVariantMap Backend::simulationToVariant(const SimulationResult &sim) const {
    QVariantList wfList;
    for (int t = 0; t < WorkforceCount; ++t) {
        if (sim.workforceRequired[t] > 0 || sim.workforceCapacity[t] > 0) {
            wfList.append(QVariantMap{
                {QStringLiteral("tier"), t},
                {QStringLiteral("code"), workforceShortCode(t)},
                {QStringLiteral("name"), workforceTierName(t)},
                {QStringLiteral("required"), sim.workforceRequired[t]},
                {QStringLiteral("capacity"), sim.workforceCapacity[t]},
                {QStringLiteral("satisfactionPct"), sim.workforceSatisfaction[t] * 100.0},
                {QStringLiteral("shortage"), sim.workforceCapacity[t] < sim.workforceRequired[t]}
            });
        }
    }

    QVariantList bldList;
    for (const auto &b : sim.buildings) {
        QString wfLbl = QStringLiteral("—");
        if (m_gameData.buildings.contains(b.ticker)) {
            const auto &bi = m_gameData.buildings.value(b.ticker);
            QStringList wfParts;
            for (int t = 0; t < WorkforceCount; ++t) {
                if (bi.workforce[t] > 0)
                    wfParts << QStringLiteral("%1 %2").arg(bi.workforce[t] * b.count).arg(workforceShortCode(t));
            }
            if (!wfParts.isEmpty())
                wfLbl = wfParts.join(QStringLiteral(", "));
        }
        const double bPayback = (b.netProfitPerDay > 0.0 && b.capEx > 0.0) ? (b.capEx / b.netProfitPerDay) : 0.0;
        bldList.append(QVariantMap{
            {QStringLiteral("ticker"), b.ticker},
            {QStringLiteral("name"), b.name},
            {QStringLiteral("count"), b.count},
            {QStringLiteral("area"), b.totalArea},
            {QStringLiteral("workforce"), wfLbl},
            {QStringLiteral("efficiencyPct"), b.efficiency * 100.0},
            {QStringLiteral("revenuePerDay"), b.revenuePerDay},
            {QStringLiteral("inputCostPerDay"), b.inputCostPerDay},
            {QStringLiteral("degradationPerDay"), b.degradationPerDay},
            {QStringLiteral("netProfitPerDay"), b.netProfitPerDay},
            {QStringLiteral("paybackDays"), bPayback},
            {QStringLiteral("capEx"), b.capEx}
        });
    }

    QVariantList ioList;
    for (const auto &io : sim.materialIo) {
        ioList.append(QVariantMap{
            {QStringLiteral("ticker"), io.ticker},
            {QStringLiteral("name"), io.name},
            {QStringLiteral("produced"), io.producedPerDay},
            {QStringLiteral("consumed"), io.consumedPerDay},
            {QStringLiteral("burn"), io.workforceBurnPerDay},
            {QStringLiteral("net"), io.netPerDay},
            {QStringLiteral("unitPrice"), io.unitPrice},
            {QStringLiteral("netValue"), io.netValuePerDay},
            {QStringLiteral("weight"), io.weightPerDay},
            {QStringLiteral("volume"), io.volumePerDay},
            {QStringLiteral("kind"), io.netPerDay > 0.01 ? QStringLiteral("EXPORT")
                                     : (io.netPerDay < -0.01 ? QStringLiteral("IMPORT") : QStringLiteral("BALANCED"))}
        });
    }

    QVariantList shopList;
    for (const auto &s : sim.shoppingList) {
        shopList.append(QVariantMap{
            {QStringLiteral("ticker"), s.ticker},
            {QStringLiteral("name"), s.name},
            {QStringLiteral("needed"), s.needed},
            {QStringLiteral("inStock"), s.inStock},
            {QStringLiteral("toBuy"), s.toBuy},
            {QStringLiteral("unitAsk"), s.unitAsk},
            {QStringLiteral("totalCost"), s.totalCost},
            {QStringLiteral("weight"), s.weight},
            {QStringLiteral("volume"), s.volume}
        });
    }

    return {
        {QStringLiteral("planId"), sim.planId},
        {QStringLiteral("planName"), sim.planName},
        {QStringLiteral("planetId"), sim.planetId},
        {QStringLiteral("planetName"), sim.planetName},
        {QStringLiteral("areaUsed"), sim.areaUsed},
        {QStringLiteral("areaLimit"), sim.areaLimit},
        {QStringLiteral("activeCogc"), prettyCogc(sim.activeCogc)},
        {QStringLiteral("fertilityPct"), sim.fertilityEff * 100.0},
        {QStringLiteral("workforce"), wfList},
        {QStringLiteral("dailyRevenue"), sim.dailyRevenue},
        {QStringLiteral("dailyInputCost"), sim.dailyInputCost},
        {QStringLiteral("dailyWorkforceCost"), sim.dailyWorkforceCost},
        {QStringLiteral("dailyDegradationCost"), sim.dailyDegradationCost},
        {QStringLiteral("dailyProductionFees"), sim.dailyProductionFees},
        {QStringLiteral("dailyNetProfit"), sim.dailyNetProfit},
        {QStringLiteral("profitPerArea"), sim.profitPerArea},
        {QStringLiteral("totalCapEx"), sim.totalCapEx},
        {QStringLiteral("paybackDays"), sim.paybackDays},
        {QStringLiteral("exportWeightPerDay"), sim.exportWeightPerDay},
        {QStringLiteral("exportVolumePerDay"), sim.exportVolumePerDay},
        {QStringLiteral("importWeightPerDay"), sim.importWeightPerDay},
        {QStringLiteral("importVolumePerDay"), sim.importVolumePerDay},
        {QStringLiteral("buildings"), bldList},
        {QStringLiteral("materialIo"), ioList},
        {QStringLiteral("shoppingList"), shopList},
        {QStringLiteral("shoppingTotalCost"), sim.shoppingTotalCost},
        {QStringLiteral("shoppingTotalWeight"), sim.shoppingTotalWeight},
        {QStringLiteral("shoppingTotalVolume"), sim.shoppingTotalVolume},
        {QStringLiteral("shoppingShipLoads"), sim.shoppingShipLoads}
    };
}

void Backend::recomputePlans() {
    m_plansList.clear();
    m_planComparison.clear();

    if (m_plans.isEmpty()) {
        m_selectedPlanIndex = 0;
        m_activePlanMap.clear();
        m_activeSimMap.clear();
        m_activePlanRecipes.clear();
        m_empireSummary = {
            {QStringLiteral("activePlans"), 0},
            {QStringLiteral("totalArea"), 0},
            {QStringLiteral("dailyNetProfit"), 0.0},
            {QStringLiteral("totalCapEx"), 0.0},
            {QStringLiteral("paybackDays"), 0.0},
            {QStringLiteral("materialIo"), QVariantList{}}
        };
        emit plansChanged();
        return;
    }

    m_selectedPlanIndex = std::clamp(m_selectedPlanIndex, 0, static_cast<int>(m_plans.size()) - 1);

    const QHash<QString, double> ownedInv = m_subtractInventory ? aggregateOwnedInventory() : QHash<QString, double>();

    double empireNetProfit = 0.0;
    double empireCapEx = 0.0;
    int empireArea = 0;
    int empireActivePlans = 0;
    QMap<QString, double> empireNetIo;

    QVector<SimulationResult> allSims;
    allSims.reserve(m_plans.size());

    for (int i = 0; i < m_plans.size(); ++i) {
        const BasePlan &p = m_plans[i];
        const PlanetInfo planet = resolvePlanet(p.planetId);
        const QHash<QString, int> baseline = m_diffAgainstLiveBase ? liveBuildingsForPlanet(p.planetId) : QHash<QString, int>();
        const bool isNewBase = baseline.isEmpty();

        const SimulationResult sim = SimulationEngine::simulate(
            p, planet, m_gameData, m_settings.exchange, m_settings.buyMode, m_settings.sellMode,
            baseline, ownedInv, m_settings.shipWeightCap, m_settings.shipVolumeCap, isNewBase);
        allSims.push_back(sim);

        m_plansList.append(QVariantMap{
            {QStringLiteral("id"), p.id},
            {QStringLiteral("name"), p.name},
            {QStringLiteral("planetId"), p.planetId},
            {QStringLiteral("planetName"), sim.planetName},
            {QStringLiteral("activeInEmpire"), p.activeInEmpire},
            {QStringLiteral("areaUsed"), sim.areaUsed},
            {QStringLiteral("areaLimit"), sim.areaLimit},
            {QStringLiteral("dailyNetProfit"), sim.dailyNetProfit},
            {QStringLiteral("paybackDays"), sim.paybackDays}
        });

        if (p.activeInEmpire) {
            empireActivePlans++;
            empireNetProfit += sim.dailyNetProfit;
            empireCapEx += sim.totalCapEx;
            empireArea += sim.areaUsed;
            for (const auto &io : sim.materialIo)
                empireNetIo[io.ticker] += io.netPerDay;
        }
    }

    // Active plan details
    const BasePlan &sel = m_plans[m_selectedPlanIndex];
    const SimulationResult &selSim = allSims[m_selectedPlanIndex];
    m_activeSimMap = simulationToVariant(selSim);

    QVariantMap expMap;
    for (const QString &e : expertiseCategories())
        expMap[e] = sel.experts.value(e, 0);

    QVariantList luxList;
    for (int t = 0; t < WorkforceCount; ++t) {
        luxList.append(QVariantMap{
            {QStringLiteral("tier"), t},
            {QStringLiteral("code"), workforceShortCode(t)},
            {QStringLiteral("lux1"), sel.luxuries[t][0]},
            {QStringLiteral("lux2"), sel.luxuries[t][1]}
        });
    }

    m_activePlanMap = {
        {QStringLiteral("id"), sel.id},
        {QStringLiteral("name"), sel.name},
        {QStringLiteral("planetId"), sel.planetId},
        {QStringLiteral("planetName"), selSim.planetName},
        {QStringLiteral("activeInEmpire"), sel.activeInEmpire},
        {QStringLiteral("syncLiveRecipes"), sel.syncLiveRecipes},
        {QStringLiteral("areaLimit"), sel.areaLimit},
        {QStringLiteral("cogcProgram"), sel.cogcProgram},
        {QStringLiteral("corpBonusPct"), sel.corpBonusPct},
        {QStringLiteral("notes"), sel.notes},
        {QStringLiteral("experts"), expMap},
        {QStringLiteral("luxuries"), luxList}
    };

    // Active plan recipe allocations list (with structured inputs/outputs for square APEX recipe tiles)
    m_activePlanRecipes.clear();
    const PlanetInfo selPlanet = resolvePlanet(sel.planetId);
    for (int i = 0; i < sel.recipes.size(); ++i) {
        const auto &r = sel.recipes[i];
        QVariantList inList;
        QVariantList outList;
        if (m_gameData.buildings.contains(r.buildingTicker)) {
            const auto avail = SimulationEngine::recipesForBuildingOnPlanet(m_gameData.buildings.value(r.buildingTicker), selPlanet);
            for (const auto &cand : avail) {
                if (cand.id == r.recipeId || cand.name == r.recipeId) {
                    for (const auto &in : cand.inputs)
                        inList.append(QVariantMap{{QStringLiteral("ticker"), in.ticker}, {QStringLiteral("amount"), in.amount}});
                    for (const auto &out : cand.outputs)
                        outList.append(QVariantMap{{QStringLiteral("ticker"), out.ticker}, {QStringLiteral("amount"), out.amount}});
                    break;
                }
            }
        }
        m_activePlanRecipes.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("buildingTicker"), r.buildingTicker},
            {QStringLiteral("recipeId"), r.recipeId},
            {QStringLiteral("share"), r.share},
            {QStringLiteral("inputs"), inList},
            {QStringLiteral("outputs"), outList}
        });
    }

    // Comparison against first plan (baseline)
    const SimulationResult &baseSim = allSims.first();
    for (int i = 0; i < allSims.size(); ++i) {
        const auto &s = allSims[i];
        const double deltaProfit = s.dailyNetProfit - baseSim.dailyNetProfit;
        const double deltaCapEx = s.totalCapEx - baseSim.totalCapEx;
        const double marginalPayback = (deltaProfit > 0.0 && deltaCapEx > 0.0) ? (deltaCapEx / deltaProfit) : 0.0;
        m_planComparison.append(QVariantMap{
            {QStringLiteral("name"), s.planName},
            {QStringLiteral("planetId"), s.planetId},
            {QStringLiteral("areaUsed"), s.areaUsed},
            {QStringLiteral("dailyNetProfit"), s.dailyNetProfit},
            {QStringLiteral("profitPerArea"), s.profitPerArea},
            {QStringLiteral("totalCapEx"), s.totalCapEx},
            {QStringLiteral("paybackDays"), s.paybackDays},
            {QStringLiteral("deltaProfit"), deltaProfit},
            {QStringLiteral("deltaCapEx"), deltaCapEx},
            {QStringLiteral("marginalPayback"), marginalPayback}
        });
    }

    // Empire rollup
    QVariantList empireIoList;
    for (auto it = empireNetIo.cbegin(); it != empireNetIo.cend(); ++it) {
        if (std::abs(it.value()) < 0.01)
            continue;
        const double price = m_gameData.priceFor(it.key(), m_settings.exchange,
                                                 it.value() >= 0.0 ? m_settings.sellMode : m_settings.buyMode);
        empireIoList.append(QVariantMap{
            {QStringLiteral("ticker"), it.key()},
            {QStringLiteral("netPerDay"), it.value()},
            {QStringLiteral("valuePerDay"), it.value() * price},
            {QStringLiteral("kind"), it.value() >= 0.0 ? QStringLiteral("EXPORT") : QStringLiteral("IMPORT")}
        });
    }
    std::sort(empireIoList.begin(), empireIoList.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("valuePerDay")).toDouble()
             > b.toMap().value(QStringLiteral("valuePerDay")).toDouble();
    });

    m_empireSummary = {
        {QStringLiteral("activePlans"), empireActivePlans},
        {QStringLiteral("totalArea"), empireArea},
        {QStringLiteral("dailyNetProfit"), empireNetProfit},
        {QStringLiteral("totalCapEx"), empireCapEx},
        {QStringLiteral("paybackDays"), empireNetProfit > 0.0 ? (empireCapEx / empireNetProfit) : 0.0},
        {QStringLiteral("materialIo"), empireIoList}
    };

    emit plansChanged();
}

void Backend::recomputeDashboard() {
    // 1. Live Burn & Production Inputs + Safe-to-Sell table
    m_burnList.clear();
    QHash<QString, double> baseStock;
    for (const auto &st : m_company.storages) {
        if (st.type == QStringLiteral("STORE")) {
            for (const auto &it : st.items)
                baseStock[it.ticker] += it.amount;
        }
    }

    // Aggregate queued order input needs AND live daily production rates from FIO /production
    QHash<QString, double> queuedNeeds;
    QHash<QString, double> prodConsPerDay;
    QHash<QString, double> prodOutPerDay;
    bool hasLiveProdRates = false;
    for (const auto &pl : m_company.productionLines) {
        for (auto it = pl.queuedInputs.cbegin(); it != pl.queuedInputs.cend(); ++it)
            queuedNeeds[it.key()] += it.value();
        for (auto it = pl.dailyInputs.cbegin(); it != pl.dailyInputs.cend(); ++it) {
            prodConsPerDay[it.key()] += it.value();
            hasLiveProdRates = true;
        }
        for (auto it = pl.dailyOutputs.cbegin(); it != pl.dailyOutputs.cend(); ++it) {
            prodOutPerDay[it.key()] += it.value();
            hasLiveProdRates = true;
        }
    }

    // Fall back to active plan production rates ONLY if no live FIO /production data is synced yet
    if (!hasLiveProdRates) {
        for (const auto &plan : m_plans) {
            if (!plan.activeInEmpire)
                continue;
            const PlanetInfo planet = resolvePlanet(plan.planetId);
            const SimulationResult sim = SimulationEngine::simulate(
                plan, planet, m_gameData, m_settings.exchange, m_settings.buyMode, m_settings.sellMode);
            for (const auto &io : sim.materialIo) {
                if (io.consumedPerDay > 0.0) prodConsPerDay[io.ticker] += io.consumedPerDay;
                if (io.producedPerDay > 0.0) prodOutPerDay[io.ticker] += io.producedPerDay;
            }
        }
    }

    // Aggregate workforce burn from live FIO /csv/burnrate
    QHash<QString, double> wfBurnPerDay;
    QHash<QString, double> wfBurnStock;
    QHash<QString, QString> planetLabelByTicker;
    for (const auto &b : m_company.burnRows) {
        wfBurnPerDay[b.ticker] += b.dailyConsumption;
        if (b.stock > 0.0) wfBurnStock[b.ticker] = b.stock;
        planetLabelByTicker[b.ticker] = b.planetName;
    }

    QSet<QString> allTracked;
    for (auto it = wfBurnPerDay.cbegin(); it != wfBurnPerDay.cend(); ++it) allTracked.insert(it.key());
    for (auto it = queuedNeeds.cbegin(); it != queuedNeeds.cend(); ++it) allTracked.insert(it.key());
    for (auto it = prodConsPerDay.cbegin(); it != prodConsPerDay.cend(); ++it) allTracked.insert(it.key());

    struct BurnEntry {
        QString ticker;
        QString role;
        double stock = 0.0;
        double queued = 0.0;
        double wfBurn = 0.0;
        double prodUse = 0.0;
        double totalUse = 0.0;
        double daysLeft = 999.0;
        QString status;
        int buy14d = 0;
        int safeSell = 0;
        double ask = 0.0;
    };
    QVector<BurnEntry> entries;

    for (const QString &t : allTracked) {
        BurnEntry e;
        e.ticker = t;
        e.wfBurn = wfBurnPerDay.value(t, 0.0);
        e.prodUse = prodConsPerDay.value(t, 0.0);
        e.queued = queuedNeeds.value(t, 0.0);
        e.totalUse = e.wfBurn + e.prodUse;
        e.stock = wfBurnStock.contains(t) ? wfBurnStock.value(t) : baseStock.value(t, 0.0);
        e.role = (e.wfBurn > 0.0 && (e.prodUse > 0.0 || e.queued > 0.0)) ? QStringLiteral("WF+PROD")
               : (e.wfBurn > 0.0 ? QStringLiteral("WF") : QStringLiteral("PROD"));

        const double localOut = prodOutPerDay.value(t, 0.0);
        const double netDeficit = std::max(0.0, e.totalUse - localOut);
        const bool selfSufficient = localOut >= e.totalUse - 0.01 && localOut > 0.01;

        // Safe-to-Sell reserve floor:
        // - Net-deficit / imported items: never mark as Safe Sell (0)
        // - Locally-produced WF consumables (e.g. RAT/DW): keep 7d workforce buffer
        // - Locally-produced PROD intermediates (e.g. GRN/VEG/BEA): keep max(Queued, 1d prod use)
        const double reserveFloor = (7.0 * e.wfBurn) + std::max(e.queued, 1.0 * e.prodUse);
        const bool isNetDeficit = netDeficit > 0.01;
        e.safeSell = isNetDeficit ? 0 : std::max(0, static_cast<int>(std::floor(e.stock - reserveFloor)));

        if (e.queued > e.stock + 0.01) {
            e.daysLeft = e.totalUse > 0.0 ? (e.stock / e.totalUse) : 0.0;
            e.status = QStringLiteral("SHORT Q!");
        } else if (selfSufficient) {
            // Locally self-sufficient: SURPLUS only when Safe Sell > 0 (matches PACK SURPLUS!)
            e.daysLeft = e.totalUse > 0.0 ? (e.stock / e.totalUse) : 999.0;
            if (e.safeSell > 0)
                e.status = QStringLiteral("SURPLUS");
            else if (e.wfBurn > 0.0 && e.daysLeft < 3.0)
                e.status = QStringLiteral("WATCH");
            else
                e.status = QStringLiteral("HOLDING");
        } else if (e.wfBurn > 0.0) {
            // Imported workforce consumables always measure gross runway on hand
            e.daysLeft = e.totalUse > 0.0 ? (e.stock / e.totalUse) : 999.0;
            e.status = e.daysLeft < 7.0 ? QStringLiteral("RESTOCK!")
                     : (e.daysLeft < 14.0 ? QStringLiteral("WATCH") : QStringLiteral("OK"));
        } else if (netDeficit > 0.01) {
            e.daysLeft = e.stock / netDeficit;
            e.status = e.daysLeft < 7.0 ? QStringLiteral("RESTOCK!")
                     : (e.daysLeft < 14.0 ? QStringLiteral("WATCH") : QStringLiteral("OK"));
        } else {
            e.daysLeft = e.totalUse > 0.0 ? (e.stock / e.totalUse) : 999.0;
            e.status = e.safeSell > 0 ? QStringLiteral("SURPLUS") : QStringLiteral("OK");
        }

        // Only recommend CX buys for net-imported materials (or immediate queued shortages)
        const double buyTargetDays = selfSufficient ? 0.0 : (14.0 * netDeficit);
        const double neededFloor = std::max(e.queued, buyTargetDays);
        e.buy14d = std::max(0, static_cast<int>(qCeil(neededFloor - e.stock)));
        e.ask = m_gameData.priceFor(t, m_settings.exchange, QStringLiteral("Ask"));
        entries.push_back(e);
    }

    // Sort: Urgent/Short first, then WF consumables, then PROD inputs alphabetically
    auto prio = [](const BurnEntry &e) {
        if (e.status == QStringLiteral("SHORT Q!") || e.status == QStringLiteral("RESTOCK!")) return 0;
        if (e.status == QStringLiteral("WATCH")) return 1;
        if (e.role.startsWith(QStringLiteral("WF"))) return 2;
        return 3;
    };
    std::sort(entries.begin(), entries.end(), [&](const BurnEntry &a, const BurnEntry &b) {
        if (prio(a) != prio(b)) return prio(a) < prio(b);
        return a.ticker < b.ticker;
    });

    for (const auto &e : entries) {
        m_burnList.append(QVariantMap{
            {QStringLiteral("planet"), planetLabelByTicker.value(e.ticker, resolvePlanet(m_settings.homePlanet).name)},
            {QStringLiteral("ticker"), e.ticker},
            {QStringLiteral("role"), e.role},
            {QStringLiteral("stock"), e.stock},
            {QStringLiteral("queued"), e.queued},
            {QStringLiteral("dailyBurn"), e.totalUse},
            {QStringLiteral("wfBurn"), e.wfBurn},
            {QStringLiteral("prodUse"), e.prodUse},
            {QStringLiteral("daysLeft"), e.daysLeft},
            {QStringLiteral("status"), e.status},
            {QStringLiteral("buy14d"), e.buy14d},
            {QStringLiteral("safeSell"), e.safeSell},
            {QStringLiteral("ask"), e.ask},
            {QStringLiteral("restockCost"), e.buy14d * e.ask}
        });
    }

    // 2. Fleet & Base Fuel table
    m_fleetList.clear();
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    QHash<QString, QString> shipDisplayByReg;
    for (const auto &sh : m_company.ships) {
        const QString reg = sh.registration.toUpper();
        const QString alias = m_settings.shipAliases.value(reg).trimmed();
        const QString gameName = sh.name.trimmed();
        const QString customName = !alias.isEmpty() ? alias : gameName;
        const QString displayName = customName.isEmpty() ? sh.registration : customName;
        shipDisplayByReg[reg] = customName.isEmpty()
                                    ? sh.registration
                                    : QStringLiteral("%1 (%2)").arg(customName, sh.registration);

        const int jumps = static_cast<int>(std::floor(sh.ftlFuel / 68.0));
        QString locText = sh.location;
        if (sh.inFlight) {
            const qint64 minsLeft = std::max<qint64>(0, (sh.arrivalMs - nowMs) / 60000);
            locText = QStringLiteral("In flight -> %1 (%2h %3m)").arg(sh.destination).arg(minsLeft / 60).arg(minsLeft % 60);
        }
        m_fleetList.append(QVariantMap{
            {QStringLiteral("name"), displayName},
            {QStringLiteral("registration"), sh.registration},
            {QStringLiteral("customName"), customName},
            {QStringLiteral("isShip"), true},
            {QStringLiteral("sf"), sh.stlFuel},
            {QStringLiteral("ff"), sh.ftlFuel},
            {QStringLiteral("jumps"), jumps},
            {QStringLiteral("status"), sh.ftlFuel < 150.0 ? QStringLiteral("REFUEL") : QStringLiteral("READY")},
            {QStringLiteral("location"), locText},
            {QStringLiteral("inFlight"), sh.inFlight}
        });
    }
    // Add home base fuel reserve row if present
    if (baseStock.contains(QStringLiteral("SF")) || baseStock.contains(QStringLiteral("FF"))) {
        const double sf = baseStock.value(QStringLiteral("SF"), 0.0);
        const double ff = baseStock.value(QStringLiteral("FF"), 0.0);
        m_fleetList.append(QVariantMap{
            {QStringLiteral("name"), m_settings.homePlanet},
            {QStringLiteral("registration"), QString()},
            {QStringLiteral("customName"), QString()},
            {QStringLiteral("isShip"), false},
            {QStringLiteral("sf"), sf},
            {QStringLiteral("ff"), ff},
            {QStringLiteral("jumps"), static_cast<int>(std::floor(ff / 68.0))},
            {QStringLiteral("status"), ff < 100.0 ? QStringLiteral("LOW") : QStringLiteral("READY")},
            {QStringLiteral("location"), QStringLiteral("Base Fuel Reserve")},
            {QStringLiteral("inFlight"), false}
        });
    }

    // 3. Production Lines summary
    m_productionList.clear();
    for (const auto &pl : m_company.productionLines) {
        m_productionList.append(QVariantMap{
            {QStringLiteral("planetId"), pl.planetId},
            {QStringLiteral("type"), pl.type},
            {QStringLiteral("capacity"), pl.capacity},
            {QStringLiteral("efficiencyPct"), pl.efficiency * 100.0},
            {QStringLiteral("active"), pl.activeOrders},
            {QStringLiteral("queued"), pl.queuedOrders},
            {QStringLiteral("idle"), pl.activeOrders == 0}
        });
    }

    // 3a. Automated Repair Tracker (Buildings grouped by planet+type + Individual Ships)
    m_repairList.clear();
    struct RepairRow {
        QString kind; // "BLD" or "SHIP"
        QString asset;
        QString location;
        int count = 1;
        double minCondPct = 100.0;
        double maxAgeDays = 0.0;
        double estDaysTo80 = 36.0;
        QString status;
        QHash<QString, double> mats;
        double costAic = 0.0;
        int dueInGroup = 0;
        int watchInGroup = 0;
    };
    QVector<RepairRow> repRows;
    int totalDue = 0;
    int totalWatch = 0;
    double lowestCondPct = 100.0;
    double soonestDueDays = 999.0;
    QHash<QString, double> dueBldMats;
    QHash<QString, double> dueShipMats;

    // Group site buildings by (planetId, ticker)
    for (const auto &site : m_company.sites) {
        QHash<QString, RepairRow> byTicker;
        for (const auto &b : site.buildings) {
            if (b.ticker == QStringLiteral("CM") && b.repairMaterials.isEmpty())
                continue;
            const double condPct = std::clamp(b.condition * 100.0, 0.0, 100.0);
            const double ageDays = b.lastRepairOrCreatedMs > 0
                                       ? std::max(0.0, static_cast<double>(nowMs - b.lastRepairOrCreatedMs) / 86400000.0)
                                       : std::max(0.0, (100.0 - condPct) * 1.8);
            const double daysTo80 = std::max(0.0, (condPct - 80.0) * 1.8);
            lowestCondPct = std::min(lowestCondPct, condPct);
            soonestDueDays = std::min(soonestDueDays, daysTo80);

            auto &row = byTicker[b.ticker];
            if (row.asset.isEmpty()) {
                row.kind = QStringLiteral("BLD");
                row.asset = b.ticker;
                row.location = site.planetId;
                row.count = 0;
                row.minCondPct = 100.0;
                row.estDaysTo80 = 999.0;
            }
            row.count++;
            row.minCondPct = std::min(row.minCondPct, condPct);
            row.maxAgeDays = std::max(row.maxAgeDays, ageDays);
            row.estDaysTo80 = std::min(row.estDaysTo80, daysTo80);
            for (const auto &rm : b.repairMaterials)
                row.mats[rm.ticker] += rm.amount;

            if (condPct <= 80.0) {
                row.dueInGroup++;
                totalDue++;
                for (const auto &rm : b.repairMaterials)
                    dueBldMats[rm.ticker] += rm.amount;
            } else if (condPct <= 85.0) {
                row.watchInGroup++;
                totalWatch++;
            }
        }
        for (auto it = byTicker.begin(); it != byTicker.end(); ++it) {
            auto &r = it.value();
            if (r.count > 1)
                r.asset = QStringLiteral("%1 ×%2").arg(r.asset).arg(r.count);
            r.status = r.minCondPct <= 80.0 ? QStringLiteral("REPAIR!")
                     : (r.minCondPct <= 85.0 ? QStringLiteral("WATCH") : QStringLiteral("OK"));
            for (auto mit = r.mats.cbegin(); mit != r.mats.cend(); ++mit)
                r.costAic += mit.value() * m_gameData.priceFor(mit.key(), m_settings.exchange, m_settings.buyMode);
            repRows.push_back(r);
        }
    }

    // Individual ships
    for (const auto &sh : m_company.ships) {
        const QString reg = sh.registration.toUpper();
        const QString alias = m_settings.shipAliases.value(reg).trimmed();
        const QString customName = !alias.isEmpty() ? alias : sh.name.trimmed();
        const double condPct = std::clamp(sh.condition * 100.0, 0.0, 100.0);
        const double ageDays = sh.lastRepairOrCreatedMs > 0
                                   ? std::max(0.0, static_cast<double>(nowMs - sh.lastRepairOrCreatedMs) / 86400000.0)
                                   : std::max(0.0, (100.0 - condPct) * 1.8);
        const double daysTo80 = std::max(0.0, (condPct - 80.0) * 1.8);
        lowestCondPct = std::min(lowestCondPct, condPct);
        soonestDueDays = std::min(soonestDueDays, daysTo80);

        RepairRow r;
        r.kind = QStringLiteral("SHIP");
        r.asset = customName.isEmpty() ? sh.registration : customName;
        r.location = QStringLiteral("SHIP");
        r.count = 1;
        r.minCondPct = condPct;
        r.maxAgeDays = ageDays;
        r.estDaysTo80 = daysTo80;
        r.status = condPct <= 80.0 ? QStringLiteral("REPAIR!")
                 : (condPct <= 85.0 ? QStringLiteral("WATCH") : QStringLiteral("OK"));
        for (const auto &rm : sh.repairMaterials) {
            r.mats[rm.ticker] += rm.amount;
            r.costAic += rm.amount * m_gameData.priceFor(rm.ticker, m_settings.exchange, m_settings.buyMode);
        }
        if (condPct <= 80.0) {
            r.dueInGroup = 1;
            totalDue++;
            for (const auto &rm : sh.repairMaterials)
                dueShipMats[rm.ticker] += rm.amount;
        } else if (condPct <= 85.0) {
            r.watchInGroup = 1;
            totalWatch++;
        }
        repRows.push_back(r);
    }

    std::sort(repRows.begin(), repRows.end(), [](const RepairRow &a, const RepairRow &b) {
        if (std::abs(a.minCondPct - b.minCondPct) > 0.05) return a.minCondPct < b.minCondPct;
        return a.asset < b.asset;
    });

    for (int i = 0; i < repRows.size(); ++i) {
        const auto &r = repRows[i];
        QStringList matParts;
        QVariantList matList;
        QStringList keys = r.mats.keys();
        std::sort(keys.begin(), keys.end());
        for (const QString &k : keys) {
            const int amt = static_cast<int>(qCeil(r.mats.value(k)));
            if (amt > 0) {
                matParts << QStringLiteral("%1 %2").arg(amt).arg(k);
                matList.append(QVariantMap{{QStringLiteral("ticker"), k}, {QStringLiteral("amount"), amt}});
            }
        }
        m_repairList.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("kind"), r.kind},
            {QStringLiteral("asset"), r.asset},
            {QStringLiteral("location"), r.location},
            {QStringLiteral("conditionPct"), r.minCondPct},
            {QStringLiteral("ageDays"), r.maxAgeDays},
            {QStringLiteral("estDaysTo80"), r.estDaysTo80},
            {QStringLiteral("status"), r.status},
            {QStringLiteral("materialsText"), matParts.isEmpty() ? QStringLiteral("—") : matParts.join(QStringLiteral(", "))},
            {QStringLiteral("materials"), matList},
            {QStringLiteral("costAic"), r.costAic}
        });
    }

    // Net due repair cost (building due mats minus base store stock + ship due mats)
    double dueNetCost = 0.0;
    QHash<QString, int> netDueMats;
    for (auto it = dueBldMats.cbegin(); it != dueBldMats.cend(); ++it) {
        const int missing = std::max(0, static_cast<int>(qCeil(it.value() - baseStock.value(it.key(), 0.0))));
        if (missing > 0)
            netDueMats[it.key()] += missing;
    }
    for (auto it = dueShipMats.cbegin(); it != dueShipMats.cend(); ++it) {
        const int need = static_cast<int>(qCeil(it.value()));
        if (need > 0)
            netDueMats[it.key()] += need;
    }
    for (auto it = netDueMats.cbegin(); it != netDueMats.cend(); ++it)
        dueNetCost += it.value() * m_gameData.priceFor(it.key(), m_settings.exchange, m_settings.buyMode);

    m_repairSummary = {
        {QStringLiteral("dueCount"), totalDue},
        {QStringLiteral("watchCount"), totalWatch},
        {QStringLiteral("lowestCondPct"), repRows.isEmpty() ? 100.0 : lowestCondPct},
        {QStringLiteral("nextDueDays"), repRows.isEmpty() ? 0.0 : soonestDueDays},
        {QStringLiteral("dueCostAic"), dueNetCost}
    };

    // 3b. Live Storage Inventories (for authentic APEX square-tile INV panel)
    m_storageList.clear();
    for (const auto &st : m_company.storages) {
        if (st.type == QStringLiteral("STL_FUEL_STORE") || st.type == QStringLiteral("FTL_FUEL_STORE"))
            continue;
        if (st.items.isEmpty())
            continue;
        auto sortedItems = st.items;
        std::sort(sortedItems.begin(), sortedItems.end(), [](const StorageItem &a, const StorageItem &b) {
            return a.amount > b.amount;
        });
        QVariantList itemList;
        for (const auto &it : sortedItems) {
            const auto mIt = m_gameData.materialsByTicker.constFind(it.ticker);
            itemList.append(QVariantMap{
                {QStringLiteral("ticker"), it.ticker},
                {QStringLiteral("amount"), it.amount},
                {QStringLiteral("category"), mIt != m_gameData.materialsByTicker.constEnd() ? mIt->category : QString()}
            });
        }
        QString label = st.planetOrShip;
        if (st.type == QStringLiteral("STORE"))
            label = QStringLiteral("Base Store (%1)").arg(m_settings.homePlanet);
        else if (st.type == QStringLiteral("WAREHOUSE_STORE"))
            label = QStringLiteral("Warehouse (%1)").arg(st.planetOrShip);
        else if (st.type == QStringLiteral("SHIP_STORE"))
            label = QStringLiteral("Ship Hold (%1)").arg(shipDisplayByReg.value(st.planetOrShip.toUpper(), st.planetOrShip));

        m_storageList.append(QVariantMap{
            {QStringLiteral("label"), label},
            {QStringLiteral("type"), st.type},
            {QStringLiteral("items"), itemList}
        });
    }

    // 4. Executive KPIs (respects active faction currency!)
    const double spendableAic = m_company.balances.value(currencyCode(),
                                                         m_metrics.isEmpty() ? 0.0 : m_metrics.last().spendableAic);
    double invValue = 0.0;
    for (const auto &st : m_company.storages) {
        for (const auto &it : st.items)
            invValue += it.amount * m_gameData.priceFor(it.ticker, m_settings.exchange, QStringLiteral("Bid"));
    }
    const double empireCashflow = m_empireSummary.value(QStringLiteral("dailyNetProfit")).toDouble();
    const double liquidation = spendableAic + invValue + m_empireSummary.value(QStringLiteral("totalCapEx")).toDouble();

    int goalsDone = 0;
    for (const auto &g : m_goals) {
        if (g.archived || g.status == QStringLiteral("Done"))
            goalsDone++;
    }

    const double shopCost = m_activeSimMap.value(QStringLiteral("shoppingTotalCost")).toDouble();
    const double waveFundedPct = shopCost > 0.0 ? std::min(100.0, (spendableAic / shopCost) * 100.0) : 100.0;

    m_kpis = {
        {QStringLiteral("spendableAic"), spendableAic},
        {QStringLiteral("liquidationValue"), liquidation > 0.0 ? liquidation : (m_metrics.isEmpty() ? 0.0 : m_metrics.last().liquidationValue)},
        {QStringLiteral("dailyCashflow"), empireCashflow},
        {QStringLiteral("goalsDone"), goalsDone},
        {QStringLiteral("goalsTotal"), static_cast<int>(m_goals.size())},
        {QStringLiteral("waveFundedPct"), waveFundedPct},
        {QStringLiteral("inventoryValue"), invValue}
    };
}

void Backend::recomputeHaul() {
    m_haulItems.clear();
    double totalVal = 0.0;
    double totalW = 0.0;
    double totalV = 0.0;

    for (int i = 0; i < m_haul.size(); ++i) {
        const auto &h = m_haul[i];
        const double price = m_gameData.priceFor(h.ticker, m_settings.exchange, m_settings.sellMode);
        const auto mIt = m_gameData.materialsByTicker.constFind(h.ticker);
        const double w = h.qty * (mIt != m_gameData.materialsByTicker.constEnd() ? mIt->weight : 0.0);
        const double v = h.qty * (mIt != m_gameData.materialsByTicker.constEnd() ? mIt->volume : 0.0);
        const double val = h.qty * price;
        totalVal += val;
        totalW += w;
        totalV += v;
        m_haulItems.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("ticker"), h.ticker},
            {QStringLiteral("qty"), h.qty},
            {QStringLiteral("price"), price},
            {QStringLiteral("value"), val},
            {QStringLiteral("weight"), w},
            {QStringLiteral("volume"), v}
        });
    }

    const double fuelCost = m_settings.roundTripSf * m_gameData.priceFor(QStringLiteral("SF"), m_settings.exchange, QStringLiteral("Ask"))
                          + m_settings.roundTripFf * m_gameData.priceFor(QStringLiteral("FF"), m_settings.exchange, QStringLiteral("Ask"));
    const double holdPct = std::max(
        m_settings.shipWeightCap > 0.0 ? (totalW / m_settings.shipWeightCap) * 100.0 : 0.0,
        m_settings.shipVolumeCap > 0.0 ? (totalV / m_settings.shipVolumeCap) * 100.0 : 0.0);

    m_haulSummary = {
        {QStringLiteral("totalValue"), totalVal},
        {QStringLiteral("totalWeight"), totalW},
        {QStringLiteral("totalVolume"), totalV},
        {QStringLiteral("holdPct"), holdPct},
        {QStringLiteral("fuelCost"), fuelCost},
        {QStringLiteral("fuelPct"), totalVal > 0.0 ? (fuelCost / totalVal) * 100.0 : 0.0}
    };

    // Return Shopping List & Round-Trip Budget/Hold Feasibility
    const double startCash = m_kpis.value(QStringLiteral("spendableAic")).toDouble();
    const double cxBuyingPower = startCash + totalVal;

    // Sort indices by priority (0=Fuel/Urgent -> 1=Restock -> 2=Build/Import/Manual) for cumulative fit check
    QVector<int> order(m_shopping.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return m_shopping[a].priority < m_shopping[b].priority;
    });

    double shopCost = 0.0;
    double shopW = 0.0;
    double shopV = 0.0;
    bool hasUrgentShop = false;

    double remCash = cxBuyingPower;
    double remW = m_settings.shipWeightCap;
    double remV = m_settings.shipVolumeCap;

    QHash<int, QString> fitStatusByIdx;
    QHash<int, int> fitQtyByIdx;
    for (int idx : order) {
        const auto &s = m_shopping[idx];
        const double unitPrice = m_gameData.priceFor(s.ticker, m_settings.exchange, m_settings.buyMode);
        const auto mIt = m_gameData.materialsByTicker.constFind(s.ticker);
        const double unitW = mIt != m_gameData.materialsByTicker.constEnd() ? mIt->weight : 0.0;
        const double unitV = mIt != m_gameData.materialsByTicker.constEnd() ? mIt->volume : 0.0;
        const int want = static_cast<int>(std::floor(s.qty));
        const int byCash = unitPrice > 0.0 ? std::max(0, static_cast<int>(std::floor(remCash / unitPrice))) : want;
        const int byW = unitW > 0.0 ? std::max(0, static_cast<int>(std::floor(remW / unitW))) : want;
        const int byV = unitV > 0.0 ? std::max(0, static_cast<int>(std::floor(remV / unitV))) : want;
        const int maxHold = std::min(byW, byV);
        const int canTake = std::min({want, byCash, maxHold});
        fitQtyByIdx[idx] = canTake;

        if (canTake >= want) {
            fitStatusByIdx[idx] = QStringLiteral("OK");
        } else if (byCash < want && byCash <= maxHold) {
            fitStatusByIdx[idx] = QStringLiteral("OVER CASH");
        } else {
            fitStatusByIdx[idx] = QStringLiteral("OVER HOLD");
        }

        remCash = std::max(0.0, remCash - canTake * unitPrice);
        remW = std::max(0.0, remW - canTake * unitW);
        remV = std::max(0.0, remV - canTake * unitV);
    }

    m_shoppingItems.clear();
    for (int i = 0; i < m_shopping.size(); ++i) {
        const auto &s = m_shopping[i];
        const double unitPrice = m_gameData.priceFor(s.ticker, m_settings.exchange, m_settings.buyMode);
        const auto mIt = m_gameData.materialsByTicker.constFind(s.ticker);
        const double unitW = mIt != m_gameData.materialsByTicker.constEnd() ? mIt->weight : 0.0;
        const double unitV = mIt != m_gameData.materialsByTicker.constEnd() ? mIt->volume : 0.0;
        const double lineCost = s.qty * unitPrice;
        const double lineW = s.qty * unitW;
        const double lineV = s.qty * unitV;
        shopCost += lineCost;
        shopW += lineW;
        shopV += lineV;
        if (s.priority <= 1)
            hasUrgentShop = true;

        m_shoppingItems.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("ticker"), s.ticker},
            {QStringLiteral("qty"), s.qty},
            {QStringLiteral("source"), s.source},
            {QStringLiteral("priority"), s.priority},
            {QStringLiteral("unitPrice"), unitPrice},
            {QStringLiteral("cost"), lineCost},
            {QStringLiteral("weight"), lineW},
            {QStringLiteral("volume"), lineV},
            {QStringLiteral("fitStatus"), fitStatusByIdx.value(i, QStringLiteral("OK"))},
            {QStringLiteral("maxFit"), fitQtyByIdx.value(i, static_cast<int>(s.qty))}
        });
    }

    const double inHoldPct = std::max(
        m_settings.shipWeightCap > 0.0 ? (shopW / m_settings.shipWeightCap) * 100.0 : 0.0,
        m_settings.shipVolumeCap > 0.0 ? (shopV / m_settings.shipVolumeCap) * 100.0 : 0.0);
    const double cashAfterShop = cxBuyingPower - shopCost;
    const double roundTripValue = totalVal + shopCost;
    const double fuelPctOfTrip = roundTripValue > 0.0 ? (fuelCost / roundTripValue) * 100.0 : 0.0;
    const double netCashFlow = totalVal - shopCost - fuelCost;
    const double freeWeightIn = std::max(0.0, m_settings.shipWeightCap - shopW);
    const double freeVolumeIn = std::max(0.0, m_settings.shipVolumeCap - shopV);
    const double extraAffordable = std::max(0.0, cashAfterShop);

    QString verdict;
    QString verdictTone = QStringLiteral("muted"); // green, yellow, red, cyan, muted
    QString verdictDetail;
    const QString cur = currencyCode();

    if (totalVal <= 0.0 && shopCost <= 0.0) {
        verdict = QStringLiteral("EMPTY");
        verdictDetail = QStringLiteral("Add exports or shopping items");
    } else if (holdPct > 100.0 || inHoldPct > 100.0) {
        verdict = QStringLiteral("OVER HOLD");
        verdictTone = QStringLiteral("red");
        verdictDetail = QStringLiteral("Over %1t/%2m³ — click FIT")
                            .arg(m_settings.shipWeightCap, 0, 'f', 0)
                            .arg(m_settings.shipVolumeCap, 0, 'f', 0);
    } else if (cashAfterShop < -0.5) {
        verdict = QStringLiteral("OVER BUDGET");
        verdictTone = QStringLiteral("red");
        verdictDetail = QStringLiteral("Short %1 %2 — click FIT")
                            .arg(static_cast<qint64>(qCeil(-cashAfterShop)))
                            .arg(cur);
    } else if (totalVal > 0.0 && shopCost > 0.0) {
        if (fuelPctOfTrip <= 10.0) {
            verdict = QStringLiteral("WORTH IT");
            verdictTone = QStringLiteral("green");
            verdictDetail = QStringLiteral("Fuel %1% of round-trip value").arg(fuelPctOfTrip, 0, 'f', 1);
        } else if (fuelPctOfTrip <= 20.0) {
            verdict = QStringLiteral("OK TRIP");
            verdictTone = QStringLiteral("yellow");
            verdictDetail = QStringLiteral("Fuel %1% of round-trip value").arg(fuelPctOfTrip, 0, 'f', 1);
        } else {
            verdict = QStringLiteral("SMALL TRIP");
            verdictTone = QStringLiteral("red");
            verdictDetail = QStringLiteral("Fuel %1% — add more cargo").arg(fuelPctOfTrip, 0, 'f', 1);
        }
    } else if (totalVal > 0.0) {
        if (fuelPctOfTrip <= 10.0) {
            verdict = QStringLiteral("WORTH IT");
            verdictTone = QStringLiteral("green");
            verdictDetail = QStringLiteral("Fuel %1% of sales").arg(fuelPctOfTrip, 0, 'f', 1);
        } else if (fuelPctOfTrip <= 18.0) {
            verdict = QStringLiteral("OK HAUL");
            verdictTone = QStringLiteral("yellow");
            verdictDetail = QStringLiteral("Fuel %1% — add return shop").arg(fuelPctOfTrip, 0, 'f', 1);
        } else {
            verdict = QStringLiteral("WAIT / SMALL");
            verdictTone = QStringLiteral("red");
            verdictDetail = QStringLiteral("Fuel %1% — wait or add shop").arg(fuelPctOfTrip, 0, 'f', 1);
        }
    } else {
        if (hasUrgentShop || fuelPctOfTrip <= 15.0) {
            verdict = QStringLiteral("RESTOCK RUN");
            verdictTone = QStringLiteral("cyan");
            verdictDetail = QStringLiteral("Supply run · Fuel %1%").arg(fuelPctOfTrip, 0, 'f', 1);
        } else {
            verdict = QStringLiteral("LOW VALUE");
            verdictTone = QStringLiteral("yellow");
            verdictDetail = QStringLiteral("Fuel %1% — pack exports too").arg(fuelPctOfTrip, 0, 'f', 1);
        }
    }

    m_tripSummary = {
        {QStringLiteral("startCash"), startCash},
        {QStringLiteral("sellRevenue"), totalVal},
        {QStringLiteral("cxBuyingPower"), cxBuyingPower},
        {QStringLiteral("shopCost"), shopCost},
        {QStringLiteral("cashAfterShop"), cashAfterShop},
        {QStringLiteral("extraAffordable"), extraAffordable},
        {QStringLiteral("fuelCost"), fuelCost},
        {QStringLiteral("netCashFlow"), netCashFlow},
        {QStringLiteral("roundTripValue"), roundTripValue},
        {QStringLiteral("fuelPctOfTrip"), fuelPctOfTrip},
        {QStringLiteral("outWeight"), totalW},
        {QStringLiteral("outVolume"), totalV},
        {QStringLiteral("outHoldPct"), holdPct},
        {QStringLiteral("inWeight"), shopW},
        {QStringLiteral("inVolume"), shopV},
        {QStringLiteral("inHoldPct"), inHoldPct},
        {QStringLiteral("freeWeightIn"), freeWeightIn},
        {QStringLiteral("freeVolumeIn"), freeVolumeIn},
        {QStringLiteral("shipWeightCap"), m_settings.shipWeightCap},
        {QStringLiteral("shipVolumeCap"), m_settings.shipVolumeCap},
        {QStringLiteral("shopCount"), static_cast<int>(m_shopping.size())},
        {QStringLiteral("outCount"), static_cast<int>(m_haul.size())},
        {QStringLiteral("verdict"), verdict},
        {QStringLiteral("verdictTone"), verdictTone},
        {QStringLiteral("verdictDetail"), verdictDetail}
    };

    emit haulChanged();
}

void Backend::recomputeGoals() {
    m_goalsList.clear();
    m_completedGoalsList.clear();
    m_activeContractCount = 0;

    // 0. Live Active In-Game Contracts (FIO /contract/allcontracts) — surfaced right at the
    //    top of the Goals list and visually differentiated with isContract: true!
    //    NOTE: In Prosperous Universe, "CLOSED" means signed & active ("deal closed"),
    //    "PARTIALLY_FULFILLED" means active with some conditions done, and "OPEN" is proposed.
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    auto isActiveContractStatus = [](const QString &st) {
        return st == QStringLiteral("CLOSED")
               || st == QStringLiteral("PARTIALLY_FULFILLED")
               || st == QStringLiteral("OPEN");
    };
    auto formatDueCountdown = [&](qint64 dueMs, bool &overdue, bool &urgent) -> QString {
        overdue = false;
        urgent = false;
        if (dueMs <= 0)
            return QStringLiteral("—");
        const qint64 diffMs = dueMs - nowMs;
        if (diffMs <= 0) {
            overdue = true;
            urgent = true;
            return QStringLiteral("DUE!");
        }
        const qint64 totalHrs = diffMs / 3600000LL;
        if (totalHrs < 24) {
            urgent = true;
            return QStringLiteral("%1h").arg(std::max<qint64>(1, totalHrs));
        }
        const qint64 days = totalHrs / 24;
        const qint64 remHrs = totalHrs % 24;
        if (days < 3)
            urgent = true;
        return remHrs > 0 ? QStringLiteral("%1d %2h").arg(days).arg(remHrs)
                          : QStringLiteral("%1d").arg(days);
    };

    QVector<ContractInfo> activeContracts;
    QVector<ContractInfo> fulfilledContracts;
    for (const auto &c : m_company.contracts) {
        if (isActiveContractStatus(c.status))
            activeContracts.push_back(c);
        else if (c.status == QStringLiteral("FULFILLED"))
            fulfilledContracts.push_back(c);
    }
    std::sort(activeContracts.begin(), activeContracts.end(), [](const ContractInfo &a, const ContractInfo &b) {
        const qint64 da = a.dueDateMs > 0 ? a.dueDateMs : std::numeric_limits<qint64>::max();
        const qint64 db = b.dueDateMs > 0 ? b.dueDateMs : std::numeric_limits<qint64>::max();
        return da < db;
    });
    std::sort(fulfilledContracts.begin(), fulfilledContracts.end(), [](const ContractInfo &a, const ContractInfo &b) {
        return a.dateMs > b.dateMs;
    });

    auto buildContractRow = [&](const ContractInfo &c, bool isFulfilled) -> QVariantMap {
        int fulfilled = 0;
        const int total = c.conditions.size();
        int factionContractCount = 0;
        QString primaryAction;
        QStringList rewardParts;
        QStringList summaryParts;
        for (const auto &cond : c.conditions) {
            if (cond.status == QStringLiteral("FULFILLED"))
                fulfilled++;
            const bool isMine = (!c.party.isEmpty() && cond.party == c.party);
            if (cond.type == QStringLiteral("EXPLORATION")) {
                QString desc = cond.address.isEmpty()
                               ? QStringLiteral("Explore planet")
                               : QStringLiteral("Explore %1").arg(cond.address);
                if (primaryAction.isEmpty()) primaryAction = desc;
                summaryParts << desc;
            } else if (cond.type == QStringLiteral("FULFILL_COUNTRY_CONTRACT")) {
                factionContractCount++;
            } else if (cond.type == QStringLiteral("COMEX_PURCHASE_PICKUP")) {
                if (!cond.materialTicker.isEmpty() && cond.materialAmount > 0)
                    rewardParts << QStringLiteral("%1 %2").arg(cond.materialAmount).arg(cond.materialTicker);
            } else if (cond.type == QStringLiteral("PAYMENT") || cond.type == QStringLiteral("LOAN_INSTALLMENT")) {
                if (cond.amount > 0.0) {
                    const QString payStr = QStringLiteral("%1 %2")
                                               .arg(qRound(cond.amount))
                                               .arg(cond.currency.isEmpty() ? currencyCode() : cond.currency);
                    if (!isMine) rewardParts << payStr;
                    else summaryParts << QStringLiteral("Pay %1").arg(payStr);
                }
            } else if (!cond.materialTicker.isEmpty() && cond.materialAmount > 0) {
                QString verb = cond.type == QStringLiteral("PROVISION") ? QStringLiteral("Provide")
                             : (cond.type.contains(QStringLiteral("PICKUP")) ? QStringLiteral("Pickup") : QStringLiteral("Deliver"));
                QString desc = QStringLiteral("%1 %2 %3").arg(verb).arg(cond.materialAmount).arg(cond.materialTicker);
                if (!cond.address.isEmpty())
                    desc += QStringLiteral(" @ %1").arg(cond.address);
                if (primaryAction.isEmpty())
                    primaryAction = desc;
                summaryParts << desc;
            } else if (cond.type.contains(QStringLiteral("SHIPMENT"))) {
                QString desc = cond.weight > 0.0
                               ? QStringLiteral("Ship %1t").arg(cond.weight, 0, 'f', 0)
                               : QStringLiteral("Deliver shipment");
                if (!cond.destination.isEmpty())
                    desc += QStringLiteral(" → %1").arg(cond.destination);
                else if (!cond.address.isEmpty())
                    desc += QStringLiteral(" @ %1").arg(cond.address);
                if (primaryAction.isEmpty())
                    primaryAction = desc;
                summaryParts << desc;
            } else if (cond.type != QStringLiteral("REPUTATION") && primaryAction.isEmpty()) {
                QString nice = cond.type;
                nice.replace('_', ' ');
                if (!nice.isEmpty())
                    primaryAction = nice.left(1) + nice.mid(1).toLower();
            }
        }
        if (factionContractCount > 0 && primaryAction.isEmpty()) {
            primaryAction = QStringLiteral("Fulfill %1 Faction Contract%2")
                                .arg(factionContractCount)
                                .arg(factionContractCount > 1 ? QStringLiteral("s") : QString());
        }

        const QString partner = !c.partnerCode.isEmpty()
                                ? QStringLiteral("%1 (%2)").arg(c.partnerName.isEmpty() ? c.partnerCode : c.partnerName, c.partnerCode)
                                : c.partnerName;
        QString title = !c.name.trimmed().isEmpty() ? c.name.trimmed()
                      : (!primaryAction.isEmpty() ? primaryAction : QStringLiteral("Contract #%1").arg(c.contractLocalId));
        if (!partner.isEmpty() && !title.contains(partner, Qt::CaseInsensitive))
            title += QStringLiteral(" · %1").arg(partner);

        QStringList noteParts;
        noteParts << QStringLiteral("%1/%2 cond").arg(fulfilled).arg(total);
        if (!rewardParts.isEmpty())
            noteParts << QStringLiteral("Reward: %1").arg(rewardParts.join(QStringLiteral(" + ")));
        if (!summaryParts.isEmpty())
            noteParts << summaryParts.join(QStringLiteral(" · "));
        else if (!c.preamble.trimmed().isEmpty() && c.preamble.trimmed().compare(QStringLiteral("preamble"), Qt::CaseInsensitive) != 0)
            noteParts << c.preamble.trimmed();

        bool overdue = false, urgent = false;
        const QString etaText = isFulfilled ? QStringLiteral("Done") : formatDueCountdown(c.dueDateMs, overdue, urgent);
        const double pct = isFulfilled ? 100.0
                                       : (total > 0 ? (static_cast<double>(fulfilled) / total * 100.0) : 0.0);
        const QString stLabel = isFulfilled ? QStringLiteral("FULFILLED")
                              : (overdue ? QStringLiteral("OVERDUE")
                              : (c.status == QStringLiteral("PARTIALLY_FULFILLED") ? QStringLiteral("PARTIAL")
                               : (c.status == QStringLiteral("OPEN") ? QStringLiteral("DRAFT")
                                                                     : QStringLiteral("ACTIVE"))));
        const QString doneDate = (isFulfilled && c.dateMs > 0)
                                 ? QDateTime::fromMSecsSinceEpoch(c.dateMs).toString(QStringLiteral("yyyy-MM-dd"))
                                 : QString();

        return QVariantMap{
            {QStringLiteral("index"), -1},
            {QStringLiteral("isContract"), true},
            {QStringLiteral("contractId"), c.contractLocalId},
            {QStringLiteral("contractUrgent"), urgent},
            {QStringLiteral("contractOverdue"), overdue},
            {QStringLiteral("id"), c.contractLocalId},
            {QStringLiteral("phase"), QStringLiteral("CONTRACT")},
            {QStringLiteral("title"), title},
            {QStringLiteral("type"), QStringLiteral("Contract")},
            {QStringLiteral("target"), static_cast<double>(std::max(1, total))},
            {QStringLiteral("current"), static_cast<double>(isFulfilled ? std::max(1, total) : fulfilled)},
            {QStringLiteral("manualCurrent"), static_cast<double>(fulfilled)},
            {QStringLiteral("autoLink"), true},
            {QStringLiteral("pct"), pct},
            {QStringLiteral("eta"), etaText},
            {QStringLiteral("status"), stLabel},
            {QStringLiteral("rawStatus"), c.status},
            {QStringLiteral("readyToAck"), false},
            {QStringLiteral("archived"), isFulfilled},
            {QStringLiteral("completedDate"), doneDate},
            {QStringLiteral("notes"), noteParts.join(QStringLiteral(" · "))}
        };
    };

    m_activeContractCount = activeContracts.size();
    for (const auto &c : activeContracts)
        m_goalsList.append(buildContractRow(c, false));
    for (const auto &c : fulfilledContracts)
        m_completedGoalsList.append(buildContractRow(c, true));

    const double cash = m_kpis.value(QStringLiteral("spendableAic")).toDouble();
    const double cashflow = m_kpis.value(QStringLiteral("dailyCashflow")).toDouble();
    const int liveBases = std::max<int>(1, m_company.sites.size());
    auto liveAreaForPlanet = [&](const QString &planetId) {
        int a = 25;
        const auto live = liveBuildingsForPlanet(planetId);
        for (auto it = live.cbegin(); it != live.cend(); ++it) {
            if (m_gameData.buildings.contains(it.key()))
                a += m_gameData.buildings.value(it.key()).areaCost * it.value();
        }
        return live.isEmpty() ? m_empireSummary.value(QStringLiteral("totalArea")).toInt() : a;
    };
    const int liveArea = liveAreaForPlanet(m_settings.homePlanet);

    // Fresh live check keys from AdvisorEngine: tracks both live progress while open
    // and automatic resolution when a condition is no longer flagged after sync!
    const auto liveIssues = AdvisorEngine::suggestGoals(m_company, m_plans, m_gameData, m_settings, {}, 200);
    QHash<QString, SuggestedGoal> liveByKey;
    for (const auto &s : liveIssues)
        liveByKey.insert(s.key, s);
    const bool hasLiveContext = !m_company.sites.isEmpty() || !m_plans.isEmpty();

    for (int i = 0; i < m_goals.size(); ++i) {
        const auto &g = m_goals[i];
        QString displayTitle = g.title;
        QString displayNotes = g.notes;
        double target = g.target;
        double cur = g.current;
        const bool isAutoMetric = g.autoLink || g.checkKey.startsWith(QStringLiteral("settle:"));
        if (isAutoMetric) {
            if (g.type == QStringLiteral("AIC")) cur = cash;
            else if (g.type == QStringLiteral("AIC/d")) cur = cashflow;
            else if (g.type == QStringLiteral("Area")) {
                cur = liveArea;
                if (g.checkKey.startsWith(QStringLiteral("fill:"))) {
                    const QString planId = g.checkKey.mid(5);
                    for (const auto &p : m_plans) {
                        if (p.id == planId) {
                            cur = liveAreaForPlanet(p.planetId);
                            break;
                        }
                    }
                }
            }
            else if (g.type == QStringLiteral("Bases")) cur = liveBases;

            // Keep live context notes fresh (e.g. current Area/Cashflow/Free Area) if still active
            if (!g.archived && !g.checkKey.isEmpty()) {
                const auto liveIt = liveByKey.constFind(g.checkKey);
                if (liveIt != liveByKey.constEnd())
                    displayNotes = liveIt->rationale;
            }
        }

        // Universal live tracking & auto-resolution for ALL advisor-generated condition goals
        // (no hardcoded prefix list: any future AdvisorEngine goal with a checkKey works automatically!)
        bool conditionResolved = false;
        if (!g.archived && !g.checkKey.isEmpty() && !isAutoMetric) {
            const auto liveIt = liveByKey.constFind(g.checkKey);
            if (liveIt != liveByKey.constEnd()) {
                // Still open: refresh live telemetry progress & dynamic descriptions without
                // overwriting manual EDIT values on binary (target <= 1) milestones.
                if (liveIt->target > 1.0) {
                    displayTitle = liveIt->title;
                    displayNotes = liveIt->rationale;
                    target = liveIt->target;
                    cur = liveIt->current;
                } else if (g.checkKey.startsWith(QStringLiteral("idle:"))
                           || g.checkKey.startsWith(QStringLiteral("repair:"))) {
                    displayTitle = liveIt->title;
                    displayNotes = liveIt->rationale;
                }
            } else if (hasLiveContext) {
                // AdvisorEngine no longer flags this checkKey -> condition resolved in-game / in plan!
                conditionResolved = true;
                cur = target > 0.0 ? target : 1.0;
            }
        }

        const double pct = target > 0.0 ? std::min(100.0, (cur / target) * 100.0) : (conditionResolved ? 100.0 : 0.0);
        const bool readyToAck = !g.archived && (conditionResolved || pct >= 100.0 || g.status == QStringLiteral("Done"));
        const QString displayStatus = g.archived ? QStringLiteral("Completed")
                                    : (readyToAck ? QStringLiteral("Ready ✓")
                                    : ((pct > 0.0 && g.status == QStringLiteral("Not Started"))
                                           ? QStringLiteral("In Progress")
                                           : g.status));

        QString eta = QStringLiteral("—");
        if (g.archived || readyToAck) {
            eta = QStringLiteral("Ready!");
        } else if (g.type == QStringLiteral("AIC")) {
            if (cur >= target) eta = QStringLiteral("Ready!");
            else if (cashflow > 0.0) eta = QStringLiteral("%1 d").arg(static_cast<int>(qCeil((target - cur) / cashflow)));
        }

        const QVariantMap row{
            {QStringLiteral("index"), i},
            {QStringLiteral("isContract"), false},
            {QStringLiteral("contractId"), QString()},
            {QStringLiteral("contractUrgent"), false},
            {QStringLiteral("contractOverdue"), false},
            {QStringLiteral("id"), g.id},
            {QStringLiteral("phase"), g.phase},
            {QStringLiteral("title"), displayTitle},
            {QStringLiteral("type"), g.type},
            {QStringLiteral("target"), target},
            {QStringLiteral("current"), cur},
            {QStringLiteral("manualCurrent"), g.current},
            {QStringLiteral("autoLink"), g.autoLink},
            {QStringLiteral("pct"), pct},
            {QStringLiteral("eta"), eta},
            {QStringLiteral("status"), displayStatus},
            {QStringLiteral("rawStatus"), g.status},
            {QStringLiteral("readyToAck"), readyToAck},
            {QStringLiteral("archived"), g.archived},
            {QStringLiteral("completedDate"), g.completedDate},
            {QStringLiteral("notes"), displayNotes}
        };

        if (g.archived)
            m_completedGoalsList.append(row);
        else
            m_goalsList.append(row);
    }
    refreshGoalSuggestions();
}

void Backend::refreshGoalSuggestions() {
    m_rawSuggestions = AdvisorEngine::suggestGoals(m_company, m_plans, m_gameData, m_settings, m_goals, 10);
    m_suggestedGoals.clear();
    for (int i = 0; i < m_rawSuggestions.size(); ++i) {
        const auto &s = m_rawSuggestions[i];
        m_suggestedGoals.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("severity"), s.severity},
            {QStringLiteral("phase"), s.phase},
            {QStringLiteral("title"), s.title},
            {QStringLiteral("type"), s.type},
            {QStringLiteral("target"), s.target},
            {QStringLiteral("current"), s.current},
            {QStringLiteral("autoLink"), s.autoLink},
            {QStringLiteral("rationale"), s.rationale}
        });
    }
    emit goalsChanged();
}

void Backend::recomputeMetrics() {
    m_metricsList.clear();
    double prevLiq = 0.0;
    for (int i = 0; i < m_metrics.size(); ++i) {
        const auto &m = m_metrics[i];
        const double delta = (i == 0) ? 0.0 : (m.liquidationValue - prevLiq);
        prevLiq = m.liquidationValue;
        m_metricsList.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("date"), m.date},
            {QStringLiteral("spendableAic"), m.spendableAic},
            {QStringLiteral("liquidationValue"), m.liquidationValue},
            {QStringLiteral("dailyCashflow"), m.dailyCashflow},
            {QStringLiteral("areaUsed"), m.areaUsed},
            {QStringLiteral("pioneers"), m.pioneers},
            {QStringLiteral("satisfactionPct"), m.satisfactionPct},
            {QStringLiteral("activeCogc"), m.activeCogc},
            {QStringLiteral("delta"), delta},
            {QStringLiteral("notes"), m.notes}
        });
    }
    emit metricsChanged();
}

void Backend::recomputeExplorer() {
    const QString q = m_explorerQuery.trimmed().toLower();
    const QString bf = m_explorerBuildingFilter.trimmed().toUpper();
    const QString tf = m_explorerTierFilter.trimmed().toUpper();
    const double eff = std::max(0.01, m_explorerEffPct / 100.0);
    const auto &exPrices = m_gameData.pricesByExchange.value(m_settings.exchange);

    // Precompute daily workforce burn per 100 workers for each tier (essentials + luxuries)
    std::array<double, WorkforceCount> burnPer100{0, 0, 0, 0, 0};
    for (const auto &wn : m_gameData.workforceNeeds) {
        if (wn.tier >= 0 && wn.tier < WorkforceCount)
            burnPer100[wn.tier] += wn.amountPer100 * m_gameData.priceFor(wn.ticker, m_settings.exchange, m_settings.buyMode);
    }

    // 1. Recipe Net-Profit Leaderboard (deducts workforce burn + 180d building repair!)
    PlanetInfo normPlanet;
    normPlanet.surface = true;
    QVariantList recs;
    for (auto it = m_gameData.buildings.cbegin(); it != m_gameData.buildings.cend(); ++it) {
        const BuildingInfo &b = it.value();
        if (!bf.isEmpty() && b.ticker != bf)
            continue;

        // Primary workforce tier of this building
        int highestTier = Pioneer;
        double wfCostPerDay = 0.0;
        for (int t = 0; t < WorkforceCount; ++t) {
            if (b.workforce[t] > 0) {
                highestTier = t;
                wfCostPerDay += (b.workforce[t] / 100.0) * burnPer100[t];
            }
        }
        const QString tierCode = workforceShortCode(highestTier);
        if (!tf.isEmpty() && tf != QStringLiteral("ALL") && tierCode != tf)
            continue;

        // Normal-planet 180d building repair cost/day
        double bldCapEx = 0.0;
        for (const auto &mat : SimulationEngine::buildingBuildMaterials(b, normPlanet))
            bldCapEx += mat.amount * m_gameData.priceFor(mat.ticker, m_settings.exchange, m_settings.buyMode);
        const double repairPerDay = bldCapEx / 180.0;

        for (const auto &r : b.recipes) {
            if (r.durationHours <= 0.0)
                continue;
            const QString outTicker = r.outputs.isEmpty() ? QString() : r.outputs.first().ticker;
            const PriceInfo outPrice = exPrices.value(outTicker);
            if (m_explorerHideIlliquid && (outPrice.demand < 10 && outPrice.traded < 5))
                continue;

            if (!q.isEmpty()) {
                const bool m1 = r.name.toLower().contains(q);
                const bool m2 = b.ticker.toLower().contains(q);
                const bool m3 = outTicker.toLower().contains(q);
                if (!m1 && !m2 && !m3)
                    continue;
            }
            const double batchesPerDay = (24.0 / r.durationHours) * eff;
            double rev = 0.0;
            QVariantList outList;
            for (const auto &o : r.outputs) {
                rev += o.amount * batchesPerDay * m_gameData.priceFor(o.ticker, m_settings.exchange, m_settings.sellMode);
                outList.append(QVariantMap{{QStringLiteral("ticker"), o.ticker}, {QStringLiteral("amount"), o.amount}});
            }
            double cost = 0.0;
            QVariantList inList;
            for (const auto &in : r.inputs) {
                cost += in.amount * batchesPerDay * m_gameData.priceFor(in.ticker, m_settings.exchange, m_settings.buyMode);
                inList.append(QVariantMap{{QStringLiteral("ticker"), in.ticker}, {QStringLiteral("amount"), in.amount}});
            }
            const double gross = rev - cost;
            const double net = gross - wfCostPerDay - repairPerDay;
            const double perArea = b.areaCost > 0 ? (net / b.areaCost) : 0.0;

            const auto mOut = m_gameData.materialsByTicker.constFind(outTicker);
            const QString outName = mOut != m_gameData.materialsByTicker.constEnd() ? mOut->name : outTicker;

            recs.append(QVariantMap{
                {QStringLiteral("building"), b.ticker},
                {QStringLiteral("tier"), tierCode},
                {QStringLiteral("recipe"), r.name},
                {QStringLiteral("output"), outTicker},
                {QStringLiteral("outputName"), outName},
                {QStringLiteral("inputs"), inList},
                {QStringLiteral("outputs"), outList},
                {QStringLiteral("hours"), r.durationHours},
                {QStringLiteral("batchesPerDay"), batchesPerDay},
                {QStringLiteral("revPerDay"), rev},
                {QStringLiteral("costPerDay"), cost},
                {QStringLiteral("wfCostPerDay"), wfCostPerDay},
                {QStringLiteral("repairPerDay"), repairPerDay},
                {QStringLiteral("grossPerDay"), gross},
                {QStringLiteral("profitPerDay"), net},
                {QStringLiteral("profitPerArea"), perArea},
                {QStringLiteral("demand"), outPrice.demand},
                {QStringLiteral("area"), b.areaCost}
            });
        }
    }
    std::sort(recs.begin(), recs.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("profitPerArea")).toDouble()
             > b.toMap().value(QStringLiteral("profitPerArea")).toDouble();
    });
    if (recs.size() > 150)
        recs = recs.mid(0, 150);
    m_recipeLeaderboard = recs;

    // 2. CX Market List
    QVariantList mkts;
    for (auto it = exPrices.cbegin(); it != exPrices.cend(); ++it) {
        const PriceInfo &p = it.value();
        const auto mIt = m_gameData.materialsByTicker.constFind(p.ticker);
        const QString name = mIt != m_gameData.materialsByTicker.constEnd() ? mIt->name : p.ticker;
        const QString cat = mIt != m_gameData.materialsByTicker.constEnd() ? mIt->category : QString();
        if (!q.isEmpty() && !p.ticker.toLower().contains(q) && !name.toLower().contains(q) && !cat.toLower().contains(q))
            continue;
        const double spreadPct = (p.ask > 0.0 && p.bid > 0.0) ? ((p.ask - p.bid) / p.ask) * 100.0 : 0.0;
        mkts.append(QVariantMap{
            {QStringLiteral("ticker"), p.ticker},
            {QStringLiteral("name"), name},
            {QStringLiteral("category"), cat},
            {QStringLiteral("ask"), p.ask},
            {QStringLiteral("bid"), p.bid},
            {QStringLiteral("avg"), p.avg},
            {QStringLiteral("spreadPct"), spreadPct},
            {QStringLiteral("supply"), p.supply},
            {QStringLiteral("demand"), p.demand}
        });
    }
    std::sort(mkts.begin(), mkts.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("ticker")).toString()
             < b.toMap().value(QStringLiteral("ticker")).toString();
    });
    if (mkts.size() > 200)
        mkts = mkts.mid(0, 200);
    m_marketList = mkts;

    emit explorerChanged();
}

// --- Setters & Invokables ---

void Backend::setExchange(const QString &ex) {
    if (m_settings.exchange == ex || ex.isEmpty())
        return;
    m_settings.exchange = ex;
    m_store.saveSettings(m_settings);
    emit settingsChanged();
    recomputeAll();
}

void Backend::setBuyMode(const QString &mode) {
    if (m_settings.buyMode == mode || mode.isEmpty())
        return;
    m_settings.buyMode = mode;
    m_store.saveSettings(m_settings);
    emit settingsChanged();
    recomputeAll();
}

void Backend::setSellMode(const QString &mode) {
    if (m_settings.sellMode == mode || mode.isEmpty())
        return;
    m_settings.sellMode = mode;
    m_store.saveSettings(m_settings);
    emit settingsChanged();
    recomputeAll();
}

void Backend::setSelectedPlanIndex(int idx) {
    const int clamped = std::clamp(idx, 0, static_cast<int>(m_plans.size()) - 1);
    if (clamped == m_selectedPlanIndex)
        return;
    m_selectedPlanIndex = clamped;
    recomputePlans();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::setSubtractInventory(bool v) {
    if (m_subtractInventory == v)
        return;
    m_subtractInventory = v;
    recomputePlans();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::setDiffAgainstLiveBase(bool v) {
    if (m_diffAgainstLiveBase == v)
        return;
    m_diffAgainstLiveBase = v;
    recomputePlans();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::syncNow() {
    if (m_demoMode) {
        setActionNotice(QStringLiteral("Exit Demo Mode to sync your real FIO account"));
        return;
    }
    QStringList planPlanets;
    for (const auto &p : m_plans)
        planPlanets << p.planetId;
    m_fio.syncAll(m_settings, planPlanets);
}

void Backend::syncGalaxy() {
    if (m_demoMode) {
        setActionNotice(QStringLiteral("Exit Demo Mode to download the full 4,576-planet galaxy index"));
        return;
    }
    m_fio.syncGalaxyIndex();
}

bool Backend::hasSavedLiveState() const {
    if (!m_liveBackup.valid)
        return false;
    return !m_liveBackup.settings.fioUsername.isEmpty()
           || !m_liveBackup.settings.fioApiKey.isEmpty()
           || !m_liveBackup.plans.isEmpty()
           || !m_liveBackup.company.sites.isEmpty();
}

void Backend::startDemoMode() {
    if (m_demoMode)
        return;

    // 1. Persist any existing live user state cleanly to disk BEFORE locking read-only
    const bool hasLiveUserData = !m_settings.fioUsername.isEmpty()
                                 || !m_settings.fioApiKey.isEmpty()
                                 || !m_plans.isEmpty()
                                 || !m_goals.isEmpty()
                                 || !m_metrics.isEmpty()
                                 || !m_haul.isEmpty()
                                 || !m_shopping.isEmpty();
    if (hasLiveUserData) {
        m_store.setReadOnly(false);
        m_store.saveSettings(m_settings);
        m_store.savePlans(m_plans);
        m_store.saveGoals(m_goals);
        m_store.saveMetrics(m_metrics);
        m_store.saveHaul(m_haul);
        m_store.saveShopping(m_shopping);
    }

    // 2. Capture an exact in-memory snapshot of the live workspace (zero loss on restore!)
    m_liveBackup = LiveStateBackup{};
    m_liveBackup.valid = true;
    m_liveBackup.settings = m_settings;
    m_liveBackup.gameData = m_gameData;
    m_liveBackup.company = m_company;
    m_liveBackup.galaxy = m_galaxy;
    m_liveBackup.plans = m_plans;
    m_liveBackup.goals = m_goals;
    m_liveBackup.metrics = m_metrics;
    m_liveBackup.haul = m_haul;
    m_liveBackup.shopping = m_shopping;
    m_liveBackup.flights = m_flights;
    m_liveBackup.selectedPlanIndex = m_selectedPlanIndex;
    m_liveBackup.selectedFlightIndex = m_selectedFlightIndex;
    m_liveBackup.subtractInventory = m_subtractInventory;
    m_liveBackup.diffAgainstLiveBase = m_diffAgainstLiveBase;
    m_liveBackup.lastPlanetFilter = m_lastPlanetFilter;
    m_liveBackup.explorerQuery = m_explorerQuery;
    m_liveBackup.explorerBuildingFilter = m_explorerBuildingFilter;
    m_liveBackup.explorerTierFilter = m_explorerTierFilter;
    m_liveBackup.explorerHideIlliquid = m_explorerHideIlliquid;
    m_liveBackup.explorerEffPct = m_explorerEffPct;
    m_liveBackup.lastActionNotice = m_lastActionNotice;

    // 3. Lock persistence so ZERO Demo Mode mutations ever touch disk
    m_demoMode = true;
    m_store.setReadOnly(true);

    // 4. Load completely isolated Demo Logistics Corp bundle
    const DemoBundle demo = buildDemoBundle();
    m_settings = demo.settings;
    m_company = demo.company;
    m_plans = demo.plans;
    m_goals = demo.goals;
    m_metrics = demo.metrics;
    m_haul = demo.haul;
    m_shopping = demo.shopping;
    m_flights = demo.flights;
    m_selectedPlanIndex = 0;
    m_selectedFlightIndex = 0;
    m_subtractInventory = true;
    m_diffAgainstLiveBase = true;
    m_lastPlanetFilter = PlanetFilter{};
    m_explorerQuery.clear();
    m_explorerBuildingFilter.clear();
    m_explorerTierFilter.clear();
    m_explorerHideIlliquid = true;
    m_explorerEffPct = 100.0;

    m_gameData = GameData{};
    m_galaxy = GalaxyIndex{};
    seedFallbackGameDataIfEmpty();
    for (const auto &m : demo.extraMaterials)
        m_gameData.materialsByTicker.insert(m.ticker, m);
    for (const auto &p : demo.extraPrices)
        m_gameData.pricesByExchange[m_settings.exchange].insert(p.ticker, p);
    for (const auto &b : demo.extraBuildings)
        m_gameData.buildings.insert(b.ticker, b);
    for (const auto &p : demo.planets)
        m_gameData.planetsById[p.naturalId] = p;
    m_galaxy.setSystems(demo.systems);
    m_galaxy.setPlanets(demo.planets);

    emit demoModeChanged();
    emit settingsChanged();
    recomputeAll();
    setActionNotice(hasSavedLiveState()
                        ? QStringLiteral("Demo Mode active — your live game state is safely saved and will restore when you exit")
                        : QStringLiteral("Demo Mode active — exploring sample company data (nothing saved to disk)"));
}

void Backend::exitDemoMode() {
    if (!m_demoMode)
        return;
    m_demoMode = false;
    m_store.setReadOnly(false);

    if (m_liveBackup.valid) {
        // Restore exact pre-tour live game state with zero trace of Demo Mode
        m_settings = m_liveBackup.settings;
        m_gameData = m_liveBackup.gameData;
        m_company = m_liveBackup.company;
        m_galaxy = m_liveBackup.galaxy;
        m_plans = m_liveBackup.plans;
        m_goals = m_liveBackup.goals;
        m_metrics = m_liveBackup.metrics;
        m_haul = m_liveBackup.haul;
        m_shopping = m_liveBackup.shopping;
        m_flights = m_liveBackup.flights;
        m_selectedPlanIndex = m_liveBackup.selectedPlanIndex;
        m_selectedFlightIndex = m_liveBackup.selectedFlightIndex;
        m_subtractInventory = m_liveBackup.subtractInventory;
        m_diffAgainstLiveBase = m_liveBackup.diffAgainstLiveBase;
        m_lastPlanetFilter = m_liveBackup.lastPlanetFilter;
        m_explorerQuery = m_liveBackup.explorerQuery;
        m_explorerBuildingFilter = m_liveBackup.explorerBuildingFilter;
        m_explorerTierFilter = m_liveBackup.explorerTierFilter;
        m_explorerHideIlliquid = m_liveBackup.explorerHideIlliquid;
        m_explorerEffPct = m_liveBackup.explorerEffPct;
        m_liveBackup = LiveStateBackup{};

        emit demoModeChanged();
        emit settingsChanged();
        recomputeAll();
        setActionNotice(QStringLiteral("Exited Demo Mode — restored your saved live workspace"));
        return;
    }

    // Fallback: reload clean/real state from disk
    m_settings = m_store.loadSettings();
    m_plans = m_store.loadPlans();
    m_goals = m_store.loadGoals();
    m_metrics = m_store.loadMetrics();
    m_haul = m_store.loadHaul();
    m_shopping = m_store.loadShopping();
    m_flights = m_store.loadFlights();
    m_selectedPlanIndex = 0;
    m_selectedFlightIndex = 0;
    m_company = CompanySnapshot{};
    m_gameData = GameData{};
    m_galaxy = GalaxyIndex{};

    emit demoModeChanged();
    emit settingsChanged();
    reloadFromCache();
    setActionNotice(QStringLiteral("Exited Demo Mode — restored your workspace"));
}

void Backend::markOnboardingSeen() {
    const bool wasDemo = m_demoMode;
    if (wasDemo) {
        if (m_liveBackup.valid)
            m_liveBackup.settings.onboardingSeen = true;
        // Persist onboardingSeen directly on the real settings file without touching demo state
        m_store.setReadOnly(false);
        AppSettings real = m_store.loadSettings();
        real.onboardingSeen = true;
        m_store.saveSettings(real);
        m_store.setReadOnly(true);
    } else {
        m_settings.onboardingSeen = true;
        m_store.saveSettings(m_settings);
    }
    emit settingsChanged();
}

void Backend::connectFioFromWalkthrough(const QString &username, const QString &apiKey, const QString &exchange) {
    if (m_demoMode)
        exitDemoMode();

    m_settings.fioUsername = username.trimmed();
    m_settings.fioApiKey = apiKey.trimmed();
    if (!exchange.trimmed().isEmpty())
        m_settings.exchange = exchange.trimmed().toUpper();
    m_settings.onboardingSeen = true;
    m_store.saveSettings(m_settings);
    emit settingsChanged();
    recomputeAll();
    if (!m_settings.fioUsername.isEmpty()) {
        syncNow();
        setActionNotice(QStringLiteral("Saved FIO credentials for %1 — syncing live data...").arg(m_settings.fioUsername));
    }
}

void Backend::setUiZoom(double zoom) {
    const double clamped = std::round(std::clamp(zoom, 0.75, 1.50) * 20.0) / 20.0;
    if (qFuzzyCompare(clamped, m_settings.uiZoom))
        return;
    m_settings.uiZoom = clamped;
    m_store.saveSettings(m_settings);
    emit settingsChanged();
}

void Backend::adjustUiZoom(double delta) {
    setUiZoom(m_settings.uiZoom + delta);
}

void Backend::openDataDirectory() const {
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_store.dataDir()));
}

void Backend::setCheckUpdatesOnLaunch(bool enabled) {
    if (m_settings.checkUpdatesOnLaunch == enabled)
        return;
    m_settings.checkUpdatesOnLaunch = enabled;
    m_store.saveSettings(m_settings);
    emit settingsChanged();
}

void Backend::checkForUpdates(bool userInitiated) {
    const QString curVer = QCoreApplication::applicationVersion().isEmpty()
                               ? QStringLiteral(PRUNOPS_VERSION)
                               : QCoreApplication::applicationVersion();
    m_updater.checkLatest(curVer, userInitiated);
}

void Backend::startUpdateInstall() {
    m_updater.startDownloadAndInstall();
}

void Backend::cancelUpdateDownload() {
    m_updater.cancelDownload();
}

void Backend::skipAvailableUpdate() {
    const QString v = m_updater.latestVersion();
    if (v.isEmpty())
        return;
    m_settings.skippedUpdateVersion = v;
    m_store.saveSettings(m_settings);
    emit settingsChanged();
    setActionNotice(QStringLiteral("Skipped update reminder for v%1").arg(v));
}

void Backend::openUpdateReleasePage() const {
    const QString url = m_updater.releaseUrl().isEmpty()
                            ? QStringLiteral("https://github.com/raqune89/prunops/releases")
                            : m_updater.releaseUrl();
    QDesktopServices::openUrl(QUrl(url));
}

void Backend::openGitHubRepo() const {
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/raqune89/prunops/releases")));
}

QString Backend::fullChangelogText() const {
    QFile f(QStringLiteral(":/CHANGELOG.md"));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString::fromUtf8(f.readAll()).trimmed();
    return {};
}

QString Backend::appVersion() const {
    return QStringLiteral(PRUNOPS_VERSION);
}

QString Backend::diagnosticSummary() const {
#ifdef PRUNOPS_DEV_BUILD
    const QString channel = QStringLiteral("Dev");
#else
    const QString channel = QStringLiteral("Prod");
#endif
    return QStringLiteral(
               "PrUn Ops: v%1 (%2)\n"
               "OS: %3 (%4)\n"
               "Qt: %5  ·  Zoom: %6%")
        .arg(appVersion(),
             channel,
             QSysInfo::prettyProductName(),
             QSysInfo::currentCpuArchitecture(),
             QString::fromLatin1(qVersion()),
             QString::number(qRound(m_settings.uiZoom * 100.0)));
}

void Backend::copyDiagnosticSummary() {
    if (auto *cb = QGuiApplication::clipboard())
        cb->setText(diagnosticSummary());
    setActionNotice(QStringLiteral("Copied sanitized system info to clipboard"));
}

void Backend::openFeedbackUrl(const QString &kind) const {
    const QString k = kind.trimmed().toLower();
    if (k == QStringLiteral("issues")) {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/raqune89/prunops/issues")));
        return;
    }

    QUrl url(QStringLiteral("https://github.com/raqune89/prunops/issues/new"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("version"), appVersion());

    if (k == QStringLiteral("feature")) {
        q.addQueryItem(QStringLiteral("template"), QStringLiteral("feature_request.yml"));
    } else {
        q.addQueryItem(QStringLiteral("template"), QStringLiteral("bug_report.yml"));
        const QString osName = QSysInfo::prettyProductName();
        if (osName.contains(QStringLiteral("Windows 11"), Qt::CaseInsensitive))
            q.addQueryItem(QStringLiteral("os"), QStringLiteral("Windows 11"));
        else if (osName.contains(QStringLiteral("Windows"), Qt::CaseInsensitive))
            q.addQueryItem(QStringLiteral("os"), QStringLiteral("Windows 10"));
        else if (osName.contains(QStringLiteral("macOS"), Qt::CaseInsensitive)
                 || osName.contains(QStringLiteral("Darwin"), Qt::CaseInsensitive))
            q.addQueryItem(QStringLiteral("os"), QStringLiteral("macOS"));
        else
            q.addQueryItem(QStringLiteral("os"), QStringLiteral("Linux"));
        q.addQueryItem(QStringLiteral("diagnostics"), diagnosticSummary());
    }
    url.setQuery(q);
    QDesktopServices::openUrl(url);
}

void Backend::saveSettings(const QString &username, const QString &apiKey, const QString &companyCode,
                           const QString &homePlanet, const QString &exchange,
                           const QString &buyMode, const QString &sellMode,
                           double shipWeightCap, double shipVolumeCap,
                           double roundTripSf, double roundTripFf) {
    if (m_demoMode)
        exitDemoMode();
    m_settings.fioUsername = username.trimmed();
    m_settings.fioApiKey = apiKey.trimmed();
    m_settings.companyCode = companyCode.trimmed().toUpper();
    m_settings.homePlanet = homePlanet.trimmed();
    m_settings.exchange = exchange.trimmed().toUpper();
    m_settings.buyMode = buyMode;
    m_settings.sellMode = sellMode;
    m_settings.shipWeightCap = std::max(1.0, shipWeightCap);
    m_settings.shipVolumeCap = std::max(1.0, shipVolumeCap);
    m_settings.roundTripSf = std::max(0.0, roundTripSf);
    m_settings.roundTripFf = std::max(0.0, roundTripFf);
    m_settings.onboardingSeen = true;
    m_store.saveSettings(m_settings);
    emit settingsChanged();
    recomputeAll();
}

void Backend::setActionNotice(const QString &msg) {
    m_lastActionNotice = msg;
    emit actionNoticeChanged();
}

void Backend::clearActionNotice() {
    if (!m_lastActionNotice.isEmpty()) {
        m_lastActionNotice.clear();
        emit actionNoticeChanged();
    }
}

void Backend::addHaulItem(const QString &ticker, double qty) {
    const QString t = ticker.trimmed().toUpper();
    if (t.isEmpty() || qty <= 0.0)
        return;
    for (auto &h : m_haul) {
        if (h.ticker == t) {
            h.qty += qty;
            m_store.saveHaul(m_haul);
            recomputeHaul();
            setActionNotice(QStringLiteral("Added %1 %2 to outbound haul").arg(static_cast<int>(qty)).arg(t));
            return;
        }
    }
    m_haul.push_back({t, qty});
    m_store.saveHaul(m_haul);
    recomputeHaul();
    setActionNotice(QStringLiteral("Added %1 %2 to outbound haul").arg(static_cast<int>(qty)).arg(t));
}

void Backend::adjustHaulTicker(const QString &ticker, double delta) {
    const QString t = ticker.trimmed().toUpper();
    if (t.isEmpty() || qFuzzyIsNull(delta))
        return;
    if (delta > 0.0) {
        addHaulItem(t, delta);
        return;
    }
    for (int i = 0; i < m_haul.size(); ++i) {
        if (m_haul[i].ticker == t) {
            const double nextQty = m_haul[i].qty + delta;
            if (nextQty <= 0.0) {
                m_haul.removeAt(i);
                setActionNotice(QStringLiteral("Removed %1 from outbound haul").arg(t));
            } else {
                m_haul[i].qty = nextQty;
                setActionNotice(QStringLiteral("Adjusted %1 in outbound haul to %2").arg(t).arg(static_cast<int>(nextQty)));
            }
            m_store.saveHaul(m_haul);
            recomputeHaul();
            return;
        }
    }
}

void Backend::updateHaulItem(int index, double qty) {
    if (index < 0 || index >= m_haul.size())
        return;
    if (qty <= 0.0) {
        m_haul.removeAt(index);
    } else {
        m_haul[index].qty = qty;
    }
    m_store.saveHaul(m_haul);
    recomputeHaul();
}

void Backend::removeHaulItem(int index) {
    if (index < 0 || index >= m_haul.size())
        return;
    m_haul.removeAt(index);
    m_store.saveHaul(m_haul);
    recomputeHaul();
}

void Backend::clearHaul() {
    m_haul.clear();
    m_store.saveHaul(m_haul);
    recomputeHaul();
    setActionNotice(QStringLiteral("Cleared outbound haul"));
}

void Backend::packSurplusIntoHaul() {
    // Keep fuel & building prefabs out of automatic sell-haul packing
    static const QSet<QString> kSkip = {
        QStringLiteral("SF"), QStringLiteral("FF"), QStringLiteral("MCG"), QStringLiteral("AEF"),
        QStringLiteral("SEA"), QStringLiteral("HSE"), QStringLiteral("MGC"), QStringLiteral("BL"),
        QStringLiteral("INS"), QStringLiteral("TSH"), QStringLiteral("BBH"), QStringLiteral("BSE"),
        QStringLiteral("BDE"), QStringLiteral("BTA"), QStringLiteral("LBH"), QStringLiteral("LSE"),
        QStringLiteral("LDE"), QStringLiteral("LTA"), QStringLiteral("RBH"), QStringLiteral("RSE"),
        QStringLiteral("RDE"), QStringLiteral("RTA"), QStringLiteral("ABH"), QStringLiteral("ASE"),
        QStringLiteral("ADE"), QStringLiteral("ATA")
    };

    QHash<QString, double> baseStock;
    for (const auto &st : m_company.storages) {
        if (st.type == QStringLiteral("STORE")) {
            for (const auto &it : st.items)
                baseStock[it.ticker] += it.amount;
        }
    }

    // Reserve floor from m_burnList (14d WF burn + max(queued, 5d prod input))
    QHash<QString, int> safeSellByTicker;
    for (const QVariant &v : m_burnList) {
        const auto m = v.toMap();
        safeSellByTicker[m.value(QStringLiteral("ticker")).toString()] = m.value(QStringLiteral("safeSell")).toInt();
    }

    m_haul.clear();
    for (auto it = baseStock.cbegin(); it != baseStock.cend(); ++it) {
        if (kSkip.contains(it.key()))
            continue;
        const int qty = safeSellByTicker.contains(it.key())
                            ? safeSellByTicker.value(it.key())
                            : static_cast<int>(std::floor(it.value()));
        if (qty > 0)
            m_haul.push_back({it.key(), static_cast<double>(qty)});
    }
    std::sort(m_haul.begin(), m_haul.end(), [&](const HaulItem &a, const HaulItem &b) {
        const double va = a.qty * m_gameData.priceFor(a.ticker, m_settings.exchange, m_settings.sellMode);
        const double vb = b.qty * m_gameData.priceFor(b.ticker, m_settings.exchange, m_settings.sellMode);
        return va > vb;
    });
    m_store.saveHaul(m_haul);
    recomputeHaul();
    setActionNotice(QStringLiteral("Packed %1 safe surplus item(s) into outbound haul").arg(m_haul.size()));
}

void Backend::addShoppingItem(const QString &ticker, double qty, const QString &source, int priority) {
    const QString t = ticker.trimmed().toUpper();
    if (t.isEmpty() || qty <= 0.0)
        return;
    const QString src = source.trimmed().isEmpty() ? QStringLiteral("MANUAL") : source.trimmed().toUpper();
    const int prio = std::clamp(priority, 0, 2);
    for (auto &s : m_shopping) {
        if (s.ticker == t) {
            s.qty += qty;
            if (prio < s.priority) {
                s.priority = prio;
                s.source = src;
            }
            m_store.saveShopping(m_shopping);
            recomputeHaul();
            setActionNotice(QStringLiteral("Added +%1 %2 to 06. TRIP shopping list (total %3)")
                                .arg(static_cast<int>(qCeil(qty)))
                                .arg(t)
                                .arg(static_cast<int>(qCeil(s.qty))));
            return;
        }
    }
    m_shopping.push_back({t, qty, src, prio});
    m_store.saveShopping(m_shopping);
    recomputeHaul();
    setActionNotice(QStringLiteral("Added %1 %2 to 06. TRIP shopping list")
                        .arg(static_cast<int>(qCeil(qty)))
                        .arg(t));
}

void Backend::adjustShoppingTicker(const QString &ticker, double delta, const QString &source, int priority) {
    const QString t = ticker.trimmed().toUpper();
    if (t.isEmpty() || qFuzzyIsNull(delta))
        return;
    if (delta > 0.0) {
        addShoppingItem(t, delta, source, priority);
        return;
    }
    for (int i = 0; i < m_shopping.size(); ++i) {
        if (m_shopping[i].ticker == t) {
            const double removed = std::min(m_shopping[i].qty, -delta);
            const double nextQty = m_shopping[i].qty + delta;
            if (nextQty <= 0.0) {
                m_shopping.removeAt(i);
                m_store.saveShopping(m_shopping);
                recomputeHaul();
                setActionNotice(QStringLiteral("Removed %1 from 06. TRIP shopping list").arg(t));
            } else {
                m_shopping[i].qty = nextQty;
                m_store.saveShopping(m_shopping);
                recomputeHaul();
                setActionNotice(QStringLiteral("Removed %1 %2 from 06. TRIP shopping list (remaining %3)")
                                    .arg(static_cast<int>(qCeil(removed)))
                                    .arg(t)
                                    .arg(static_cast<int>(qCeil(nextQty))));
            }
            return;
        }
    }
}

double Backend::shoppingQtyForTicker(const QString &ticker) const {
    const QString t = ticker.trimmed().toUpper();
    for (const auto &s : m_shopping) {
        if (s.ticker == t)
            return s.qty;
    }
    return 0.0;
}

QVariantMap Backend::materialQuickInfo(const QString &ticker) const {
    const QString t = ticker.trimmed().toUpper();
    QVariantMap out;
    out.insert(QStringLiteral("ticker"), t);
    out.insert(QStringLiteral("inShopping"), shoppingQtyForTicker(t));
    out.insert(QStringLiteral("exchange"), m_settings.exchange);
    out.insert(QStringLiteral("currency"), currencyCode());
    if (m_gameData.materialsByTicker.contains(t)) {
        const auto &m = m_gameData.materialsByTicker.value(t);
        out.insert(QStringLiteral("name"), m.name.isEmpty() ? t : m.name);
        out.insert(QStringLiteral("category"), m.category);
        out.insert(QStringLiteral("weight"), m.weight);
        out.insert(QStringLiteral("volume"), m.volume);
    } else {
        out.insert(QStringLiteral("name"), t);
        out.insert(QStringLiteral("category"), QString());
        out.insert(QStringLiteral("weight"), 0.0);
        out.insert(QStringLiteral("volume"), 0.0);
    }
    const double ask = m_gameData.priceFor(t, m_settings.exchange, QStringLiteral("Ask"));
    out.insert(QStringLiteral("ask"), ask);
    return out;
}

void Backend::requestShopPicker(const QString &ticker, double suggestedQty, const QString &source, int priority) {
    const QString t = ticker.trimmed().toUpper();
    if (t.isEmpty())
        return;
    emit shopPickerRequested(t, suggestedQty, source, priority);
}

void Backend::setShoppingItemQty(int index, double qty) {
    if (index < 0 || index >= m_shopping.size())
        return;
    if (qty <= 0.0)
        m_shopping.removeAt(index);
    else
        m_shopping[index].qty = qty;
    m_store.saveShopping(m_shopping);
    recomputeHaul();
}

void Backend::adjustShoppingItemQty(int index, double delta) {
    if (index < 0 || index >= m_shopping.size())
        return;
    setShoppingItemQty(index, m_shopping[index].qty + delta);
}

void Backend::removeShoppingItem(int index) {
    if (index < 0 || index >= m_shopping.size())
        return;
    m_shopping.removeAt(index);
    m_store.saveShopping(m_shopping);
    recomputeHaul();
}

void Backend::clearShoppingList() {
    m_shopping.clear();
    m_store.saveShopping(m_shopping);
    recomputeHaul();
    setActionNotice(QStringLiteral("Cleared shopping list"));
}

void Backend::addBurnRestockToShopping() {
    int added = 0;
    for (const QVariant &v : m_burnList) {
        const auto m = v.toMap();
        const int buy = m.value(QStringLiteral("buy14d")).toInt();
        if (buy <= 0)
            continue;
        const QString t = m.value(QStringLiteral("ticker")).toString();
        const QString status = m.value(QStringLiteral("status")).toString();
        const int prio = (status == QStringLiteral("SHORT Q!") || status == QStringLiteral("RESTOCK!")) ? 0 : 1;
        // Replace existing BURN quantity if already present so repeated clicks stay idempotent
        bool found = false;
        for (auto &s : m_shopping) {
            if (s.ticker == t) {
                s.qty = std::max(s.qty, static_cast<double>(buy));
                s.priority = std::min(s.priority, prio);
                if (s.source == QStringLiteral("MANUAL")) s.source = QStringLiteral("BURN");
                found = true;
                break;
            }
        }
        if (!found)
            m_shopping.push_back({t, static_cast<double>(buy), QStringLiteral("BURN"), prio});
        added++;
    }
    m_store.saveShopping(m_shopping);
    recomputeHaul();
    setActionNotice(added > 0
                        ? QStringLiteral("Added %1 burn restock item(s) to 06. TRIP shopping list").arg(added)
                        : QStringLiteral("All burn & production inputs are already stocked"));
}

void Backend::addPlanBuildToShopping() {
    const QVariantList list = m_activeSimMap.value(QStringLiteral("shoppingList")).toList();
    int added = 0;
    for (const QVariant &v : list) {
        const auto m = v.toMap();
        const int buy = m.value(QStringLiteral("toBuy")).toInt();
        if (buy <= 0)
            continue;
        const QString t = m.value(QStringLiteral("ticker")).toString();
        bool found = false;
        for (auto &s : m_shopping) {
            if (s.ticker == t) {
                s.qty = std::max(s.qty, static_cast<double>(buy));
                found = true;
                break;
            }
        }
        if (!found)
            m_shopping.push_back({t, static_cast<double>(buy), QStringLiteral("BUILD"), 2});
        added++;
    }
    m_store.saveShopping(m_shopping);
    recomputeHaul();
    setActionNotice(added > 0
                        ? QStringLiteral("Added %1 build prefab item(s) from active plan to 06. TRIP").arg(added)
                        : QStringLiteral("Active plan construction materials are already in stock"));
}

void Backend::addBaseFuelToShopping(int targetFf, int targetSf) {
    double baseFf = 0.0;
    double baseSf = 0.0;
    for (const auto &st : m_company.storages) {
        if (st.type == QStringLiteral("STORE")) {
            for (const auto &it : st.items) {
                if (it.ticker == QStringLiteral("FF")) baseFf += it.amount;
                else if (it.ticker == QStringLiteral("SF")) baseSf += it.amount;
            }
        }
    }
    const int needFf = std::max(0, targetFf - static_cast<int>(std::floor(baseFf)));
    const int needSf = std::max(0, targetSf - static_cast<int>(std::floor(baseSf)));
    int added = 0;
    auto upsert = [&](const QString &t, int need) {
        if (need <= 0) return;
        for (auto &s : m_shopping) {
            if (s.ticker == t) {
                s.qty = std::max(s.qty, static_cast<double>(need));
                s.priority = 0;
                s.source = QStringLiteral("FUEL");
                added++;
                return;
            }
        }
        m_shopping.push_back({t, static_cast<double>(need), QStringLiteral("FUEL"), 0});
        added++;
    };
    upsert(QStringLiteral("FF"), needFf);
    upsert(QStringLiteral("SF"), needSf);
    m_store.saveShopping(m_shopping);
    recomputeHaul();
    setActionNotice(added > 0
                        ? QStringLiteral("Added base fuel top-up (%1 FF, %2 SF) to 06. TRIP").arg(needFf).arg(needSf)
                        : QStringLiteral("Base fuel reserve already meets %1 FF / %2 SF target").arg(targetFf).arg(targetSf));
}

void Backend::addRepairsToShopping(double thresholdPct) {
    QHash<QString, double> baseStock;
    for (const auto &st : m_company.storages) {
        if (st.type == QStringLiteral("STORE")) {
            for (const auto &it : st.items)
                baseStock[it.ticker] += it.amount;
        }
    }

    QHash<QString, double> bldNeed;
    QHash<QString, double> shipNeed;
    int dueAssets = 0;

    for (const auto &site : m_company.sites) {
        for (const auto &b : site.buildings) {
            if (b.condition * 100.0 <= thresholdPct) {
                dueAssets++;
                for (const auto &rm : b.repairMaterials)
                    bldNeed[rm.ticker] += rm.amount;
            }
        }
    }
    for (const auto &sh : m_company.ships) {
        if (sh.condition * 100.0 <= thresholdPct) {
            dueAssets++;
            for (const auto &rm : sh.repairMaterials)
                shipNeed[rm.ticker] += rm.amount;
        }
    }

    if (dueAssets == 0) {
        const double low = m_repairSummary.value(QStringLiteral("lowestCondPct"), 100.0).toDouble();
        const int days = static_cast<int>(std::round(m_repairSummary.value(QStringLiteral("nextDueDays"), 0.0).toDouble()));
        setActionNotice(QStringLiteral("No repairs due (≤%1%) — lowest asset %2%, next due in ~%3 d")
                            .arg(static_cast<int>(thresholdPct))
                            .arg(low, 0, 'f', 1)
                            .arg(days));
        return;
    }

    QHash<QString, int> toBuy;
    for (auto it = bldNeed.cbegin(); it != bldNeed.cend(); ++it) {
        const int missing = std::max(0, static_cast<int>(qCeil(it.value() - baseStock.value(it.key(), 0.0))));
        if (missing > 0)
            toBuy[it.key()] += missing;
    }
    for (auto it = shipNeed.cbegin(); it != shipNeed.cend(); ++it) {
        const int need = static_cast<int>(qCeil(it.value()));
        if (need > 0)
            toBuy[it.key()] += need;
    }

    int added = 0;
    for (auto it = toBuy.cbegin(); it != toBuy.cend(); ++it) {
        bool found = false;
        for (auto &s : m_shopping) {
            if (s.ticker == it.key()) {
                s.qty = std::max(s.qty, static_cast<double>(it.value()));
                s.priority = std::min(s.priority, 1);
                found = true;
                break;
            }
        }
        if (!found)
            m_shopping.push_back({it.key(), static_cast<double>(it.value()), QStringLiteral("REPAIR"), 1});
        added++;
    }
    m_store.saveShopping(m_shopping);
    recomputeHaul();
    setActionNotice(added > 0
                        ? QStringLiteral("Added %1 repair material(s) for %2 due asset(s) to 06. TRIP").arg(added).arg(dueAssets)
                        : QStringLiteral("All repair materials for %1 due asset(s) are already in Base Store").arg(dueAssets));
}

void Backend::addRepairRowToShopping(int index) {
    if (index < 0 || index >= m_repairList.size())
        return;
    const auto row = m_repairList.at(index).toMap();
    const QVariantList mats = row.value(QStringLiteral("materials")).toList();
    int added = 0;
    for (const QVariant &v : mats) {
        const auto m = v.toMap();
        const QString t = m.value(QStringLiteral("ticker")).toString();
        const int amt = m.value(QStringLiteral("amount")).toInt();
        if (t.isEmpty() || amt <= 0)
            continue;
        bool found = false;
        for (auto &s : m_shopping) {
            if (s.ticker == t) {
                s.qty += amt;
                s.priority = std::min(s.priority, 1);
                found = true;
                break;
            }
        }
        if (!found)
            m_shopping.push_back({t, static_cast<double>(amt), QStringLiteral("REPAIR"), 1});
        added++;
    }
    if (added > 0) {
        m_store.saveShopping(m_shopping);
        recomputeHaul();
        setActionNotice(QStringLiteral("Added %1 repair mat(s) for %2 to 06. TRIP")
                            .arg(added)
                            .arg(row.value(QStringLiteral("asset")).toString()));
    } else {
        setActionNotice(QStringLiteral("%1 has no repair materials needed right now")
                            .arg(row.value(QStringLiteral("asset")).toString()));
    }
}

void Backend::fitShoppingToBudgetAndHold() {
    if (m_shopping.isEmpty())
        return;

    const double startCash = m_kpis.value(QStringLiteral("spendableAic")).toDouble();
    const double sellRev = m_haulSummary.value(QStringLiteral("totalValue")).toDouble();
    double remCash = std::max(0.0, startCash + sellRev);
    double remW = m_settings.shipWeightCap;
    double remV = m_settings.shipVolumeCap;

    // Sort by priority (0=FUEL/URGENT, 1=BURN, 2=BUILD/MANUAL) so essentials are always funded first
    QVector<int> order(m_shopping.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return m_shopping[a].priority < m_shopping[b].priority;
    });

    int trimmedCount = 0;
    QVector<ShoppingItem> fitted;
    for (int idx : order) {
        auto s = m_shopping[idx];
        const double unitPrice = m_gameData.priceFor(s.ticker, m_settings.exchange, m_settings.buyMode);
        const auto mIt = m_gameData.materialsByTicker.constFind(s.ticker);
        const double unitW = mIt != m_gameData.materialsByTicker.constEnd() ? mIt->weight : 0.0;
        const double unitV = mIt != m_gameData.materialsByTicker.constEnd() ? mIt->volume : 0.0;
        const int want = static_cast<int>(std::floor(s.qty));
        const int byCash = unitPrice > 0.0 ? std::max(0, static_cast<int>(std::floor(remCash / unitPrice))) : want;
        const int byW = unitW > 0.0 ? std::max(0, static_cast<int>(std::floor(remW / unitW))) : want;
        const int byV = unitV > 0.0 ? std::max(0, static_cast<int>(std::floor(remV / unitV))) : want;
        const int take = std::min({want, byCash, byW, byV});
        if (take < want)
            trimmedCount++;
        if (take > 0) {
            s.qty = take;
            fitted.push_back(s);
            remCash = std::max(0.0, remCash - take * unitPrice);
            remW = std::max(0.0, remW - take * unitW);
            remV = std::max(0.0, remV - take * unitV);
        }
    }

    m_shopping = fitted;
    m_store.saveShopping(m_shopping);
    recomputeHaul();
    setActionNotice(trimmedCount > 0
                        ? QStringLiteral("Fitted shopping list to budget & hold (%1 item(s) scaled by priority)").arg(trimmedCount)
                        : QStringLiteral("Shopping list already fits within budget & ship hold"));
}

void Backend::createPlan(const QString &name, const QString &planetId) {
    BasePlan p;
    p.id = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    p.name = name.trimmed().isEmpty() ? QStringLiteral("New Plan (%1)").arg(planetId) : name.trimmed();
    p.planetId = planetId.trimmed().isEmpty() ? m_settings.homePlanet : planetId.trimmed();
    p.activeInEmpire = false;
    p.areaLimit = 500;
    p.cogcProgram = QStringLiteral("AUTO");
    p.buildings[QStringLiteral("HB1")] = 1;
    m_plans.push_back(p);
    m_selectedPlanIndex = m_plans.size() - 1;
    m_store.savePlans(m_plans);
    if (!m_gameData.planetsById.contains(p.planetId))
        m_fio.fetchPlanet(p.planetId);
    recomputeAll();
}

void Backend::renameSelectedPlan(const QString &name) {
    if (m_plans.isEmpty())
        return;
    const QString cleaned = name.trimmed();
    if (cleaned.isEmpty())
        return;
    m_plans[m_selectedPlanIndex].name = cleaned;
    m_store.savePlans(m_plans);
    recomputeAll();
    setActionNotice(QStringLiteral("Renamed plan to '%1'").arg(cleaned));
}

void Backend::setShipAlias(const QString &registration, const QString &alias) {
    const QString reg = registration.trimmed().toUpper();
    if (reg.isEmpty())
        return;
    const QString cleaned = alias.trimmed();
    if (cleaned.isEmpty()) {
        m_settings.shipAliases.remove(reg);
        setActionNotice(QStringLiteral("Cleared local name for %1").arg(reg));
    } else {
        m_settings.shipAliases[reg] = cleaned;
        setActionNotice(QStringLiteral("Renamed %1 to '%2'").arg(reg, cleaned));
    }
    m_store.saveSettings(m_settings);
    recomputeDashboard();
    emit dataChanged();
}

void Backend::cloneSelectedPlan() {
    if (m_plans.isEmpty())
        return;
    BasePlan copy = m_plans[m_selectedPlanIndex];
    copy.id = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    copy.name += QStringLiteral(" (Copy)");
    copy.activeInEmpire = false;
    copy.syncLiveRecipes = false;
    m_plans.push_back(copy);
    m_selectedPlanIndex = m_plans.size() - 1;
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::importLiveBaseAsPlan(const QString &planetId) {
    const QString targetPid = planetId.isEmpty() ? m_settings.homePlanet : planetId;
    const auto live = liveBuildingsForPlanet(targetPid);
    if (live.isEmpty())
        return;
    BasePlan p;
    p.id = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    p.name = QStringLiteral("%1 - Live Import").arg(resolvePlanet(targetPid).name);
    p.planetId = targetPid;
    p.activeInEmpire = false;
    p.syncLiveRecipes = true;
    for (auto it = live.cbegin(); it != live.cend(); ++it) {
        if (it.key() != QStringLiteral("CM") && it.value() > 0)
            p.buildings[it.key()] = it.value();
    }
    p.recipes = liveRecipesForPlanet(targetPid);
    m_plans.push_back(p);
    m_selectedPlanIndex = m_plans.size() - 1;
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::importAllLiveBases() {
    if (m_company.sites.isEmpty())
        return;
    // Auto-detect exchange from balances if present
    if (!m_company.balances.isEmpty()) {
        const QString det = AdvisorEngine::detectExchangeFromBalances(m_company.balances, m_settings.exchange);
        if (det != m_settings.exchange) {
            m_settings.exchange = det;
            emit settingsChanged();
        }
    }
    if (!m_company.companyCode.isEmpty())
        m_settings.companyCode = m_company.companyCode;
    if (!m_company.sites.isEmpty())
        m_settings.homePlanet = m_company.sites.first().planetId;
    m_store.saveSettings(m_settings);
    emit settingsChanged();

    for (const auto &site : m_company.sites) {
        bool exists = false;
        for (const auto &p : m_plans) {
            if (p.planetId.compare(site.planetId, Qt::CaseInsensitive) == 0 && p.activeInEmpire) {
                exists = true;
                break;
            }
        }
        if (exists)
            continue;
        BasePlan p;
        p.id = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
        p.name = QStringLiteral("%1 - Live").arg(site.planetName);
        p.planetId = site.planetId;
        p.activeInEmpire = true;
        p.syncLiveRecipes = true;
        for (auto it = site.buildingCounts.cbegin(); it != site.buildingCounts.cend(); ++it) {
            if (it.key() != QStringLiteral("CM") && it.value() > 0)
                p.buildings[it.key()] = it.value();
        }
        p.recipes = liveRecipesForPlanet(site.planetId);
        m_plans.push_back(p);
        if (!m_gameData.planetsById.contains(p.planetId))
            m_fio.fetchPlanet(p.planetId);
    }
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::deleteSelectedPlan() {
    if (m_plans.size() <= 1)
        return;
    m_plans.removeAt(m_selectedPlanIndex);
    m_selectedPlanIndex = std::clamp(m_selectedPlanIndex, 0, static_cast<int>(m_plans.size()) - 1);
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::setPlanMeta(const QString &name, const QString &planetId, int areaLimit,
                          bool activeInEmpire, const QString &cogcProgram, double corpBonusPct,
                          const QString &notes) {
    if (m_plans.isEmpty())
        return;
    auto &p = m_plans[m_selectedPlanIndex];
    if (!name.trimmed().isEmpty())
        p.name = name.trimmed();
    const QString pid = planetId.trimmed();
    if (!pid.isEmpty() && pid != p.planetId) {
        p.planetId = pid;
        if (!m_gameData.planetsById.contains(pid))
            m_fio.fetchPlanet(pid);
    }
    p.areaLimit = std::max(50, areaLimit);
    p.activeInEmpire = activeInEmpire;
    p.cogcProgram = cogcProgram;
    p.corpBonusPct = corpBonusPct;
    p.notes = notes;
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::setPlanBuildingCount(const QString &ticker, int count) {
    if (m_plans.isEmpty() || ticker.isEmpty())
        return;
    auto &p = m_plans[m_selectedPlanIndex];
    if (count <= 0)
        p.buildings.remove(ticker);
    else
        p.buildings[ticker] = count;
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::adjustPlanBuildingCount(const QString &ticker, int delta) {
    if (m_plans.isEmpty() || ticker.isEmpty())
        return;
    const int cur = m_plans[m_selectedPlanIndex].buildings.value(ticker, 0);
    setPlanBuildingCount(ticker, std::max(0, cur + delta));
}

void Backend::setPlanExpert(const QString &expertise, int level) {
    if (m_plans.isEmpty() || expertise.isEmpty())
        return;
    m_plans[m_selectedPlanIndex].experts[expertise] = std::clamp(level, 0, 5);
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::setPlanLuxury(int tier, int slot, bool enabled) {
    if (m_plans.isEmpty() || tier < 0 || tier >= WorkforceCount || slot < 0 || slot > 1)
        return;
    m_plans[m_selectedPlanIndex].luxuries[tier][slot] = enabled;
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::addPlanRecipe(const QString &buildingTicker, const QString &recipeId, double share) {
    if (m_plans.isEmpty() || buildingTicker.isEmpty() || recipeId.isEmpty())
        return;
    auto &plan = m_plans[m_selectedPlanIndex];
    if (plan.syncLiveRecipes) {
        plan.syncLiveRecipes = false;
        setActionNotice(QStringLiteral("Manual recipe edit — Auto-sync paused for '%1'").arg(plan.name));
    }
    plan.recipes.push_back({buildingTicker, recipeId, std::max(0.1, share)});
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::removePlanRecipe(int index) {
    if (m_plans.isEmpty())
        return;
    auto &plan = m_plans[m_selectedPlanIndex];
    auto &recs = plan.recipes;
    if (index < 0 || index >= recs.size())
        return;
    if (plan.syncLiveRecipes) {
        plan.syncLiveRecipes = false;
        setActionNotice(QStringLiteral("Manual recipe edit — Auto-sync paused for '%1'").arg(plan.name));
    }
    recs.removeAt(index);
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::updatePlanRecipeShare(int index, double share) {
    if (m_plans.isEmpty())
        return;
    auto &plan = m_plans[m_selectedPlanIndex];
    auto &recs = plan.recipes;
    if (index < 0 || index >= recs.size())
        return;
    if (plan.syncLiveRecipes) {
        plan.syncLiveRecipes = false;
        setActionNotice(QStringLiteral("Manual recipe edit — Auto-sync paused for '%1'").arg(plan.name));
    }
    recs[index].share = std::max(0.1, share);
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::setPlanSyncLiveRecipes(bool enabled) {
    if (m_plans.isEmpty())
        return;
    auto &plan = m_plans[m_selectedPlanIndex];
    plan.syncLiveRecipes = enabled;
    if (enabled) {
        const auto live = liveRecipesForPlanet(plan.planetId);
        if (!live.isEmpty()) {
            plan.recipes = live;
            setActionNotice(QStringLiteral("Auto-sync ON: loaded %1 live recipe(s) for %2")
                                .arg(live.size())
                                .arg(plan.planetId));
        }
    }
    m_store.savePlans(m_plans);
    recomputeAll();
}

void Backend::syncActivePlanRecipesFromLive() {
    if (m_plans.isEmpty())
        return;
    auto &plan = m_plans[m_selectedPlanIndex];
    const auto live = liveRecipesForPlanet(plan.planetId);
    if (live.isEmpty()) {
        setActionNotice(QStringLiteral("No live FIO production orders found for %1").arg(plan.planetId));
        return;
    }
    plan.recipes = live;
    m_store.savePlans(m_plans);
    recomputeAll();
    setActionNotice(QStringLiteral("Synced %1 live recipe(s) from FIO /production for %2")
                        .arg(live.size())
                        .arg(plan.planetId));
}

QVector<RecipeAllocation> Backend::liveRecipesForPlanet(const QString &planetId) const {
    QVector<RecipeAllocation> out;
    if (planetId.isEmpty() || m_company.productionLines.isEmpty())
        return out;

    // Case-insensitive map from FIO building Name (e.g. "foodProcessor", "farm", "rig") -> BuildingInfo
    QHash<QString, const BuildingInfo *> bldByName;
    for (auto it = m_gameData.buildings.cbegin(); it != m_gameData.buildings.cend(); ++it) {
        bldByName[it.value().name.toLower()] = &it.value();
        bldByName[it.key().toLower()] = &it.value();
    }

    auto makeSig = [](const QVector<MaterialAmount> &ins, const QVector<MaterialAmount> &outs) {
        auto fmtList = [](QVector<MaterialAmount> list) {
            std::sort(list.begin(), list.end(), [](const MaterialAmount &a, const MaterialAmount &b) {
                return a.ticker < b.ticker;
            });
            QStringList parts;
            for (const auto &m : list)
                parts << QStringLiteral("%1:%2").arg(m.ticker).arg(static_cast<int>(std::llround(m.amount)));
            return parts.join(',');
        };
        return fmtList(ins) + QStringLiteral("=>") + fmtList(outs);
    };

    const PlanetInfo planet = resolvePlanet(planetId);

    for (const auto &pl : m_company.productionLines) {
        if (pl.planetId.compare(planetId, Qt::CaseInsensitive) != 0 || pl.orders.isEmpty())
            continue;
        const BuildingInfo *b = bldByName.value(pl.type.toLower(), nullptr);
        if (!b)
            continue;
        const QString bt = b->ticker;
        const auto avail = SimulationEngine::recipesForBuildingOnPlanet(*b, planet);
        if (avail.isEmpty())
            continue;

        // Index available recipes by exact input=>output signature
        QHash<QString, QString> sigToRecipeId;
        for (const auto &r : avail)
            sigToRecipeId[makeSig(r.inputs, r.outputs)] = r.id;

        double totalMs = 0.0;
        QHash<QString, double> msByRecipeId;
        for (const auto &ord : pl.orders) {
            const double w = ord.durationMs > 0.0 ? ord.durationMs : 1.0;
            QString matchedId = sigToRecipeId.value(makeSig(ord.inputs, ord.outputs));
            // Extraction lines (RIG/EXT/COL): match by single output ticker (amount varies by planet factor)
            if (matchedId.isEmpty() && ord.inputs.isEmpty() && ord.outputs.size() == 1) {
                const QString candId = QStringLiteral("%1:%2").arg(bt, ord.outputs.first().ticker);
                for (const auto &r : avail) {
                    if (r.id.compare(candId, Qt::CaseInsensitive) == 0) {
                        matchedId = r.id;
                        break;
                    }
                }
            }
            if (!matchedId.isEmpty()) {
                msByRecipeId[matchedId] += w;
                totalMs += w;
            }
        }

        if (totalMs <= 0.0)
            continue;
        const double cap = std::max(1, pl.capacity);
        for (auto it = msByRecipeId.cbegin(); it != msByRecipeId.cend(); ++it) {
            const double rawShare = (it.value() / totalMs) * cap;
            const double rounded = std::max(0.1, std::round(rawShare * 100.0) / 100.0);
            out.push_back({bt, it.key(), rounded});
        }
    }

    std::sort(out.begin(), out.end(), [](const RecipeAllocation &a, const RecipeAllocation &b) {
        if (a.buildingTicker != b.buildingTicker) return a.buildingTicker < b.buildingTicker;
        if (std::abs(a.share - b.share) > 0.001) return a.share > b.share;
        return a.recipeId < b.recipeId;
    });
    return out;
}

void Backend::applyLiveRecipesToSyncedPlans() {
    bool changed = false;
    for (auto &plan : m_plans) {
        if (!plan.syncLiveRecipes)
            continue;
        const auto live = liveRecipesForPlanet(plan.planetId);
        if (live.isEmpty())
            continue;
        bool same = (plan.recipes.size() == live.size());
        if (same) {
            for (int i = 0; i < live.size(); ++i) {
                if (plan.recipes[i].buildingTicker != live[i].buildingTicker
                    || plan.recipes[i].recipeId != live[i].recipeId
                    || std::abs(plan.recipes[i].share - live[i].share) > 0.01) {
                    same = false;
                    break;
                }
            }
        }
        if (!same) {
            plan.recipes = live;
            changed = true;
        }

        // Also auto-sync live active Experts inferred from FIO /production Efficiency & Condition
        const auto liveExperts = SimulationEngine::inferLiveExpertsForPlanet(
            plan.planetId, m_company, resolvePlanet(plan.planetId), m_gameData);
        for (auto eit = liveExperts.cbegin(); eit != liveExperts.cend(); ++eit) {
            if (plan.experts.value(eit.key(), 0) != eit.value()) {
                if (eit.value() <= 0)
                    plan.experts.remove(eit.key());
                else
                    plan.experts[eit.key()] = eit.value();
                changed = true;
            }
        }
    }
    if (changed)
        m_store.savePlans(m_plans);
}

QVariantList Backend::recipesForBuilding(const QString &buildingTicker) const {
    QVariantList out;
    if (!m_gameData.buildings.contains(buildingTicker) || m_plans.isEmpty())
        return out;
    const PlanetInfo planet = resolvePlanet(m_plans[m_selectedPlanIndex].planetId);
    const auto recs = SimulationEngine::recipesForBuildingOnPlanet(m_gameData.buildings.value(buildingTicker), planet);
    for (const auto &r : recs) {
        out.append(QVariantMap{
            {QStringLiteral("id"), r.id},
            {QStringLiteral("name"), r.name},
            {QStringLiteral("hours"), r.durationHours}
        });
    }
    return out;
}

void Backend::addGoal(const QString &phase, const QString &title, const QString &type,
                      double target, double current, bool autoLink, const QString &notes) {
    if (title.trimmed().isEmpty())
        return;
    GoalItem g;
    g.id = QStringLiteral("G%1").arg(m_goals.size() + 1);
    g.phase = phase.trimmed().isEmpty() ? QStringLiteral("Phase 1") : phase.trimmed();
    g.title = title.trimmed();
    g.type = type.isEmpty() ? QStringLiteral("Milestone") : type;
    g.target = target;
    g.current = current;
    g.autoLink = autoLink;
    g.status = QStringLiteral("In Progress");
    g.notes = notes.trimmed();
    m_goals.push_back(g);
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::updateGoal(int index, const QString &phase, const QString &title, const QString &type,
                         double target, double current, bool autoLink, const QString &status,
                         const QString &notes) {
    if (index < 0 || index >= m_goals.size() || title.trimmed().isEmpty())
        return;
    auto &g = m_goals[index];
    g.phase = phase.trimmed().isEmpty() ? g.phase : phase.trimmed();
    g.title = title.trimmed();
    g.type = type.isEmpty() ? g.type : type;
    g.target = target;
    g.current = current;
    g.autoLink = autoLink;
    if (!status.isEmpty())
        g.status = status;
    g.notes = notes.trimmed();
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::adjustGoalCurrent(int index, double delta) {
    if (index < 0 || index >= m_goals.size())
        return;
    auto &g = m_goals[index];
    if (g.autoLink)
        return;
    g.current = std::max(0.0, g.current + delta);
    if (g.target > 0.0 && g.current >= g.target)
        g.status = QStringLiteral("Done");
    else if (g.current > 0.0 && g.status == QStringLiteral("Not Started"))
        g.status = QStringLiteral("In Progress");
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::cycleGoalStatus(int index) {
    if (index < 0 || index >= m_goals.size())
        return;
    QString &s = m_goals[index].status;
    if (s == QStringLiteral("Not Started")) s = QStringLiteral("In Progress");
    else if (s == QStringLiteral("In Progress")) s = QStringLiteral("Done");
    else s = QStringLiteral("Not Started");
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::acknowledgeGoal(int index) {
    if (index < 0 || index >= m_goals.size())
        return;
    auto &g = m_goals[index];
    g.status = QStringLiteral("Done");
    g.archived = true;
    g.completedDate = QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));
    if (g.target > 0.0 && g.current < g.target)
        g.current = g.target;
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::restoreGoal(int index) {
    if (index < 0 || index >= m_goals.size())
        return;
    auto &g = m_goals[index];
    g.archived = false;
    g.completedDate.clear();
    g.status = QStringLiteral("In Progress");
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::deleteGoal(int index) {
    if (index < 0 || index >= m_goals.size())
        return;
    m_goals.removeAt(index);
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::clearActiveGoals() {
    QVector<GoalItem> kept;
    for (const auto &g : m_goals) {
        if (g.archived)
            kept.push_back(g);
    }
    m_goals = kept;
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::autoAssessGoals(bool replaceActive) {
    // Never remove green/completed goals (readyToAck) automatically — they stay until
    // the user explicitly clicks ✓ ACK (to archive) or × (to delete)!
    QSet<int> completedPendingAck;
    for (const auto &v : m_goalsList) {
        const auto m = v.toMap();
        if (!m.value(QStringLiteral("isContract")).toBool() && m.value(QStringLiteral("readyToAck")).toBool()) {
            const int idx = m.value(QStringLiteral("index"), -1).toInt();
            if (idx >= 0)
                completedPendingAck.insert(idx);
        }
    }

    if (replaceActive) {
        QVector<GoalItem> kept;
        for (int i = 0; i < m_goals.size(); ++i) {
            if (m_goals[i].archived || completedPendingAck.contains(i))
                kept.push_back(m_goals[i]);
        }
        m_goals = kept;
    }

    int activeCount = 0;
    int maxNum = 0;
    for (const auto &g : m_goals) {
        if (!g.archived) activeCount++;
        if (g.id.startsWith('G')) {
            bool ok = false;
            const int n = g.id.mid(1).toInt(&ok);
            if (ok) maxNum = std::max(maxNum, n);
        }
    }
    const int slotsAvailable = std::max(0, 10 - activeCount);
    if (slotsAvailable == 0) {
        m_store.saveGoals(m_goals);
        recomputeGoals();
        recomputeDashboard();
        emit dataChanged();
        return;
    }

    const auto generated = AdvisorEngine::suggestGoals(m_company, m_plans, m_gameData, m_settings, m_goals, slotsAvailable);
    int nextNum = std::max<int>(m_goals.size() + 1, maxNum + 1);
    for (const auto &s : generated) {
        GoalItem g;
        g.id = QStringLiteral("G%1").arg(nextNum++);
        g.phase = s.phase;
        g.title = s.title;
        g.type = s.type;
        g.target = s.target;
        g.current = s.current;
        g.autoLink = s.autoLink;
        g.status = s.severity == QStringLiteral("URGENT") ? QStringLiteral("In Progress") : QStringLiteral("Not Started");
        g.notes = s.rationale;
        g.checkKey = s.key;
        m_goals.push_back(g);
    }
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::acceptSuggestedGoal(int index) {
    if (index < 0 || index >= m_rawSuggestions.size())
        return;
    const auto s = m_rawSuggestions[index];
    GoalItem g;
    g.id = QStringLiteral("G%1").arg(m_goals.size() + 1);
    g.phase = s.phase;
    g.title = s.title;
    g.type = s.type;
    g.target = s.target;
    g.current = s.current;
    g.autoLink = s.autoLink;
    g.status = s.severity == QStringLiteral("URGENT") ? QStringLiteral("In Progress") : QStringLiteral("Not Started");
    g.notes = s.rationale;
    g.checkKey = s.key;
    m_goals.push_back(g);
    m_store.saveGoals(m_goals);
    recomputeGoals();
    recomputeDashboard();
    emit dataChanged();
}

void Backend::acceptAllSuggestedGoals() {
    autoAssessGoals(false);
}

void Backend::logTodaySnapshot(const QString &notes) {
    DailyMetric m;
    m.date = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm"));
    m.spendableAic = m_kpis.value(QStringLiteral("spendableAic")).toDouble();
    m.liquidationValue = m_kpis.value(QStringLiteral("liquidationValue")).toDouble();
    m.dailyCashflow = m_kpis.value(QStringLiteral("dailyCashflow")).toDouble();
    m.areaUsed = m_empireSummary.value(QStringLiteral("totalArea")).toInt();
    // Pioneers from active sim if present
    const QVariantList wf = m_activeSimMap.value(QStringLiteral("workforce")).toList();
    for (const QVariant &v : wf) {
        const auto map = v.toMap();
        if (map.value(QStringLiteral("tier")).toInt() == Pioneer) {
            m.pioneers = map.value(QStringLiteral("required")).toInt();
            m.satisfactionPct = map.value(QStringLiteral("satisfactionPct")).toDouble();
        }
    }
    m.activeCogc = m_activeSimMap.value(QStringLiteral("activeCogc")).toString();
    m.notes = notes.trimmed().isEmpty() ? QStringLiteral("Snapshot") : notes.trimmed();

    m_metrics.push_back(m);
    m_store.saveMetrics(m_metrics);
    recomputeMetrics();
}

void Backend::deleteMetric(int index) {
    if (index < 0 || index >= m_metrics.size())
        return;
    m_metrics.removeAt(index);
    m_store.saveMetrics(m_metrics);
    recomputeMetrics();
}

void Backend::searchPlanets(const QString &query, const QString &resourceTicker,
                            double minConcPct, bool fertileOnly, bool normalEnvOnly,
                            const QString &cogcFilter, int maxJumps) {
    m_lastPlanetFilter.query = query;
    m_lastPlanetFilter.exchange = m_settings.exchange;
    m_lastPlanetFilter.resourceTicker = resourceTicker;
    m_lastPlanetFilter.minConcentrationPct = minConcPct;
    m_lastPlanetFilter.fertileOnly = fertileOnly;
    m_lastPlanetFilter.normalEnvOnly = normalEnvOnly;
    m_lastPlanetFilter.cogcFilter = cogcFilter;
    m_lastPlanetFilter.maxJumps = maxJumps;

    const auto hits = m_galaxy.search(m_lastPlanetFilter);
    m_planetResults.clear();
    for (const auto &p : hits) {
        QStringList resSummary;
        QVariantList resItems;
        for (const auto &r : p.resources) {
            const QString rt = r.ticker.isEmpty() ? r.resourceType.left(3) : r.ticker;
            resSummary << QStringLiteral("%1 %2%").arg(rt).arg(r.factor * 100.0, 0, 'f', 1);
            resItems.append(QVariantMap{
                {QStringLiteral("ticker"), rt},
                {QStringLiteral("pct"), r.factor * 100.0},
                {QStringLiteral("type"), r.resourceType}
            });
        }
        QStringList envMats;
        for (const auto &em : SimulationEngine::environmentalCosts(p, 10))
            envMats << em.ticker;
        m_planetResults.append(QVariantMap{
            {QStringLiteral("naturalId"), p.naturalId},
            {QStringLiteral("name"), p.name},
            {QStringLiteral("jumps"), p.jumpsToExchange},
            {QStringLiteral("fertilityPct"), SimulationEngine::fertilityEfficiency(p.fertility) * 100.0},
            {QStringLiteral("fertile"), p.fertility > -1.0},
            {QStringLiteral("normalEnv"), GalaxyIndex::isNormalEnvironment(p)},
            {QStringLiteral("gravity"), p.gravity},
            {QStringLiteral("temperature"), p.temperature},
            {QStringLiteral("pressure"), p.pressure},
            {QStringLiteral("surface"), p.surface ? QStringLiteral("Rocky") : QStringLiteral("Gaseous")},
            {QStringLiteral("cogc"), prettyCogc(p.activeCogc)},
            {QStringLiteral("resources"), resSummary.join(QStringLiteral(" · "))},
            {QStringLiteral("resourceItems"), resItems},
            {QStringLiteral("envMats"), envMats.join(QStringLiteral(", "))}
        });
    }
    emit galaxyChanged();
}

void Backend::filterExplorer(const QString &query, const QString &buildingFilter,
                             const QString &tierFilter, bool hideIlliquid, double customEfficiencyPct) {
    m_explorerQuery = query;
    m_explorerBuildingFilter = buildingFilter;
    m_explorerTierFilter = tierFilter;
    m_explorerHideIlliquid = hideIlliquid;
    m_explorerEffPct = customEfficiencyPct;
    recomputeExplorer();
}

void Backend::requestInspect(const QString &kind, const QString &id) {
    if (kind.trimmed().isEmpty() || id.trimmed().isEmpty())
        return;
    emit inspectRequested(kind.trimmed().toUpper(), id.trimmed());
}

void Backend::requestInspectGoal(int goalIndex) {
    if (goalIndex < 0 || goalIndex >= m_goals.size())
        return;
    emit inspectRequested(QStringLiteral("GOAL"), QString::number(goalIndex));
}

void Backend::navigateTo(const QString &page, const QString &query) {
    if (page.trimmed().isEmpty())
        return;
    emit navigateRequested(page.trimmed().toUpper(), query.trimmed());
}

QVariantMap Backend::inspectGoal(int goalIndex) const {
    auto findInList = [&](const QVariantList &list) -> QVariantMap {
        for (const auto &v : list) {
            const auto m = v.toMap();
            if (m.value(QStringLiteral("index")).toInt() == goalIndex)
                return m;
        }
        return {};
    };
    QVariantMap row = findInList(m_goalsList);
    if (row.isEmpty())
        row = findInList(m_completedGoalsList);
    if (row.isEmpty() || goalIndex < 0 || goalIndex >= m_goals.size())
        return {};

    const auto &raw = m_goals[goalIndex];
    row[QStringLiteral("checkKey")] = raw.checkKey;
    row[QStringLiteral("currency")] = currencyCode();
    row[QStringLiteral("exchange")] = m_settings.exchange;

    QStringList details;
    const QString type = row.value(QStringLiteral("type")).toString();
    const double curVal = row.value(QStringLiteral("current")).toDouble();
    const double tgtVal = row.value(QStringLiteral("target")).toDouble();
    const double remain = std::max(0.0, tgtVal - curVal);

    if (type == QStringLiteral("AIC")) {
        details << QStringLiteral("Spendable Cash: %1 %2  ·  Target: %3 %2  ·  Remaining: %4 %2")
                       .arg(qRound(curVal)).arg(currencyCode()).arg(qRound(tgtVal)).arg(qRound(remain));
        details << QStringLiteral("Active Empire Net Cashflow: +%1 %2/day")
                       .arg(qRound(m_kpis.value(QStringLiteral("dailyCashflow")).toDouble())).arg(currencyCode());
    } else if (type == QStringLiteral("AIC/d")) {
        details << QStringLiteral("Current Daily Profit: %1 %2/day  ·  Target: %3 %2/day")
                       .arg(qRound(curVal)).arg(currencyCode()).arg(qRound(tgtVal));
    } else if (type == QStringLiteral("Area")) {
        details << QStringLiteral("Current Live Area: %1  ·  Target Area: %2  ·  Free to Add: %3 Area")
                       .arg(qRound(curVal)).arg(qRound(tgtVal)).arg(qRound(remain));
    } else if (type == QStringLiteral("Bases")) {
        details << QStringLiteral("Active Live Bases: %1  ·  Target: %2").arg(qRound(curVal)).arg(qRound(tgtVal));
    } else if (raw.checkKey.startsWith(QStringLiteral("expert:"))) {
        const QStringList parts = raw.checkKey.split(':');
        if (parts.size() >= 3) {
            const QString expName = parts[2];
            QString planetId = m_settings.homePlanet;
            for (const auto &p : m_plans) {
                if (p.id == parts[1]) {
                    planetId = p.planetId;
                    break;
                }
            }
            const auto liveExp = SimulationEngine::inferLiveExpertsForPlanet(
                planetId, m_company, resolvePlanet(planetId), m_gameData);
            details << QStringLiteral("Industry: %1  ·  Planet: %2  ·  Live Inferred Experts: %3 / 5")
                           .arg(expName, planetId).arg(liveExp.value(expName, 0));
        }
    } else if (raw.checkKey.startsWith(QStringLiteral("fuel:")) || raw.checkKey.startsWith(QStringLiteral("burn:"))) {
        details << QStringLiteral("Current Live Level: %1  ·  Target Threshold: %2")
                       .arg(curVal, 0, 'f', 1).arg(tgtVal, 0, 'f', 1);
    }

    if (!raw.checkKey.isEmpty()) {
        details << QStringLiteral("Tracking Mode: Automatic (updates & resolves live on FIO sync · Key: %1)").arg(raw.checkKey);
    } else if (raw.autoLink) {
        details << QStringLiteral("Tracking Mode: Auto-linked to live %1 telemetry").arg(type);
    } else {
        details << QStringLiteral("Tracking Mode: Manual custom milestone (use EDIT or ✓ ACK)");
    }

    row[QStringLiteral("detailLines")] = details;
    return row;
}

QVariantMap Backend::inspectContract(const QString &contractLocalId) const {
    const QString cid = contractLocalId.trimmed();
    if (cid.isEmpty())
        return {};
    const ContractInfo *found = nullptr;
    for (const auto &c : m_company.contracts) {
        if (c.contractLocalId == cid) {
            found = &c;
            break;
        }
    }
    if (!found)
        return {};

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    auto extractLocationQuery = [](const QString &addr) -> QString {
        const int lp = addr.lastIndexOf('(');
        const int rp = addr.lastIndexOf(')');
        if (lp >= 0 && rp > lp + 1)
            return addr.mid(lp + 1, rp - lp - 1).trimmed();
        return addr.trimmed();
    };
    auto formatDuration = [](qint64 ms) -> QString {
        if (ms <= 0) return QString();
        const qint64 hrs = ms / 3600000LL;
        if (hrs < 24) return QStringLiteral("%1h").arg(std::max<qint64>(1, hrs));
        const qint64 d = hrs / 24;
        const qint64 r = hrs % 24;
        return r > 0 ? QStringLiteral("%1d %2h").arg(d).arg(r) : QStringLiteral("%1d").arg(d);
    };

    const QString partnerDisplay = !found->partnerName.isEmpty() ? found->partnerName
                                 : (!found->partnerCode.isEmpty() ? found->partnerCode : QStringLiteral("Partner"));

    int fulfilled = 0;
    QVariantList condList;
    for (const auto &cond : found->conditions) {
        const bool isFulfilled = (cond.status == QStringLiteral("FULFILLED"));
        if (isFulfilled)
            fulfilled++;
        const bool isMine = (!found->party.isEmpty() && cond.party == found->party);
        const QString cur = cond.currency.isEmpty() ? currencyCode() : cond.currency;

        // Authentic in-game PrUn condition description matching APEX CONTD wording
        QString inGameDesc;
        if (cond.type == QStringLiteral("EXPLORATION")) {
            inGameDesc = cond.address.isEmpty()
                         ? QStringLiteral("Explore target planet")
                         : QStringLiteral("Explore %1").arg(cond.address);
        } else if (cond.type == QStringLiteral("COMEX_PURCHASE_PICKUP")) {
            inGameDesc = QStringLiteral("Pick up %1 × %2 (%3 / %1 picked up)")
                             .arg(cond.materialAmount).arg(cond.materialTicker).arg(cond.pickedUpAmount);
        } else if (cond.type == QStringLiteral("DELIVERY")) {
            inGameDesc = QStringLiteral("Deliver %1 × %2").arg(cond.materialAmount).arg(cond.materialTicker);
        } else if (cond.type == QStringLiteral("PROVISION")) {
            inGameDesc = QStringLiteral("Provide %1 × %2").arg(cond.materialAmount).arg(cond.materialTicker);
        } else if (cond.type == QStringLiteral("PROVISION_SHIPMENT")) {
            inGameDesc = QStringLiteral("Provide shipment (%1t / %2m³)")
                             .arg(cond.weight, 0, 'f', 1).arg(cond.volume, 0, 'f', 1);
        } else if (cond.type == QStringLiteral("PICKUP_SHIPMENT")) {
            inGameDesc = QStringLiteral("Pick up shipment (%1t / %2m³)")
                             .arg(cond.weight, 0, 'f', 1).arg(cond.volume, 0, 'f', 1);
        } else if (cond.type == QStringLiteral("DELIVERY_SHIPMENT")) {
            inGameDesc = cond.destination.isEmpty()
                         ? QStringLiteral("Deliver shipment to destination")
                         : QStringLiteral("Deliver shipment to %1").arg(cond.destination);
        } else if (cond.type == QStringLiteral("PAYMENT")) {
            inGameDesc = isMine
                         ? QStringLiteral("Pay %1 %2 to %3").arg(qRound(cond.amount)).arg(cur, partnerDisplay)
                         : QStringLiteral("Receive payment of %1 %2 from %3").arg(qRound(cond.amount)).arg(cur, partnerDisplay);
        } else if (cond.type == QStringLiteral("LOAN_INSTALLMENT")) {
            inGameDesc = QStringLiteral("Loan installment of %1 %2").arg(qRound(cond.amount)).arg(cur);
        } else if (cond.type == QStringLiteral("REPUTATION")) {
            inGameDesc = QStringLiteral("Receive reputation from %1").arg(partnerDisplay);
        } else if (cond.type == QStringLiteral("FULFILL_COUNTRY_CONTRACT")) {
            inGameDesc = QStringLiteral("Fulfill a faction contract");
        } else if (cond.type == QStringLiteral("BASE_CONSTRUCTION")) {
            inGameDesc = QStringLiteral("Construct a base");
        } else if (cond.type == QStringLiteral("BUILDING_CONSTRUCTION")) {
            inGameDesc = QStringLiteral("Construct a building");
        } else if (cond.type == QStringLiteral("PRODUCTION_RUN") || cond.type == QStringLiteral("PRODUCTION_ORDER_COMPLETED")) {
            inGameDesc = QStringLiteral("Complete a production order");
        } else if (cond.type == QStringLiteral("START_FLIGHT")) {
            inGameDesc = QStringLiteral("Start a ship flight");
        } else if (cond.type == QStringLiteral("FINISH_FLIGHT")) {
            inGameDesc = QStringLiteral("Finish a ship flight");
        } else if (cond.type == QStringLiteral("PLACE_ORDER")) {
            inGameDesc = QStringLiteral("Place a Commodity Exchange order");
        } else {
            QString nice = cond.type;
            nice.replace('_', ' ');
            inGameDesc = nice.isEmpty() ? QStringLiteral("Contract condition")
                                        : (nice.left(1) + nice.mid(1).toLower());
        }

        QStringList depParts;
        for (int depIdx : cond.dependencyIndices)
            depParts << QStringLiteral("#%1").arg(depIdx);

        QString dueStr = QStringLiteral("—");
        if (cond.deadlineMs > 0) {
            dueStr = QDateTime::fromMSecsSinceEpoch(cond.deadlineMs).toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        } else if (cond.deadlineDurationMs > 0) {
            const QString dur = formatDuration(cond.deadlineDurationMs);
            dueStr = depParts.isEmpty() ? QStringLiteral("Within %1").arg(dur)
                                        : QStringLiteral("Within %1 after %2").arg(dur, depParts.join(QStringLiteral(", ")));
        }

        // Determine helpful quick-page link for action conditions (e.g. flight/production/building)
        QString quickPage, quickLabel;
        if (cond.type == QStringLiteral("START_FLIGHT") || cond.type == QStringLiteral("FINISH_FLIGHT")
            || cond.type == QStringLiteral("PRODUCTION_RUN") || cond.type == QStringLiteral("PRODUCTION_ORDER_COMPLETED")) {
            quickPage = QStringLiteral("OPS");
            quickLabel = QStringLiteral("01. OPS ↗");
        } else if (cond.type == QStringLiteral("BASE_CONSTRUCTION") || cond.type == QStringLiteral("BUILDING_CONSTRUCTION")) {
            quickPage = QStringLiteral("PLAN");
            quickLabel = QStringLiteral("02. PLAN ↗");
        } else if (cond.type == QStringLiteral("PLACE_ORDER")) {
            quickPage = QStringLiteral("MARKET");
            quickLabel = QStringLiteral("05. MARKET ↗");
        }

        condList.append(QVariantMap{
            {QStringLiteral("index"), cond.conditionIndex},
            {QStringLiteral("type"), cond.type},
            {QStringLiteral("description"), inGameDesc},
            {QStringLiteral("dependencies"), depParts.isEmpty() ? QString() : QStringLiteral("Requires %1").arg(depParts.join(QStringLiteral(", ")))},
            {QStringLiteral("party"), cond.party},
            {QStringLiteral("isMine"), isMine},
            {QStringLiteral("status"), cond.status},
            {QStringLiteral("fulfilled"), isFulfilled},
            {QStringLiteral("materialTicker"), cond.materialTicker},
            {QStringLiteral("materialAmount"), cond.materialAmount},
            {QStringLiteral("pickedUpAmount"), cond.pickedUpAmount},
            {QStringLiteral("amount"), cond.amount},
            {QStringLiteral("currency"), cur},
            {QStringLiteral("address"), cond.address},
            {QStringLiteral("addressQuery"), extractLocationQuery(cond.address)},
            {QStringLiteral("destination"), cond.destination},
            {QStringLiteral("destinationQuery"), extractLocationQuery(cond.destination)},
            {QStringLiteral("weight"), cond.weight},
            {QStringLiteral("volume"), cond.volume},
            {QStringLiteral("deadlineText"), dueStr},
            {QStringLiteral("quickPage"), quickPage},
            {QStringLiteral("quickLabel"), quickLabel}
        });
    }

    const int total = found->conditions.size();
    const double pct = total > 0 ? (static_cast<double>(fulfilled) / total * 100.0) : 0.0;
    const bool overdue = (found->dueDateMs > 0 && found->dueDateMs <= nowMs);
    QString countdown = QStringLiteral("—");
    QString dueDateStr = QStringLiteral("No deadline");
    if (found->dueDateMs > 0) {
        dueDateStr = QDateTime::fromMSecsSinceEpoch(found->dueDateMs).toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        const qint64 diffMs = found->dueDateMs - nowMs;
        if (diffMs <= 0) {
            countdown = QStringLiteral("OVERDUE");
        } else {
            const qint64 hrs = diffMs / 3600000LL;
            countdown = hrs < 24 ? QStringLiteral("%1h left").arg(std::max<qint64>(1, hrs))
                                 : QStringLiteral("%1d %2h left").arg(hrs / 24).arg(hrs % 24);
        }
    }

    const QString partner = !found->partnerCode.isEmpty()
                            ? QStringLiteral("%1 (%2)").arg(found->partnerName.isEmpty() ? found->partnerCode : found->partnerName, found->partnerCode)
                            : (found->partnerName.isEmpty() ? QStringLiteral("Unknown Partner") : found->partnerName);

    const QString cleanPreamble = (found->preamble.trimmed().compare(QStringLiteral("preamble"), Qt::CaseInsensitive) == 0)
                                  ? QString() : found->preamble.trimmed();
    const bool isFulfilled = (found->status == QStringLiteral("FULFILLED"));
    const QString niceStatus = isFulfilled ? QStringLiteral("FULFILLED")
                             : (overdue ? QStringLiteral("OVERDUE")
                             : (found->status == QStringLiteral("CLOSED") ? QStringLiteral("ACTIVE (SIGNED)")
                              : (found->status == QStringLiteral("PARTIALLY_FULFILLED") ? QStringLiteral("PARTIALLY FULFILLED")
                                                                                        : found->status)));
    return QVariantMap{
        {QStringLiteral("contractLocalId"), found->contractLocalId},
        {QStringLiteral("name"), found->name.isEmpty() ? QStringLiteral("Contract #%1").arg(found->contractLocalId) : found->name},
        {QStringLiteral("preamble"), cleanPreamble},
        {QStringLiteral("party"), found->party},
        {QStringLiteral("status"), niceStatus},
        {QStringLiteral("fulfilled"), isFulfilled},
        {QStringLiteral("partner"), partner},
        {QStringLiteral("dueCountdown"), isFulfilled ? QStringLiteral("Fulfilled") : countdown},
        {QStringLiteral("dueDateStr"), dueDateStr},
        {QStringLiteral("overdue"), !isFulfilled && overdue},
        {QStringLiteral("fulfilledCount"), fulfilled},
        {QStringLiteral("totalCount"), total},
        {QStringLiteral("pct"), pct},
        {QStringLiteral("conditions"), condList}
    };
}

QVariantMap Backend::inspectMaterial(const QString &tickerRaw) const {
    const QString t = tickerRaw.trimmed().toUpper();
    if (t.isEmpty())
        return {};

    const MaterialInfo mat = m_gameData.materialsByTicker.value(t, MaterialInfo{t, {}, t, QStringLiteral("Commodity"), 0.0, 0.0});
    const PriceInfo pr = m_gameData.pricesByExchange.value(m_settings.exchange).value(t);
    const double spreadPct = (pr.ask > 0.0 && pr.bid > 0.0) ? ((pr.ask - pr.bid) / pr.ask * 100.0) : 0.0;

    // Holdings across all live storages
    double totalOwned = 0.0;
    QVariantList holdings;
    for (const auto &st : m_company.storages) {
        double qty = 0.0;
        for (const auto &it : st.items) {
            if (it.ticker == t)
                qty += it.amount;
        }
        if (qty > 0.0) {
            totalOwned += qty;
            QString loc = st.name.isEmpty() ? st.planetOrShip : st.name;
            if (st.type == QStringLiteral("STORE"))
                loc = QStringLiteral("Base Store (%1)").arg(loc);
            else if (st.type == QStringLiteral("WAREHOUSE_STORE"))
                loc = QStringLiteral("Warehouse (%1)").arg(loc);
            else if (st.type == QStringLiteral("SHIP_STORE"))
                loc = QStringLiteral("Ship (%1)").arg(loc);
            holdings.append(QVariantMap{
                {QStringLiteral("location"), loc},
                {QStringLiteral("type"), st.type},
                {QStringLiteral("qty"), qty},
                {QStringLiteral("value"), qty * m_gameData.priceFor(t, m_settings.exchange, m_settings.sellMode)}
            });
        }
    }

    // Matching burn / queue / safe-sell row
    QVariantMap burnInfo;
    for (const auto &v : m_burnList) {
        const auto m = v.toMap();
        if (m.value(QStringLiteral("ticker")).toString() == t) {
            burnInfo = m;
            break;
        }
    }

    // Recipes producing & consuming this material (cap nicely for readability)
    QVariantList producedBy;
    QVariantList consumedBy;
    auto packRecipe = [&](const BuildingInfo &b, const RecipeInfo &r) -> QVariantMap {
        QVariantList ins, outs;
        for (const auto &in : r.inputs)
            ins.append(QVariantMap{{QStringLiteral("ticker"), in.ticker}, {QStringLiteral("amount"), in.amount}});
        for (const auto &o : r.outputs)
            outs.append(QVariantMap{{QStringLiteral("ticker"), o.ticker}, {QStringLiteral("amount"), o.amount}});
        return QVariantMap{
            {QStringLiteral("building"), b.ticker},
            {QStringLiteral("recipe"), r.name},
            {QStringLiteral("hours"), r.durationHours},
            {QStringLiteral("inputs"), ins},
            {QStringLiteral("outputs"), outs}
        };
    };

    for (auto it = m_gameData.buildings.cbegin(); it != m_gameData.buildings.cend(); ++it) {
        const BuildingInfo &b = it.value();
        for (const auto &r : b.recipes) {
            bool prod = false, cons = false;
            for (const auto &o : r.outputs)
                if (o.ticker == t) prod = true;
            for (const auto &in : r.inputs)
                if (in.ticker == t) cons = true;
            if (prod && producedBy.size() < 12)
                producedBy.append(packRecipe(b, r));
            if (cons && consumedBy.size() < 16)
                consumedBy.append(packRecipe(b, r));
        }
    }

    return QVariantMap{
        {QStringLiteral("ticker"), t},
        {QStringLiteral("name"), mat.name.isEmpty() ? t : mat.name},
        {QStringLiteral("category"), mat.category.isEmpty() ? QStringLiteral("Commodity") : mat.category},
        {QStringLiteral("weight"), mat.weight},
        {QStringLiteral("volume"), mat.volume},
        {QStringLiteral("exchange"), m_settings.exchange},
        {QStringLiteral("currency"), currencyCode()},
        {QStringLiteral("ask"), pr.ask},
        {QStringLiteral("bid"), pr.bid},
        {QStringLiteral("avg"), pr.avg},
        {QStringLiteral("spreadPct"), spreadPct},
        {QStringLiteral("supply"), pr.supply},
        {QStringLiteral("demand"), pr.demand},
        {QStringLiteral("traded"), pr.traded},
        {QStringLiteral("totalOwned"), totalOwned},
        {QStringLiteral("holdings"), holdings},
        {QStringLiteral("hasBurn"), !burnInfo.isEmpty()},
        {QStringLiteral("burn"), burnInfo},
        {QStringLiteral("producedBy"), producedBy},
        {QStringLiteral("consumedBy"), consumedBy}
    };
}

QVariantMap Backend::inspectBuilding(const QString &tickerRaw) const {
    const QString t = tickerRaw.trimmed().toUpper();
    if (t.isEmpty() || !m_gameData.buildings.contains(t))
        return {};

    const BuildingInfo &b = m_gameData.buildings.value(t);
    const PlanetInfo homeP = resolvePlanet(m_settings.homePlanet);

    QStringList wfParts;
    for (int i = 0; i < WorkforceCount; ++i) {
        if (b.workforce[i] > 0)
            wfParts << QStringLiteral("%1 %2").arg(b.workforce[i]).arg(workforceShortCode(i));
    }

    QVariantList costList;
    double capEx = 0.0;
    for (const auto &c : b.costs) {
        const double unit = m_gameData.priceFor(c.ticker, m_settings.exchange, m_settings.buyMode);
        const double total = unit * c.amount;
        capEx += total;
        costList.append(QVariantMap{
            {QStringLiteral("ticker"), c.ticker},
            {QStringLiteral("amount"), c.amount},
            {QStringLiteral("unitPrice"), unit},
            {QStringLiteral("totalCost"), total}
        });
    }

    // Check live instances across company sites & repair tracker
    int liveCount = 0;
    double lowestCond = 100.0;
    int dueInDays = 999;
    QVariantList repairMats;
    for (const auto &site : m_company.sites)
        liveCount += site.buildingCounts.value(t, 0);
    for (const auto &rv : m_repairList) {
        const auto rm = rv.toMap();
        const QString asset = rm.value(QStringLiteral("asset")).toString();
        if (rm.value(QStringLiteral("kind")).toString() == QStringLiteral("BUILDING")
            && (asset == t || asset.startsWith(t + QStringLiteral(" ")))) {
            lowestCond = std::min(lowestCond, rm.value(QStringLiteral("conditionPct"), 100.0).toDouble());
            dueInDays = std::min(dueInDays, rm.value(QStringLiteral("estDaysTo80"), 999).toInt());
            if (repairMats.isEmpty())
                repairMats = rm.value(QStringLiteral("materials")).toList();
        }
    }

    // Available recipes (including planet-specific RIG/EXT/COL recipes on home planet)
    const auto recs = SimulationEngine::recipesForBuildingOnPlanet(b, homeP);
    QVariantList recList;
    for (const auto &r : recs) {
        QVariantList ins, outs;
        for (const auto &in : r.inputs)
            ins.append(QVariantMap{{QStringLiteral("ticker"), in.ticker}, {QStringLiteral("amount"), in.amount}});
        for (const auto &o : r.outputs)
            outs.append(QVariantMap{{QStringLiteral("ticker"), o.ticker}, {QStringLiteral("amount"), o.amount}});
        recList.append(QVariantMap{
            {QStringLiteral("recipe"), r.name},
            {QStringLiteral("hours"), r.durationHours},
            {QStringLiteral("inputs"), ins},
            {QStringLiteral("outputs"), outs}
        });
    }

    QString niceExp = b.expertise;
    niceExp.replace('_', ' ');

    return QVariantMap{
        {QStringLiteral("ticker"), b.ticker},
        {QStringLiteral("name"), b.name},
        {QStringLiteral("area"), b.areaCost},
        {QStringLiteral("expertise"), niceExp.isEmpty() ? QStringLiteral("Infrastructure") : niceExp},
        {QStringLiteral("workforce"), wfParts.isEmpty() ? QStringLiteral("None") : wfParts.join(QStringLiteral(" · "))},
        {QStringLiteral("capEx"), capEx},
        {QStringLiteral("repairPerDay"), capEx / 180.0},
        {QStringLiteral("currency"), currencyCode()},
        {QStringLiteral("exchange"), m_settings.exchange},
        {QStringLiteral("costs"), costList},
        {QStringLiteral("liveCount"), liveCount},
        {QStringLiteral("lowestCondPct"), lowestCond},
        {QStringLiteral("dueInDays"), dueInDays},
        {QStringLiteral("repairMats"), repairMats},
        {QStringLiteral("recipes"), recList}
    };
}

QVariantMap Backend::inspectShip(const QString &registrationRaw) const {
    const QString reg = registrationRaw.trimmed();
    if (reg.isEmpty())
        return {};

    QVariantMap fleetRow;
    for (const auto &v : m_fleetList) {
        const auto m = v.toMap();
        if (m.value(QStringLiteral("registration")).toString().compare(reg, Qt::CaseInsensitive) == 0) {
            fleetRow = m;
            break;
        }
    }
    const ShipInfo *shipPtr = nullptr;
    for (const auto &s : m_company.ships) {
        if (s.registration.compare(reg, Qt::CaseInsensitive) == 0) {
            shipPtr = &s;
            break;
        }
    }
    if (fleetRow.isEmpty() && !shipPtr)
        return {};

    QVariantMap repRow;
    for (const auto &v : m_repairList) {
        const auto m = v.toMap();
        if (m.value(QStringLiteral("kind")).toString() == QStringLiteral("SHIP")
            && m.value(QStringLiteral("asset")).toString().contains(reg, Qt::CaseInsensitive)) {
            repRow = m;
            break;
        }
    }

    // Live ship cargo hold items
    QVariantList cargo;
    double cargoWeight = 0.0, cargoVolume = 0.0, cargoValue = 0.0;
    for (const auto &st : m_company.storages) {
        if (st.type != QStringLiteral("SHIP_STORE"))
            continue;
        const bool match = (shipPtr && !shipPtr->shipId.isEmpty() && st.planetOrShip == shipPtr->shipId)
                           || st.name.compare(reg, Qt::CaseInsensitive) == 0
                           || st.planetOrShip.compare(reg, Qt::CaseInsensitive) == 0;
        if (!match)
            continue;
        for (const auto &it : st.items) {
            const MaterialInfo mat = m_gameData.materialsByTicker.value(it.ticker);
            cargoWeight += it.amount * mat.weight;
            cargoVolume += it.amount * mat.volume;
            const double val = it.amount * m_gameData.priceFor(it.ticker, m_settings.exchange, m_settings.sellMode);
            cargoValue += val;
            cargo.append(QVariantMap{
                {QStringLiteral("ticker"), it.ticker},
                {QStringLiteral("amount"), it.amount},
                {QStringLiteral("value"), val}
            });
        }
    }

    const QString regUpper = (shipPtr ? shipPtr->registration : reg).toUpper();
    return QVariantMap{
        {QStringLiteral("registration"), shipPtr ? shipPtr->registration : fleetRow.value(QStringLiteral("registration")).toString()},
        {QStringLiteral("name"), fleetRow.value(QStringLiteral("name"), shipPtr ? shipPtr->name : reg).toString()},
        {QStringLiteral("customAlias"), m_settings.shipAliases.value(regUpper)},
        {QStringLiteral("location"), fleetRow.value(QStringLiteral("location"), shipPtr ? shipPtr->location : QString()).toString()},
        {QStringLiteral("status"), fleetRow.value(QStringLiteral("inFlight")).toBool() ? QStringLiteral("IN FLIGHT") : fleetRow.value(QStringLiteral("status"), QStringLiteral("READY")).toString()},
        {QStringLiteral("eta"), fleetRow.value(QStringLiteral("inFlight")).toBool() ? fleetRow.value(QStringLiteral("location")).toString() : QStringLiteral("Docked")},
        {QStringLiteral("stlFuel"), shipPtr ? shipPtr->stlFuel : fleetRow.value(QStringLiteral("sf")).toDouble()},
        {QStringLiteral("ftlFuel"), shipPtr ? shipPtr->ftlFuel : fleetRow.value(QStringLiteral("ff")).toDouble()},
        {QStringLiteral("conditionPct"), repRow.value(QStringLiteral("conditionPct"), shipPtr ? shipPtr->condition * 100.0 : 100.0).toDouble()},
        {QStringLiteral("ageDays"), repRow.value(QStringLiteral("ageDays"), 0).toInt()},
        {QStringLiteral("dueInDays"), repRow.value(QStringLiteral("estDaysTo80"), 999).toInt()},
        {QStringLiteral("repairStatus"), repRow.value(QStringLiteral("status"), QStringLiteral("OK")).toString()},
        {QStringLiteral("repairMats"), repRow.value(QStringLiteral("materials")).toList()},
        {QStringLiteral("cargo"), cargo},
        {QStringLiteral("cargoWeight"), cargoWeight},
        {QStringLiteral("cargoVolume"), cargoVolume},
        {QStringLiteral("cargoValue"), cargoValue},
        {QStringLiteral("weightCap"), m_settings.shipWeightCap},
        {QStringLiteral("volumeCap"), m_settings.shipVolumeCap},
        {QStringLiteral("currency"), currencyCode()}
    };
}

QVariantMap Backend::inspectPlanet(const QString &planetIdRaw) const {
    const QString pid = planetIdRaw.trimmed();
    if (pid.isEmpty())
        return {};

    // Look up in cached planet results first (has BFS jumps computed) or resolvePlanet()
    PlanetInfo p = resolvePlanet(pid);
    int jumps = -1;
    for (const auto &v : m_planetResults) {
        const auto m = v.toMap();
        if (m.value(QStringLiteral("naturalId")).toString().compare(pid, Qt::CaseInsensitive) == 0) {
            jumps = m.value(QStringLiteral("jumps"), -1).toInt();
            break;
        }
    }
    if (jumps < 0 && m_galaxy.planetCount() > 0) {
        PlanetFilter f;
        f.query = pid;
        f.exchange = m_settings.exchange;
        f.maxResults = 5;
        const auto hits = m_galaxy.search(f);
        for (const auto &h : hits) {
            if (h.naturalId.compare(pid, Qt::CaseInsensitive) == 0) {
                p = h;
                jumps = h.jumpsToExchange;
                break;
            }
        }
    }

    QVariantList resItems;
    for (const auto &r : p.resources) {
        const QString rt = r.ticker.isEmpty() ? r.resourceType.left(3) : r.ticker;
        resItems.append(QVariantMap{
            {QStringLiteral("ticker"), rt},
            {QStringLiteral("type"), r.resourceType},
            {QStringLiteral("pct"), r.factor * 100.0}
        });
    }

    QVariantList envMats;
    for (const auto &em : SimulationEngine::environmentalCosts(p, 10)) {
        envMats.append(QVariantMap{
            {QStringLiteral("ticker"), em.ticker},
            {QStringLiteral("amount"), em.amount}
        });
    }

    bool hasLiveBase = false;
    int liveArea = 0;
    for (const auto &site : m_company.sites) {
        if (site.planetId.compare(p.naturalId, Qt::CaseInsensitive) == 0) {
            hasLiveBase = true;
            liveArea = 25;
            for (auto it = site.buildingCounts.cbegin(); it != site.buildingCounts.cend(); ++it) {
                if (m_gameData.buildings.contains(it.key()))
                    liveArea += m_gameData.buildings.value(it.key()).areaCost * it.value();
            }
            break;
        }
    }

    return QVariantMap{
        {QStringLiteral("naturalId"), p.naturalId},
        {QStringLiteral("name"), p.name.isEmpty() ? p.naturalId : p.name},
        {QStringLiteral("exchange"), m_settings.exchange},
        {QStringLiteral("jumps"), jumps},
        {QStringLiteral("surface"), p.surface ? QStringLiteral("Rocky") : QStringLiteral("Gaseous")},
        {QStringLiteral("fertile"), p.fertility > -1.0},
        {QStringLiteral("fertilityPct"), SimulationEngine::fertilityEfficiency(p.fertility) * 100.0},
        {QStringLiteral("normalEnv"), GalaxyIndex::isNormalEnvironment(p)},
        {QStringLiteral("gravity"), p.gravity},
        {QStringLiteral("temperature"), p.temperature},
        {QStringLiteral("pressure"), p.pressure},
        {QStringLiteral("cogc"), prettyCogc(p.activeCogc)},
        {QStringLiteral("envMats"), envMats},
        {QStringLiteral("resources"), resItems},
        {QStringLiteral("hasLiveBase"), hasLiveBase},
        {QStringLiteral("liveArea"), liveArea}
    };
}

// ---------------------------------------------------------------------------
// Multi-Leg Flight Planner & Interactive Galaxy Map
// ---------------------------------------------------------------------------

void Backend::recomputeFlights() {
    // Ship selector options: live FIO ships first, then built-in presets
    QVariantList shipOpts;
    for (const auto &sh : m_company.ships) {
        const QString alias = m_settings.shipAliases.value(sh.registration.toUpper());
        const QString disp = !alias.isEmpty() ? alias : (sh.name.isEmpty() ? sh.registration : sh.name);
        shipOpts.append(QVariantMap{
            {QStringLiteral("id"), sh.shipId},
            {QStringLiteral("label"), QStringLiteral("%1 (%2) · %3t/%4m³")
                                          .arg(disp, sh.registration)
                                          .arg(qRound(sh.weightCapacity))
                                          .arg(qRound(sh.volumeCapacity))},
            {QStringLiteral("isLive"), true},
            {QStringLiteral("location"), sh.inFlight && !sh.destination.isEmpty() ? sh.destination : sh.location},
            {QStringLiteral("sf"), sh.stlFuel},
            {QStringLiteral("sfCap"), sh.stlFuelCapacity},
            {QStringLiteral("ff"), sh.ftlFuel},
            {QStringLiteral("ffCap"), sh.ftlFuelCapacity}
        });
    }
    shipOpts.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("PRESET:STARTER")}, {QStringLiteral("label"), QStringLiteral("Preset: Starter (500t / 500m³)")}, {QStringLiteral("isLive"), false}});
    shipOpts.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("PRESET:WCB")}, {QStringLiteral("label"), QStringLiteral("Preset: WCB (1000t / 1000m³)")}, {QStringLiteral("isLive"), false}});
    shipOpts.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("PRESET:VCB")}, {QStringLiteral("label"), QStringLiteral("Preset: VCB (2000t / 1000m³)")}, {QStringLiteral("isLive"), false}});
    shipOpts.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("PRESET:LCB")}, {QStringLiteral("label"), QStringLiteral("Preset: LCB (3000t / 1000m³)")}, {QStringLiteral("isLive"), false}});
    shipOpts.append(QVariantMap{{QStringLiteral("id"), QStringLiteral("PRESET:CUSTOM")}, {QStringLiteral("label"), QStringLiteral("Preset: Custom Ship")}, {QStringLiteral("isLive"), false}});
    m_flightShipOptions = shipOpts;

    // Location autocomplete options (CX stations, owned bases/warehouses, planets)
    QStringList locs;
    QSet<QString> seenLoc;
    auto addLoc = [&](const QString &s) {
        if (!s.isEmpty() && !seenLoc.contains(s)) {
            seenLoc.insert(s);
            locs << s;
        }
    };
    for (const QString &cx : {QStringLiteral("AI1"), QStringLiteral("CI1"), QStringLiteral("NC1"),
                              QStringLiteral("IC1"), QStringLiteral("CI2"), QStringLiteral("NC2")}) {
        addLoc(cx);
    }
    for (const auto &site : m_company.sites) {
        if (!site.planetName.isEmpty() && site.planetName != site.planetId)
            addLoc(QStringLiteral("%1 (%2)").arg(site.planetName, site.planetId));
        else
            addLoc(site.planetId);
    }
    for (const auto &st : m_company.storages) {
        if (st.type == QStringLiteral("WAREHOUSE_STORE") && !st.name.isEmpty())
            addLoc(st.name);
    }
    // Include ALL planets (named planets first for instant autocomplete hits) and all star systems
    QVector<PlanetInfo> sortedPlanets = m_galaxy.planets();
    std::sort(sortedPlanets.begin(), sortedPlanets.end(), [](const PlanetInfo &a, const PlanetInfo &b) {
        const bool aNamed = !a.name.isEmpty() && a.name != a.naturalId;
        const bool bNamed = !b.name.isEmpty() && b.name != b.naturalId;
        if (aNamed != bNamed)
            return aNamed;
        return aNamed ? (a.name.compare(b.name, Qt::CaseInsensitive) < 0)
                      : (a.naturalId < b.naturalId);
    });
    for (const auto &p : sortedPlanets) {
        addLoc(p.name.isEmpty() || p.name == p.naturalId
                   ? p.naturalId
                   : QStringLiteral("%1 (%2)").arg(p.name, p.naturalId));
    }
    const auto &allSystems = m_galaxy.systemsById();
    for (auto it = allSystems.cbegin(); it != allSystems.cend(); ++it) {
        const auto &sys = it.value();
        addLoc(sys.name.isEmpty() || sys.name == sys.naturalId
                   ? sys.naturalId
                   : QStringLiteral("%1 (%2)").arg(sys.name, sys.naturalId));
    }
    m_flightLocationOptions = locs;

    // Active contracts with shipping/delivery conditions for 1-click import
    QVariantList contractOpts;
    for (const auto &c : m_company.contracts) {
        if (c.status == QStringLiteral("FULFILLED") || c.status == QStringLiteral("CANCELLED")
            || c.status == QStringLiteral("TERMINATED") || c.status == QStringLiteral("BREACHED"))
            continue;
        QStringList summary;
        bool hasLogistics = false;
        for (const auto &cond : c.conditions) {
            if (cond.status == QStringLiteral("FULFILLED"))
                continue;
            if (cond.type == QStringLiteral("PICKUP_SHIPMENT")) {
                hasLogistics = true;
                summary << QStringLiteral("Pickup %1t/%2m³ @ %3").arg(cond.weight, 0, 'f', 0).arg(cond.volume, 0, 'f', 0).arg(cond.address);
            } else if (cond.type == QStringLiteral("DELIVERY_SHIPMENT")) {
                hasLogistics = true;
                summary << QStringLiteral("Deliver @ %1").arg(cond.destination);
            } else if ((cond.type == QStringLiteral("DELIVERY") || cond.type == QStringLiteral("PROVISION"))
                       && !cond.materialTicker.isEmpty() && cond.materialAmount > 0) {
                hasLogistics = true;
                summary << QStringLiteral("Deliver %1 %2 @ %3").arg(cond.materialAmount).arg(cond.materialTicker, cond.destination.isEmpty() ? cond.address : cond.destination);
            }
        }
        if (hasLogistics) {
            contractOpts.append(QVariantMap{
                {QStringLiteral("id"), c.contractLocalId},
                {QStringLiteral("name"), c.name.isEmpty() ? c.contractLocalId : c.name},
                {QStringLiteral("partner"), c.partnerName.isEmpty() ? c.partnerCode : c.partnerName},
                {QStringLiteral("summary"), summary.join(QStringLiteral(" · "))}
            });
        }
    }
    m_activeContractsForFlight = contractOpts;

    // Saved flights list
    if (m_selectedFlightIndex >= m_flights.size())
        m_selectedFlightIndex = std::max(0, static_cast<int>(m_flights.size()) - 1);
    if (m_selectedFlightIndex < 0)
        m_selectedFlightIndex = 0;

    QVariantList fList;
    for (int i = 0; i < m_flights.size(); ++i) {
        const auto &fp = m_flights[i];
        fList.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("id"), fp.id},
            {QStringLiteral("name"), fp.name},
            {QStringLiteral("stopCount"), fp.stops.size()}
        });
    }
    m_flightsList = fList;

    FlightSimResult sim;
    if (!m_flights.isEmpty() && m_selectedFlightIndex < m_flights.size()) {
        const FlightPlan &fp = m_flights[m_selectedFlightIndex];
        sim = FlightEngine::simulate(fp, m_gameData, m_galaxy, m_company, m_settings, currencyCode());

        m_activeFlightMap = QVariantMap{
            {QStringLiteral("id"), fp.id},
            {QStringLiteral("name"), fp.name},
            {QStringLiteral("shipId"), fp.shipId},
            {QStringLiteral("shipPreset"), fp.shipPreset},
            {QStringLiteral("shipSelector"), fp.shipId.isEmpty() ? (QStringLiteral("PRESET:") + fp.shipPreset) : fp.shipId},
            {QStringLiteral("useLiveShipState"), fp.useLiveShipState},
            {QStringLiteral("customWeightCap"), fp.customWeightCap},
            {QStringLiteral("customVolumeCap"), fp.customVolumeCap},
            {QStringLiteral("customStlCap"), fp.customStlCap},
            {QStringLiteral("customFtlCap"), fp.customFtlCap},
            {QStringLiteral("startSf"), fp.startSf},
            {QStringLiteral("startFf"), fp.startFf}
        };

        QVariantList stopsVar;
        for (const auto &sr : sim.stops) {
            QVariantList actsVar;
            for (const auto &ar : sr.actions) {
                actsVar.append(QVariantMap{
                    {QStringLiteral("id"), ar.id},
                    {QStringLiteral("type"), FlightEngine::actionTypeToString(ar.type)},
                    {QStringLiteral("ticker"), ar.ticker},
                    {QStringLiteral("qty"), ar.qty},
                    {QStringLiteral("executedQty"), ar.executedQty},
                    {QStringLiteral("weight"), ar.weight},
                    {QStringLiteral("volume"), ar.volume},
                    {QStringLiteral("cashDelta"), ar.cashDelta},
                    {QStringLiteral("warning"), ar.warning},
                    {QStringLiteral("note"), ar.note}
                });
            }
            QVariantList cargoVar;
            for (const auto &cr : sr.cargoAfter) {
                cargoVar.append(QVariantMap{
                    {QStringLiteral("ticker"), cr.ticker},
                    {QStringLiteral("qty"), cr.qty},
                    {QStringLiteral("totalWeight"), cr.totalWeight},
                    {QStringLiteral("totalVolume"), cr.totalVolume},
                    {QStringLiteral("holdPct"), cr.holdPct}
                });
            }
            const RefuelNeeded rn = FlightEngine::computeRefuelNeeded(sim, sr.stopIndex);
            stopsVar.append(QVariantMap{
                {QStringLiteral("stopIndex"), sr.stopIndex},
                {QStringLiteral("id"), sr.id},
                {QStringLiteral("locationId"), sr.locationId},
                {QStringLiteral("label"), sr.label},
                {QStringLiteral("systemId"), sr.systemId},
                {QStringLiteral("systemNaturalId"), sr.systemNaturalId},
                {QStringLiteral("isStation"), sr.isStation},
                {QStringLiteral("exchangeCode"), sr.exchangeCode},
                {QStringLiteral("hasBaseStore"), sr.hasBaseStore},
                {QStringLiteral("sfBefore"), sr.sfBefore},
                {QStringLiteral("ffBefore"), sr.ffBefore},
                {QStringLiteral("sfAfter"), sr.sfAfter},
                {QStringLiteral("ffAfter"), sr.ffAfter},
                {QStringLiteral("cashBefore"), sr.cashBefore},
                {QStringLiteral("cashAfter"), sr.cashAfter},
                {QStringLiteral("weightAfter"), sr.weightAfter},
                {QStringLiteral("volumeAfter"), sr.volumeAfter},
                {QStringLiteral("holdPctAfter"), sr.holdPctAfter},
                {QStringLiteral("overweight"), sr.overweight},
                {QStringLiteral("overVolume"), sr.overVolume},
                {QStringLiteral("alerts"), sr.alerts},
                {QStringLiteral("stockWarnings"), sr.stockWarnings},
                {QStringLiteral("actions"), actsVar},
                {QStringLiteral("cargoAfter"), cargoVar},
                {QStringLiteral("refuelSfNeeded"), rn.sfNeeded},
                {QStringLiteral("refuelFfNeeded"), rn.ffNeeded},
                {QStringLiteral("refuelSfAddable"), rn.sfAddable},
                {QStringLiteral("refuelFfAddable"), rn.ffAddable},
                {QStringLiteral("refuelNeedsIntermediate"), rn.needsIntermediateRefuel}
            });
        }

        QVariantList legsVar;
        for (const auto &lr : sim.legs) {
            legsVar.append(QVariantMap{
                {QStringLiteral("legIndex"), lr.legIndex},
                {QStringLiteral("fromStopIndex"), lr.fromStopIndex},
                {QStringLiteral("toStopIndex"), lr.toStopIndex},
                {QStringLiteral("reachable"), lr.reachable},
                {QStringLiteral("sameSystem"), lr.sameSystem},
                {QStringLiteral("jumpCount"), lr.jumpCount},
                {QStringLiteral("totalParsecs"), lr.totalParsecs},
                {QStringLiteral("routeText"), lr.systemNaturalIds.join(QStringLiteral(" → "))},
                {QStringLiteral("autoSf"), lr.autoSf},
                {QStringLiteral("autoFf"), lr.autoFf},
                {QStringLiteral("sfBurn"), lr.sfBurn},
                {QStringLiteral("ffBurn"), lr.ffBurn},
                {QStringLiteral("sfOverridden"), lr.sfOverridden},
                {QStringLiteral("ffOverridden"), lr.ffOverridden},
                {QStringLiteral("sfBefore"), lr.sfBefore},
                {QStringLiteral("ffBefore"), lr.ffBefore},
                {QStringLiteral("sfAfter"), lr.sfAfter},
                {QStringLiteral("ffAfter"), lr.ffAfter},
                {QStringLiteral("weightCarried"), lr.weightCarried},
                {QStringLiteral("volumeCarried"), lr.volumeCarried},
                {QStringLiteral("holdPct"), lr.holdPct},
                {QStringLiteral("fuelCost"), lr.fuelCost},
                {QStringLiteral("status"), lr.status},
                {QStringLiteral("statusTone"), lr.statusTone},
                {QStringLiteral("alerts"), lr.alerts}
            });
        }

        m_activeFlightSimMap = QVariantMap{
            {QStringLiteral("shipLabel"), sim.ship.label},
            {QStringLiteral("isLiveShip"), sim.ship.isLiveShip},
            {QStringLiteral("weightCap"), sim.ship.weightCapacity},
            {QStringLiteral("volumeCap"), sim.ship.volumeCapacity},
            {QStringLiteral("stlCap"), sim.ship.stlFuelCapacity},
            {QStringLiteral("ftlCap"), sim.ship.ftlFuelCapacity},
            {QStringLiteral("startSf"), sim.ship.startSf},
            {QStringLiteral("startFf"), sim.ship.startFf},
            {QStringLiteral("status"), sim.status},
            {QStringLiteral("statusTone"), sim.statusTone},
            {QStringLiteral("firstAlert"), sim.firstAlert},
            {QStringLiteral("startCash"), sim.startCash},
            {QStringLiteral("endCash"), sim.endCash},
            {QStringLiteral("totalBuyCost"), sim.totalBuyCost},
            {QStringLiteral("totalSellRevenue"), sim.totalSellRevenue},
            {QStringLiteral("totalSfBurn"), sim.totalSfBurn},
            {QStringLiteral("totalFfBurn"), sim.totalFfBurn},
            {QStringLiteral("totalFuelCost"), sim.totalFuelCost},
            {QStringLiteral("netCashFlow"), sim.netCashFlow},
            {QStringLiteral("peakWeight"), sim.peakWeight},
            {QStringLiteral("peakVolume"), sim.peakVolume},
            {QStringLiteral("peakHoldPct"), sim.peakHoldPct},
            {QStringLiteral("bottleneckLegIndex"), sim.bottleneckLegIndex},
            {QStringLiteral("totalJumps"), sim.totalJumps},
            {QStringLiteral("totalParsecs"), sim.totalParsecs},
            {QStringLiteral("stops"), stopsVar},
            {QStringLiteral("legs"), legsVar}
        };
    } else {
        m_activeFlightMap.clear();
        m_activeFlightSimMap = QVariantMap{
            {QStringLiteral("status"), QStringLiteral("EMPTY")},
            {QStringLiteral("statusTone"), QStringLiteral("muted")},
            {QStringLiteral("stops"), QVariantList{}},
            {QStringLiteral("legs"), QVariantList{}}
        };
    }

    rebuildGalaxyMapData(sim);
    emit flightsChanged();
}

void Backend::rebuildGalaxyMapData(const FlightSimResult &activeSim) {
    const auto &sysMap = m_galaxy.systemsById();
    QList<QString> sysIds = sysMap.keys();
    std::sort(sysIds.begin(), sysIds.end());

    // Group planets by systemId
    QHash<QString, QVariantList> planetsBySys;
    QSet<QString> basePlanetIds;
    QHash<QString, QStringList> baseNamesBySys;
    for (const auto &site : m_company.sites)
        basePlanetIds.insert(site.planetId.toUpper());

    for (const auto &p : m_galaxy.planets()) {
        const bool isBase = basePlanetIds.contains(p.naturalId.toUpper());
        if (isBase)
            baseNamesBySys[p.systemId] << (p.name.isEmpty() ? p.naturalId : p.name);
        planetsBySys[p.systemId].append(QVariantMap{
            {QStringLiteral("naturalId"), p.naturalId},
            {QStringLiteral("name"), p.name.isEmpty() ? p.naturalId : p.name},
            {QStringLiteral("fertility"), p.fertility},
            {QStringLiteral("cogc"), prettyCogc(p.activeCogc)},
            {QStringLiteral("hasBase"), isBase}
        });
    }

    QHash<QString, int> sysIdxById;
    QVariantList systemsArr;
    double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
    bool hasCoords = false;

    for (int i = 0; i < sysIds.size(); ++i) {
        const StarSystem &s = sysMap.value(sysIds[i]);
        sysIdxById[s.systemId] = i;
        if (std::abs(s.x) > 1e-3 || std::abs(s.y) > 1e-3 || std::abs(s.z) > 1e-3) {
            minX = std::min(minX, s.x);
            maxX = std::max(maxX, s.x);
            minY = std::min(minY, s.y);
            maxY = std::max(maxY, s.y);
            hasCoords = true;
        }
        const QString cxCode = GalaxyIndex::exchangeCodeForSystemNaturalId(s.naturalId);
        const QStringList bNames = baseNamesBySys.value(s.systemId);
        const QVariantList pList = planetsBySys.value(s.systemId);
        systemsArr.append(QVariantMap{
            {QStringLiteral("systemId"), s.systemId},
            {QStringLiteral("naturalId"), s.naturalId},
            {QStringLiteral("name"), s.name.isEmpty() ? s.naturalId : s.name},
            {QStringLiteral("x"), s.x},
            {QStringLiteral("y"), s.y},
            {QStringLiteral("z"), s.z},
            {QStringLiteral("isCx"), !cxCode.isEmpty()},
            {QStringLiteral("cxCode"), cxCode},
            {QStringLiteral("hasBase"), !bNames.isEmpty()},
            {QStringLiteral("baseNames"), bNames},
            {QStringLiteral("planetCount"), pList.size()},
            {QStringLiteral("planets"), pList}
        });
    }

    if (!hasCoords) {
        minX = -500; maxX = 500; minY = -500; maxY = 500;
    }

    // Deduplicated undirected jump lanes (flat index pairs — avoids QVariantList auto-flatten!)
    QVariantList edgesArr;
    for (int i = 0; i < sysIds.size(); ++i) {
        const StarSystem &s = sysMap.value(sysIds[i]);
        for (const QString &conn : s.connections) {
            const int j = sysIdxById.value(conn, -1);
            if (j > i) {
                edgesArr.append(i);
                edgesArr.append(j);
            }
        }
    }

    // Active flight route
    QVariantList routeStops;
    for (const auto &sr : activeSim.stops) {
        const int sIdx = sysIdxById.value(sr.systemId, -1);
        routeStops.append(QVariantMap{
            {QStringLiteral("stopIndex"), sr.stopIndex},
            {QStringLiteral("systemIdx"), sIdx},
            {QStringLiteral("label"), sr.label},
            {QStringLiteral("isStation"), sr.isStation},
            {QStringLiteral("hasAlert"), !sr.alerts.isEmpty() || !sr.stockWarnings.isEmpty()},
            {QStringLiteral("status"), !sr.alerts.isEmpty() ? QStringLiteral("BLOCKED")
                                       : (!sr.stockWarnings.isEmpty() ? QStringLiteral("TIGHT") : QStringLiteral("CLEAR"))}
        });
    }

    QVariantList routeLegs;
    for (const auto &lr : activeSim.legs) {
        QVariantList pathIdx;
        for (const QString &sid : lr.systemIds) {
            const int idx = sysIdxById.value(sid, -1);
            if (idx >= 0)
                pathIdx.append(idx);
        }
        routeLegs.append(QVariantMap{
            {QStringLiteral("legIndex"), lr.legIndex},
            {QStringLiteral("pathSystemIndices"), pathIdx},
            {QStringLiteral("status"), lr.status},
            {QStringLiteral("tone"), lr.statusTone},
            {QStringLiteral("jumps"), lr.jumpCount},
            {QStringLiteral("parsecs"), lr.totalParsecs},
            {QStringLiteral("sfBurn"), lr.sfBurn},
            {QStringLiteral("ffBurn"), lr.ffBurn},
            {QStringLiteral("holdPct"), lr.holdPct}
        });
    }

    // Other saved flights for visual comparison on the map
    QVariantList otherRoutes;
    for (int f = 0; f < m_flights.size(); ++f) {
        if (f == m_selectedFlightIndex)
            continue;
        const auto &fp = m_flights[f];
        if (fp.stops.size() < 2)
            continue;
        QVariantList oLegs;
        for (int i = 0; i + 1 < fp.stops.size(); ++i) {
            const auto rlA = m_galaxy.resolveLocation(fp.stops[i].locationId, m_company, m_gameData);
            const auto rlB = m_galaxy.resolveLocation(fp.stops[i + 1].locationId, m_company, m_gameData);
            const QString sidA = rlA.valid ? rlA.systemId : fp.stops[i].systemId;
            const QString sidB = rlB.valid ? rlB.systemId : fp.stops[i + 1].systemId;
            const auto rr = m_galaxy.findRoute(sidA, sidB);
            if (rr.reachable) {
                QVariantList pIdx;
                for (const QString &sid : rr.systemIds) {
                    const int idx = sysIdxById.value(sid, -1);
                    if (idx >= 0)
                        pIdx.append(idx);
                }
                oLegs.append(QVariantMap{{QStringLiteral("pathSystemIndices"), pIdx}});
            }
        }
        if (!oLegs.isEmpty()) {
            otherRoutes.append(QVariantMap{
                {QStringLiteral("flightIndex"), f},
                {QStringLiteral("name"), fp.name},
                {QStringLiteral("legs"), oLegs}
            });
        }
    }

    // Live ship markers
    QVariantList shipsArr;
    for (const auto &sh : m_company.ships) {
        const auto loc = m_galaxy.resolveLocation(sh.location, m_company, m_gameData);
        const auto dst = sh.inFlight ? m_galaxy.resolveLocation(sh.destination, m_company, m_gameData) : ResolvedLocation{};
        const int sIdx = loc.valid ? sysIdxById.value(loc.systemId, -1) : -1;
        const int dIdx = dst.valid ? sysIdxById.value(dst.systemId, -1) : -1;
        if (sIdx >= 0 || dIdx >= 0) {
            const QString alias = m_settings.shipAliases.value(sh.registration.toUpper());
            shipsArr.append(QVariantMap{
                {QStringLiteral("name"), !alias.isEmpty() ? alias : sh.name},
                {QStringLiteral("registration"), sh.registration},
                {QStringLiteral("systemIdx"), sIdx >= 0 ? sIdx : dIdx},
                {QStringLiteral("destSystemIdx"), dIdx},
                {QStringLiteral("inFlight"), sh.inFlight}
            });
        }
    }

    // Home system index for quick camera focus
    const auto homeLoc = m_galaxy.resolveLocation(
        !m_settings.homePlanet.isEmpty() ? m_settings.homePlanet
                                         : (!m_company.sites.isEmpty() ? m_company.sites.first().planetId : m_settings.exchange),
        m_company, m_gameData);
    const int homeSysIdx = homeLoc.valid ? sysIdxById.value(homeLoc.systemId, -1) : -1;

    m_galaxyMapData = QVariantMap{
        {QStringLiteral("systems"), systemsArr},
        {QStringLiteral("edges"), edgesArr},
        {QStringLiteral("homeSystemIdx"), homeSysIdx},
        {QStringLiteral("activeRoute"), QVariantMap{
            {QStringLiteral("stops"), routeStops},
            {QStringLiteral("legs"), routeLegs}
        }},
        {QStringLiteral("otherRoutes"), otherRoutes},
        {QStringLiteral("ships"), shipsArr},
        {QStringLiteral("bounds"), QVariantMap{
            {QStringLiteral("minX"), minX},
            {QStringLiteral("maxX"), maxX},
            {QStringLiteral("minY"), minY},
            {QStringLiteral("maxY"), maxY}
        }}
    };
}

void Backend::setSelectedFlightIndex(int idx) {
    if (idx < 0 || idx >= m_flights.size() || idx == m_selectedFlightIndex)
        return;
    m_selectedFlightIndex = idx;
    recomputeFlights();
}

void Backend::createFlight(const QString &name) {
    FlightPlan fp;
    fp.id = FlightEngine::makeId(QStringLiteral("flt"));
    fp.name = name.trimmed().isEmpty()
                  ? QStringLiteral("Flight #%1").arg(m_flights.size() + 1)
                  : name.trimmed();
    if (!m_company.ships.isEmpty()) {
        fp.shipId = m_company.ships.first().shipId;
        fp.useLiveShipState = true;
    } else {
        fp.shipPreset = QStringLiteral("STARTER");
        fp.useLiveShipState = false;
    }
    const QString homeId = !m_settings.homePlanet.isEmpty()
                               ? m_settings.homePlanet
                               : (!m_company.sites.isEmpty() ? m_company.sites.first().planetId : QString());
    if (!homeId.isEmpty()) {
        const auto rl = m_galaxy.resolveLocation(homeId, m_company, m_gameData);
        FlightStop s1;
        s1.id = FlightEngine::makeId(QStringLiteral("stp"));
        s1.locationId = rl.valid ? rl.locationId : homeId;
        s1.label = rl.valid ? rl.label : homeId;
        s1.systemId = rl.systemId;
        s1.systemNaturalId = rl.systemNaturalId;
        fp.stops.push_back(s1);
    }
    m_flights.push_back(fp);
    m_selectedFlightIndex = static_cast<int>(m_flights.size()) - 1;
    m_store.saveFlights(m_flights);
    recomputeFlights();
    setActionNotice(QStringLiteral("Created flight \"%1\"").arg(fp.name));
}

void Backend::cloneActiveFlight() {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    FlightPlan copy = m_flights[m_selectedFlightIndex];
    copy.id = FlightEngine::makeId(QStringLiteral("flt"));
    copy.name = copy.name + QStringLiteral(" (Copy)");
    for (auto &s : copy.stops) {
        s.id = FlightEngine::makeId(QStringLiteral("stp"));
        for (auto &a : s.actions)
            a.id = FlightEngine::makeId(QStringLiteral("act"));
    }
    m_flights.push_back(copy);
    m_selectedFlightIndex = static_cast<int>(m_flights.size()) - 1;
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::renameActiveFlight(const QString &name) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    const QString n = name.trimmed();
    if (n.isEmpty())
        return;
    m_flights[m_selectedFlightIndex].name = n;
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::deleteActiveFlight() {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    m_flights.removeAt(m_selectedFlightIndex);
    m_selectedFlightIndex = std::max(0, std::min(m_selectedFlightIndex, static_cast<int>(m_flights.size()) - 1));
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::setFlightShip(const QString &shipIdOrPreset) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    FlightPlan &fp = m_flights[m_selectedFlightIndex];
    if (shipIdOrPreset.startsWith(QStringLiteral("PRESET:"))) {
        fp.shipId.clear();
        fp.shipPreset = shipIdOrPreset.mid(7).toUpper();
        fp.useLiveShipState = false;
    } else {
        fp.shipId = shipIdOrPreset;
        fp.useLiveShipState = true;
    }
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::setFlightUseLiveState(bool live) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    m_flights[m_selectedFlightIndex].useLiveShipState = live;
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::setFlightCustomSpecs(double wCap, double vCap, double sfCap, double ffCap,
                                   double startSf, double startFf) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    FlightPlan &fp = m_flights[m_selectedFlightIndex];
    fp.customWeightCap = std::max(1.0, wCap);
    fp.customVolumeCap = std::max(1.0, vCap);
    fp.customStlCap = std::max(1.0, sfCap);
    fp.customFtlCap = std::max(1.0, ffCap);
    fp.startSf = std::max(0.0, startSf);
    fp.startFf = std::max(0.0, startFf);
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::addFlightStop(const QString &locationId) {
    if (m_flights.isEmpty())
        createFlight();
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    const QString trimmed = locationId.trimmed();
    if (trimmed.isEmpty())
        return;
    const auto rl = m_galaxy.resolveLocation(trimmed, m_company, m_gameData);
    FlightStop s;
    s.id = FlightEngine::makeId(QStringLiteral("stp"));
    s.locationId = rl.valid ? rl.locationId : trimmed;
    s.label = rl.valid ? rl.label : trimmed;
    s.systemId = rl.systemId;
    s.systemNaturalId = rl.systemNaturalId;
    s.isStation = rl.isStation;
    s.exchangeCode = rl.exchangeCode;
    m_flights[m_selectedFlightIndex].stops.push_back(s);
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::moveFlightStop(int idx, int delta) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    auto &stops = m_flights[m_selectedFlightIndex].stops;
    const int dst = idx + delta;
    if (idx < 0 || idx >= stops.size() || dst < 0 || dst >= stops.size())
        return;
    stops.swapItemsAt(idx, dst);
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::removeFlightStop(int idx) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    auto &stops = m_flights[m_selectedFlightIndex].stops;
    if (idx < 0 || idx >= stops.size())
        return;
    stops.removeAt(idx);
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::setFlightLegFuelOverride(int stopIdx, double sfOverride, double ffOverride) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    auto &stops = m_flights[m_selectedFlightIndex].stops;
    if (stopIdx < 0 || stopIdx >= stops.size())
        return;
    stops[stopIdx].overrideSf = sfOverride;
    stops[stopIdx].overrideFf = ffOverride;
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::addFlightAction(int stopIdx, const QString &typeStr, const QString &ticker,
                              double qty, double customW, double customV, const QString &note) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    auto &stops = m_flights[m_selectedFlightIndex].stops;
    if (stopIdx < 0 || stopIdx >= stops.size())
        return;
    const QString t = ticker.trimmed().toUpper();
    const FlightActionType type = FlightEngine::actionTypeFromString(typeStr);
    const QString finalTicker = (type == FlightActionType::RefuelSf) ? QStringLiteral("SF")
                                : (type == FlightActionType::RefuelFf) ? QStringLiteral("FF") : t;
    if (finalTicker.isEmpty() || qty <= 0.0)
        return;
    stops[stopIdx].actions.push_back({
        FlightEngine::makeId(QStringLiteral("act")), type, finalTicker, qty, customW, customV, note
    });
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::updateFlightActionQty(int stopIdx, int actionIdx, double qty) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    auto &stops = m_flights[m_selectedFlightIndex].stops;
    if (stopIdx < 0 || stopIdx >= stops.size())
        return;
    auto &acts = stops[stopIdx].actions;
    if (actionIdx < 0 || actionIdx >= acts.size())
        return;
    if (qty <= 0.0) {
        acts.removeAt(actionIdx);
    } else {
        acts[actionIdx].qty = qty;
    }
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::removeFlightAction(int stopIdx, int actionIdx) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    auto &stops = m_flights[m_selectedFlightIndex].stops;
    if (stopIdx < 0 || stopIdx >= stops.size())
        return;
    auto &acts = stops[stopIdx].actions;
    if (actionIdx < 0 || actionIdx >= acts.size())
        return;
    acts.removeAt(actionIdx);
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::fillExactFuelForStop(int stopIdx) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    FlightPlan &fp = m_flights[m_selectedFlightIndex];
    if (stopIdx < 0 || stopIdx >= fp.stops.size())
        return;
    const FlightSimResult sim = FlightEngine::simulate(fp, m_gameData, m_galaxy, m_company, m_settings, currencyCode());
    const RefuelNeeded rn = FlightEngine::computeRefuelNeeded(sim, stopIdx);
    if (rn.sfAddable > 0.0) {
        fp.stops[stopIdx].actions.push_back({
            FlightEngine::makeId(QStringLiteral("act")), FlightActionType::RefuelSf,
            QStringLiteral("SF"), rn.sfAddable, 0.0, 0.0, QStringLiteral("Auto-fill")
        });
    }
    if (rn.ffAddable > 0.0) {
        fp.stops[stopIdx].actions.push_back({
            FlightEngine::makeId(QStringLiteral("act")), FlightActionType::RefuelFf,
            QStringLiteral("FF"), rn.ffAddable, 0.0, 0.0, QStringLiteral("Auto-fill")
        });
    }
    m_store.saveFlights(m_flights);
    recomputeFlights();
    if (rn.needsIntermediateRefuel)
        setActionNotice(QStringLiteral("Filled tanks to max — an intermediate refuel stop is still needed for this route!"));
    else if (rn.sfAddable > 0.0 || rn.ffAddable > 0.0)
        setActionNotice(QStringLiteral("Added +%1 SF / +%2 FF to Stop %3")
                            .arg(qRound(rn.sfAddable)).arg(qRound(rn.ffAddable)).arg(stopIdx + 1));
    else
        setActionNotice(QStringLiteral("Tanks already cover all remaining legs."));
}

void Backend::loadBaseSurplusAtStop(int stopIdx) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    FlightPlan &fp = m_flights[m_selectedFlightIndex];
    if (stopIdx < 0 || stopIdx >= fp.stops.size())
        return;
    int added = 0;
    for (const auto &v : m_burnList) {
        const auto m = v.toMap();
        const double surp = m.value(QStringLiteral("surplus")).toDouble();
        const QString t = m.value(QStringLiteral("ticker")).toString();
        if (surp >= 1.0 && !t.isEmpty()) {
            fp.stops[stopIdx].actions.push_back({
                FlightEngine::makeId(QStringLiteral("act")), FlightActionType::Load,
                t, std::floor(surp), 0.0, 0.0, QStringLiteral("Base Surplus")
            });
            added++;
        }
    }
    m_store.saveFlights(m_flights);
    recomputeFlights();
    setActionNotice(added > 0
                        ? QStringLiteral("Loaded %1 surplus commodity row(s) onto Stop %2").arg(added).arg(stopIdx + 1)
                        : QStringLiteral("No positive surplus available right now."));
}

void Backend::unloadAllAtStop(int stopIdx) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    FlightPlan &fp = m_flights[m_selectedFlightIndex];
    if (stopIdx < 0 || stopIdx >= fp.stops.size())
        return;
    const FlightSimResult sim = FlightEngine::simulate(fp, m_gameData, m_galaxy, m_company, m_settings, currencyCode());
    if (stopIdx >= sim.stops.size())
        return;
    for (const auto &cr : sim.stops[stopIdx].cargoAfter) {
        fp.stops[stopIdx].actions.push_back({
            FlightEngine::makeId(QStringLiteral("act")), FlightActionType::Unload,
            cr.ticker, cr.qty, 0.0, 0.0, QStringLiteral("Unload All")
        });
    }
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::sellAllAtStop(int stopIdx) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    FlightPlan &fp = m_flights[m_selectedFlightIndex];
    if (stopIdx < 0 || stopIdx >= fp.stops.size())
        return;
    const FlightSimResult sim = FlightEngine::simulate(fp, m_gameData, m_galaxy, m_company, m_settings, currencyCode());
    if (stopIdx >= sim.stops.size())
        return;
    for (const auto &cr : sim.stops[stopIdx].cargoAfter) {
        fp.stops[stopIdx].actions.push_back({
            FlightEngine::makeId(QStringLiteral("act")), FlightActionType::Sell,
            cr.ticker, cr.qty, 0.0, 0.0, QStringLiteral("Sell All")
        });
    }
    m_store.saveFlights(m_flights);
    recomputeFlights();
}

void Backend::pairCargoDropoff(int fromStopIdx, int toStopIdx, const QString &ticker,
                               double qty, bool isSell) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    FlightPlan &fp = m_flights[m_selectedFlightIndex];
    if (toStopIdx < 0 || toStopIdx >= fp.stops.size() || qty <= 0.0)
        return;
    fp.stops[toStopIdx].actions.push_back({
        FlightEngine::makeId(QStringLiteral("act")),
        isSell ? FlightActionType::Sell : FlightActionType::Unload,
        ticker.toUpper(), qty, 0.0, 0.0,
        QStringLiteral("Paired from Stop %1").arg(fromStopIdx + 1)
    });
    m_store.saveFlights(m_flights);
    recomputeFlights();
    setActionNotice(QStringLiteral("Scheduled %1 %2 %3 at Stop %4")
                        .arg(isSell ? QStringLiteral("SELL") : QStringLiteral("UNLOAD"))
                        .arg(qRound(qty)).arg(ticker.toUpper()).arg(toStopIdx + 1));
}

void Backend::convertQuickTripToFlight() {
    FlightPlan fp = FlightEngine::convertQuickTripToFlight(
        m_haul, m_shopping, m_company, m_galaxy, m_gameData, m_settings);
    m_flights.push_back(fp);
    m_selectedFlightIndex = static_cast<int>(m_flights.size()) - 1;
    m_store.saveFlights(m_flights);
    recomputeFlights();
    setActionNotice(QStringLiteral("Converted CX Quick Trip into multi-leg flight \"%1\"").arg(fp.name));
}

void Backend::appendContractToFlight(const QString &contractLocalId) {
    if (m_flights.isEmpty())
        createFlight(QStringLiteral("Contract Run"));
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    for (const auto &c : m_company.contracts) {
        if (c.contractLocalId == contractLocalId) {
            const bool ok = FlightEngine::appendContractStops(
                m_flights[m_selectedFlightIndex], c, m_galaxy, m_company, m_gameData);
            if (ok) {
                m_store.saveFlights(m_flights);
                recomputeFlights();
                setActionNotice(QStringLiteral("Imported contract %1 into flight plan").arg(contractLocalId));
            }
            return;
        }
    }
}

QVariantMap Backend::resolveFlightLocation(const QString &query) const {
    const auto rl = m_galaxy.resolveLocation(query, m_company, m_gameData);
    return QVariantMap{
        {QStringLiteral("valid"), rl.valid},
        {QStringLiteral("locationId"), rl.locationId},
        {QStringLiteral("label"), rl.label},
        {QStringLiteral("systemNaturalId"), rl.systemNaturalId},
        {QStringLiteral("isStation"), rl.isStation}
    };
}

QVariantMap Backend::previewOptimizeFlight(int startIdx, int endIdx, bool returnToStart,
                                           bool minimizeJumps, bool respectCargoOrder) const {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return QVariantMap{{QStringLiteral("valid"), false}, {QStringLiteral("message"), QStringLiteral("No flight selected.")}};
    OptimizeRouteOptions opts;
    opts.startStopIndex = startIdx;
    opts.endStopIndex = endIdx;
    opts.returnToStart = returnToStart;
    opts.minimizeJumps = minimizeJumps;
    opts.respectCargoOrder = respectCargoOrder;
    const OptimizeRouteResult res = FlightEngine::optimizeRoute(
        m_flights[m_selectedFlightIndex], opts, m_gameData, m_galaxy, m_company, m_settings, currencyCode());
    QVariantList idxList;
    for (int i : res.orderedStopIndices)
        idxList.append(i);
    return QVariantMap{
        {QStringLiteral("valid"), res.valid},
        {QStringLiteral("improved"), res.improved},
        {QStringLiteral("appendReturnStop"), res.appendReturnStop},
        {QStringLiteral("orderedStopIndices"), idxList},
        {QStringLiteral("orderedLabels"), res.orderedLabels},
        {QStringLiteral("oldJumps"), res.oldJumps},
        {QStringLiteral("oldParsecs"), res.oldParsecs},
        {QStringLiteral("oldFf"), res.oldFf},
        {QStringLiteral("newJumps"), res.newJumps},
        {QStringLiteral("newParsecs"), res.newParsecs},
        {QStringLiteral("newFf"), res.newFf},
        {QStringLiteral("savedJumps"), res.oldJumps - res.newJumps},
        {QStringLiteral("savedParsecs"), res.oldParsecs - res.newParsecs},
        {QStringLiteral("savedFf"), res.oldFf - res.newFf},
        {QStringLiteral("message"), res.message}
    };
}

void Backend::applyOptimizeFlight(int startIdx, int endIdx, bool returnToStart,
                                  bool minimizeJumps, bool respectCargoOrder) {
    if (m_selectedFlightIndex < 0 || m_selectedFlightIndex >= m_flights.size())
        return;
    OptimizeRouteOptions opts;
    opts.startStopIndex = startIdx;
    opts.endStopIndex = endIdx;
    opts.returnToStart = returnToStart;
    opts.minimizeJumps = minimizeJumps;
    opts.respectCargoOrder = respectCargoOrder;
    FlightPlan &fp = m_flights[m_selectedFlightIndex];
    const OptimizeRouteResult res = FlightEngine::optimizeRoute(
        fp, opts, m_gameData, m_galaxy, m_company, m_settings, currencyCode());
    if (!res.valid) {
        setActionNotice(res.message);
        return;
    }
    FlightEngine::applyOptimizedOrder(fp, res);
    m_store.saveFlights(m_flights);
    recomputeFlights();
    setActionNotice(QStringLiteral("Optimized \"%1\": %2").arg(fp.name, res.message));
}
