#pragma once

#include "models.h"

#include <QDateTime>

namespace prun {

// Self-contained in-memory sample company ("Demo Logistics Corp / DEMO") used
// exclusively during the optional interactive walkthrough / Demo Mode.
// Nothing generated here is ever written to disk.
struct DemoBundle {
    AppSettings settings;
    CompanySnapshot company;
    QVector<BasePlan> plans;
    QVector<GoalItem> goals;
    QVector<DailyMetric> metrics;
    QVector<HaulItem> haul;
    QVector<ShoppingItem> shopping;
    QVector<FlightPlan> flights;
    QVector<StarSystem> systems;
    QVector<PlanetInfo> planets;
    QVector<MaterialInfo> extraMaterials;
    QVector<PriceInfo> extraPrices;
    QVector<BuildingInfo> extraBuildings;
};

inline DemoBundle buildDemoBundle() {
    DemoBundle d;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const qint64 dayMs = 86400000LL;

    d.settings.companyCode = QStringLiteral("DEMO");
    d.settings.homePlanet = QStringLiteral("ZV-896b");
    d.settings.exchange = QStringLiteral("AI1");
    d.settings.buyMode = QStringLiteral("Ask");
    d.settings.sellMode = QStringLiteral("Bid");
    d.settings.shipWeightCap = 500.0;
    d.settings.shipVolumeCap = 500.0;
    d.settings.roundTripSf = 252.0;
    d.settings.roundTripFf = 136.0;

    // Sample galaxy around AI1 (4-system loop so Optimizer & Galaxy Map shine in the tour)
    d.systems = {
        {QStringLiteral("sys-ai1"), QStringLiteral("ZV-307"), QStringLiteral("Antares I"), 276.1, -189.5, 89.2, QStringLiteral("sector-32"), {QStringLiteral("sys-harm"), QStringLiteral("sys-mont")}},
        {QStringLiteral("sys-harm"), QStringLiteral("ZV-896"), QStringLiteral("Antares IV"), 379.0, -168.5, 116.5, QStringLiteral("sector-32"), {QStringLiteral("sys-ai1"), QStringLiteral("sys-prom")}},
        {QStringLiteral("sys-mont"), QStringLiteral("ZV-759"), QStringLiteral("Antares III"), 283.0, -253.6, 91.5, QStringLiteral("sector-32"), {QStringLiteral("sys-ai1"), QStringLiteral("sys-prom")}},
        {QStringLiteral("sys-prom"), QStringLiteral("UV-351"), QStringLiteral("Benten Gate"), 356.0, -278.0, 106.0, QStringLiteral("sector-32"), {QStringLiteral("sys-harm"), QStringLiteral("sys-mont")}}
    };

    PlanetInfo harmonia;
    harmonia.naturalId = QStringLiteral("ZV-896b");
    harmonia.name = QStringLiteral("Harmonia");
    harmonia.systemId = QStringLiteral("sys-harm");
    harmonia.fertility = -0.103745;
    harmonia.gravity = 1.39;
    harmonia.temperature = 17.3;
    harmonia.pressure = 1.44;
    harmonia.surface = true;
    harmonia.activeCogc = QStringLiteral("ADVERTISING_AGRICULTURE");
    harmonia.resources = {{QString(), QStringLiteral("H2O"), QStringLiteral("LIQUID"), 0.367}};

    PlanetInfo phobos;
    phobos.naturalId = QStringLiteral("ZV-307d");
    phobos.name = QStringLiteral("Phobos");
    phobos.systemId = QStringLiteral("sys-ai1");
    phobos.fertility = -0.18;
    phobos.gravity = 1.04;
    phobos.temperature = 2.8;
    phobos.pressure = 0.93;
    phobos.surface = true;
    phobos.activeCogc = QStringLiteral("ADVERTISING_ELECTRONICS");
    phobos.resources = {
        {QString(), QStringLiteral("H2O"), QStringLiteral("LIQUID"), 0.15},
        {QString(), QStringLiteral("FEO"), QStringLiteral("MINERAL"), 0.10}
    };

    PlanetInfo deimos;
    deimos.naturalId = QStringLiteral("ZV-759c");
    deimos.name = QStringLiteral("Deimos");
    deimos.systemId = QStringLiteral("sys-mont");
    deimos.fertility = -0.22;
    deimos.gravity = 1.03;
    deimos.temperature = 21.0;
    deimos.pressure = 1.2;
    deimos.surface = true;
    deimos.activeCogc = QStringLiteral("ADVERTISING_METALLURGY");
    deimos.resources = {
        {QString(), QStringLiteral("H2O"), QStringLiteral("LIQUID"), 0.20},
        {QString(), QStringLiteral("FEO"), QStringLiteral("MINERAL"), 0.28}
    };

    PlanetInfo iceRock;
    iceRock.naturalId = QStringLiteral("UV-351a");
    iceRock.name = QStringLiteral("Boreas");
    iceRock.systemId = QStringLiteral("sys-prom");
    iceRock.fertility = -1.0;
    iceRock.gravity = 0.85;
    iceRock.temperature = -55.0;
    iceRock.pressure = 0.18;
    iceRock.surface = true;
    iceRock.activeCogc = QStringLiteral("ADVERTISING_CHEMISTRY");
    iceRock.resources = {{QString(), QStringLiteral("H2O"), QStringLiteral("LIQUID"), 0.52}};

    d.planets = {harmonia, phobos, deimos, iceRock};

    // Company Snapshot
    d.company.username = QStringLiteral("DEMO");
    d.company.companyName = QStringLiteral("Demo Logistics Corp");
    d.company.companyCode = QStringLiteral("DEMO");
    d.company.tier = QStringLiteral("DEMO");
    d.company.syncedAtMs = nowMs;
    d.company.balances[QStringLiteral("AIC")] = 84500.0;

    // Live Site with 1 degraded FRM (77% -> triggers REPAIRS (1 DUE)!)
    SiteInfo site;
    site.planetId = QStringLiteral("ZV-896b");
    site.planetName = QStringLiteral("Harmonia");
    auto addBld = [&](const QString &t, double cond, int ageDays, const QVector<MaterialAmount> &rep) {
        SiteBuilding sb;
        sb.ticker = t;
        sb.condition = cond;
        sb.lastRepairOrCreatedMs = nowMs - ageDays * dayMs;
        sb.repairMaterials = rep;
        site.buildings.push_back(sb);
        site.buildingCounts[t] += 1;
    };
    addBld(QStringLiteral("CM"), 0.96, 12, {});
    addBld(QStringLiteral("HB1"), 0.92, 16, {{QStringLiteral("BBH"), 1}, {QStringLiteral("MCG"), 4}});
    addBld(QStringLiteral("HB1"), 0.92, 16, {{QStringLiteral("BBH"), 1}, {QStringLiteral("MCG"), 4}});
    addBld(QStringLiteral("HB1"), 0.98, 4, {});
    addBld(QStringLiteral("FRM"), 0.77, 42, {{QStringLiteral("BBH"), 1}, {QStringLiteral("BSE"), 1}, {QStringLiteral("MCG"), 18}});
    addBld(QStringLiteral("FRM"), 0.89, 20, {{QStringLiteral("BBH"), 1}, {QStringLiteral("MCG"), 10}});
    addBld(QStringLiteral("FRM"), 0.96, 6, {});
    addBld(QStringLiteral("FRM"), 0.96, 6, {});
    addBld(QStringLiteral("FP"),  0.84, 29, {{QStringLiteral("BBH"), 1}, {QStringLiteral("BDE"), 1}, {QStringLiteral("MCG"), 8}});
    addBld(QStringLiteral("RIG"), 0.91, 18, {{QStringLiteral("BSE"), 2}, {QStringLiteral("MCG"), 6}});
    addBld(QStringLiteral("RIG"), 0.91, 18, {{QStringLiteral("BSE"), 2}, {QStringLiteral("MCG"), 6}});
    d.company.sites = {site};

    // Base Store + Ship Fuel Tanks
    StorageInfo baseStore;
    baseStore.id = QStringLiteral("demo-store");
    baseStore.name = QStringLiteral("ZV-896b");
    baseStore.type = QStringLiteral("STORE");
    baseStore.planetOrShip = QStringLiteral("ZV-896b");
    baseStore.items = {
        {QStringLiteral("H2O"), 580},
        {QStringLiteral("SF"),  420},
        {QStringLiteral("FF"),  85},
        {QStringLiteral("RAT"), 220},
        {QStringLiteral("DW"),  210},
        {QStringLiteral("VEG"), 95},
        {QStringLiteral("GRN"), 105},
        {QStringLiteral("BEA"), 36},
        {QStringLiteral("OVE"), 38},
        {QStringLiteral("PWO"), 32},
        {QStringLiteral("COF"), 9},   // 6.0d -> RESTOCK!
        {QStringLiteral("MCG"), 24}
    };
    d.company.storages = {baseStore};

    // Live Workforce Burn (300 Pioneers)
    d.company.burnRows = {
        {QStringLiteral("ZV-896b"), QStringLiteral("Harmonia"), QStringLiteral("RAT"), 12.0, 220, 18.3, true},
        {QStringLiteral("ZV-896b"), QStringLiteral("Harmonia"), QStringLiteral("DW"),  12.0, 210, 17.5, true},
        {QStringLiteral("ZV-896b"), QStringLiteral("Harmonia"), QStringLiteral("OVE"),  1.5,  38, 25.3, true},
        {QStringLiteral("ZV-896b"), QStringLiteral("Harmonia"), QStringLiteral("COF"),  1.5,   9,  6.0, false},
        {QStringLiteral("ZV-896b"), QStringLiteral("Harmonia"), QStringLiteral("PWO"),  0.6,  32, 53.3, false}
    };

    // Live Production Lines (realistic active + queued orders)
    ProductionLineInfo fpLine;
    fpLine.planetId = QStringLiteral("ZV-896b");
    fpLine.type = QStringLiteral("foodProcessor");
    fpLine.capacity = 1;
    fpLine.efficiency = 1.07;
    fpLine.activeOrders = 1;
    fpLine.queuedOrders = 5;
    fpLine.queuedInputs = {{QStringLiteral("H2O"), 20}, {QStringLiteral("GRN"), 3}, {QStringLiteral("VEG"), 3}, {QStringLiteral("BEA"), 3}};
    fpLine.dailyInputs = {{QStringLiteral("H2O"), 30.0}, {QStringLiteral("GRN"), 3.0}, {QStringLiteral("VEG"), 3.0}, {QStringLiteral("BEA"), 3.0}};
    fpLine.dailyOutputs = {{QStringLiteral("DW"), 21.0}, {QStringLiteral("RAT"), 30.0}};
    fpLine.orders = {
        {true,  20160000, {{QStringLiteral("BEA"), 1}, {QStringLiteral("GRN"), 1}, {QStringLiteral("VEG"), 1}}, {{QStringLiteral("RAT"), 10}}},
        {false, 20160000, {{QStringLiteral("BEA"), 1}, {QStringLiteral("GRN"), 1}, {QStringLiteral("VEG"), 1}}, {{QStringLiteral("RAT"), 10}}},
        {false, 8100000,  {{QStringLiteral("H2O"), 10}}, {{QStringLiteral("DW"), 7}}}
    };

    ProductionLineInfo frmLine;
    frmLine.planetId = QStringLiteral("ZV-896b");
    frmLine.type = QStringLiteral("farm");
    frmLine.capacity = 4;
    frmLine.efficiency = 1.21;
    frmLine.activeOrders = 4;
    frmLine.queuedOrders = 8;
    frmLine.queuedInputs = {{QStringLiteral("H2O"), 28}};
    frmLine.dailyInputs = {{QStringLiteral("H2O"), 40.0}};
    frmLine.dailyOutputs = {{QStringLiteral("GRN"), 18.0}, {QStringLiteral("VEG"), 18.0}, {QStringLiteral("BEA"), 10.0}};
    frmLine.orders = {
        {true,  26800000, {{QStringLiteral("H2O"), 4}}, {{QStringLiteral("GRN"), 4}}},
        {true,  32100000, {{QStringLiteral("H2O"), 3}}, {{QStringLiteral("VEG"), 4}}},
        {true,  26800000, {{QStringLiteral("H2O"), 4}}, {{QStringLiteral("GRN"), 4}}},
        {true,  17850000, {{QStringLiteral("H2O"), 1}}, {{QStringLiteral("BEA"), 2}}}
    };

    ProductionLineInfo rigLine;
    rigLine.planetId = QStringLiteral("ZV-896b");
    rigLine.type = QStringLiteral("rig");
    rigLine.capacity = 2;
    rigLine.efficiency = 1.00;
    rigLine.activeOrders = 2;
    rigLine.queuedOrders = 6;
    rigLine.dailyOutputs = {{QStringLiteral("H2O"), 51.4}};
    rigLine.orders = {
        {true, 20160000, {}, {{QStringLiteral("H2O"), 6}}},
        {true, 20160000, {}, {{QStringLiteral("H2O"), 6}}}
    };
    d.company.productionLines = {fpLine, frmLine, rigLine};

    // 2 Named Ships
    ShipInfo s1;
    s1.shipId = QStringLiteral("demo-s1");
    s1.registration = QStringLiteral("DMO-01AA");
    s1.name = QStringLiteral("Demo Runner I");
    s1.location = QStringLiteral("Antares IV (ZV-896) - Harmonia (ZV-896b)");
    s1.stlFuel = 1200.0;
    s1.ftlFuel = 95.0; // Deliberately short so + FILL NEEDED FUEL clears BLOCKED -> CLEAR in the tour!
    s1.weightCapacity = 500.0;
    s1.volumeCapacity = 500.0;
    s1.stlFuelCapacity = 1500.0;
    s1.ftlFuelCapacity = 300.0;
    s1.condition = 0.94;
    s1.lastRepairOrCreatedMs = nowMs - 14 * dayMs;

    ShipInfo s2;
    s2.shipId = QStringLiteral("demo-s2");
    s2.registration = QStringLiteral("DMO-02BB");
    s2.name = QStringLiteral("Demo Hauler II");
    s2.location = QStringLiteral("Antares I (ZV-307) - Commodity Exchange");
    s2.stlFuel = 1120.0;
    s2.ftlFuel = 110.0; // REFUEL
    s2.condition = 0.87;
    s2.lastRepairOrCreatedMs = nowMs - 24 * dayMs;
    d.company.ships = {s1, s2};

    // Example 5-stop scrambled flight itinerary so OPTIMIZE ROUTE & + FILL NEEDED FUEL shine in the tour
    FlightPlan demoFlight;
    demoFlight.id = QStringLiteral("demo-flt-1");
    demoFlight.name = QStringLiteral("Antares Multi-Stop Run");
    demoFlight.shipId = QStringLiteral("demo-s1");
    demoFlight.shipPreset = QStringLiteral("STARTER");
    demoFlight.useLiveShipState = true;
    demoFlight.stops = {
        {QStringLiteral("ds-1"), QStringLiteral("ZV-896b"), QStringLiteral("Harmonia (ZV-896b)"),
         QStringLiteral("sys-harm"), QStringLiteral("ZV-896"), false, QString(),
         {{QStringLiteral("da-1"), FlightActionType::Load, QStringLiteral("RAT"), 120.0, 0.0, 0.0, QString()},
          {QStringLiteral("da-2"), FlightActionType::Load, QStringLiteral("VEG"), 60.0, 0.0, 0.0, QString()}},
         -1.0, -1.0},
        {QStringLiteral("ds-2"), QStringLiteral("ZV-759c"), QStringLiteral("Deimos (ZV-759c)"),
         QStringLiteral("sys-mont"), QStringLiteral("ZV-759"), false, QString(),
         {{QStringLiteral("da-3"), FlightActionType::Load, QStringLiteral("FEO"), 40.0, 0.0, 0.0, QString()}},
         -1.0, -1.0},
        {QStringLiteral("ds-3"), QStringLiteral("UV-351a"), QStringLiteral("Boreas (UV-351a)"),
         QStringLiteral("sys-prom"), QStringLiteral("UV-351"), false, QString(),
         {{QStringLiteral("da-4"), FlightActionType::Load, QStringLiteral("H2O"), 80.0, 0.0, 0.0, QString()}},
         -1.0, -1.0},
        {QStringLiteral("ds-4"), QStringLiteral("AI1"), QStringLiteral("Antares Station (AI1)"),
         QStringLiteral("sys-ai1"), QStringLiteral("ZV-307"), true, QStringLiteral("AI1"),
         {{QStringLiteral("da-5"), FlightActionType::Sell, QStringLiteral("RAT"), 120.0, 0.0, 0.0, QString()},
          {QStringLiteral("da-6"), FlightActionType::Sell, QStringLiteral("VEG"), 60.0, 0.0, 0.0, QString()},
          {QStringLiteral("da-7"), FlightActionType::Buy, QStringLiteral("COF"), 15.0, 0.0, 0.0, QString()}},
         -1.0, -1.0},
        {QStringLiteral("ds-5"), QStringLiteral("ZV-896b"), QStringLiteral("Harmonia (ZV-896b)"),
         QStringLiteral("sys-harm"), QStringLiteral("ZV-896"), false, QString(),
         {{QStringLiteral("da-8"), FlightActionType::Unload, QStringLiteral("FEO"), 40.0, 0.0, 0.0, QString()},
          {QStringLiteral("da-9"), FlightActionType::Unload, QStringLiteral("H2O"), 80.0, 0.0, 0.0, QString()},
          {QStringLiteral("da-10"), FlightActionType::Unload, QStringLiteral("COF"), 15.0, 0.0, 0.0, QString()}},
         -1.0, -1.0}
    };
    d.flights = {demoFlight};

    // 1 Active Sample Contract (differentiated at top of 03. EMPIRE Goals!)
    ContractInfo sampleContract;
    sampleContract.contractLocalId = QStringLiteral("401");
    sampleContract.name = QStringLiteral("Weekly RAT Supply — Antares Station");
    sampleContract.preamble = QStringLiteral("Deliver 40 Basic Rations to Antares Station warehouse. Payment released automatically upon delivery.");
    sampleContract.party = QStringLiteral("PROVIDER");
    sampleContract.status = QStringLiteral("PARTIALLY_FULFILLED");
    sampleContract.partnerName = QStringLiteral("Antares Provisioning Guild");
    sampleContract.partnerCode = QStringLiteral("APG");
    sampleContract.dateMs = nowMs - dayMs;
    sampleContract.dueDateMs = nowMs + (2 * dayMs + 6 * 3600000LL);
    ContractConditionInfo c1;
    c1.conditionIndex = 0; c1.type = QStringLiteral("PROVISION"); c1.party = QStringLiteral("CUSTOMER");
    c1.status = QStringLiteral("FULFILLED"); c1.amount = 12400.0; c1.currency = QStringLiteral("AIC");
    c1.address = QStringLiteral("Antares Station (ANT)");
    ContractConditionInfo c2;
    c2.conditionIndex = 1; c2.dependencyIndices = {0}; c2.type = QStringLiteral("DELIVERY"); c2.party = QStringLiteral("PROVIDER");
    c2.status = QStringLiteral("PENDING"); c2.materialTicker = QStringLiteral("RAT"); c2.materialAmount = 40;
    c2.address = QStringLiteral("Antares Station (ANT)"); c2.weight = 8.4; c2.volume = 4.0;
    c2.deadlineMs = nowMs + (2 * dayMs + 6 * 3600000LL);
    ContractConditionInfo c3;
    c3.conditionIndex = 2; c3.dependencyIndices = {1}; c3.type = QStringLiteral("PAYMENT"); c3.party = QStringLiteral("CUSTOMER");
    c3.status = QStringLiteral("PENDING"); c3.amount = 12400.0; c3.currency = QStringLiteral("AIC");
    c3.deadlineDurationMs = dayMs;
    sampleContract.conditions = {c1, c2, c3};
    d.company.contracts = {sampleContract};

    // 2 Base Plans (Live + Wave 2 Draft)
    BasePlan livePlan;
    livePlan.id = QStringLiteral("demo-live");
    livePlan.name = QStringLiteral("Demo Base - Live");
    livePlan.planetId = QStringLiteral("ZV-896b");
    livePlan.activeInEmpire = true;
    livePlan.syncLiveRecipes = true;
    livePlan.areaLimit = 500;
    livePlan.cogcProgram = QStringLiteral("AUTO");
    livePlan.buildings = {{QStringLiteral("HB1"), 3}, {QStringLiteral("FRM"), 4}, {QStringLiteral("FP"), 1}, {QStringLiteral("RIG"), 2}};
    livePlan.recipes = {
        {QStringLiteral("FP"),  QStringLiteral("FP:1xBEA-1xGRN-1xVEG=>10xRAT"), 0.7},
        {QStringLiteral("FP"),  QStringLiteral("FP:10xH2O=>7xDW"), 0.3},
        {QStringLiteral("FRM"), QStringLiteral("FRM:4xH2O=>4xGRN"), 1.6},
        {QStringLiteral("FRM"), QStringLiteral("FRM:3xH2O=>4xVEG"), 1.6},
        {QStringLiteral("FRM"), QStringLiteral("FRM:6xH2O=>4xBEA"), 0.8},
        {QStringLiteral("RIG"), QStringLiteral("RIG:H2O"), 2.0}
    };
    livePlan.notes = QStringLiteral("Sample live base (207/500 Area, 300/300 PIO).");

    BasePlan draftPlan = livePlan;
    draftPlan.id = QStringLiteral("demo-wave2");
    draftPlan.name = QStringLiteral("Demo Base - Wave 2 Draft");
    draftPlan.activeInEmpire = false;
    draftPlan.syncLiveRecipes = false;
    draftPlan.buildings[QStringLiteral("HB1")] = 4;
    draftPlan.buildings[QStringLiteral("FRM")] = 6;
    draftPlan.notes = QStringLiteral("What-if expansion (+1 HB1, +2 FRM -> 277/500 Area).");
    d.plans = {livePlan, draftPlan};

    // Sample Goals (3 Active + 1 Completed)
    d.goals = {
        {QStringLiteral("G1"), QStringLiteral("Phase 0"), QStringLiteral("Restock COF to 14d buffer"), QStringLiteral("Milestone"), 1.0, 0.0, false, QStringLiteral("In Progress"), QStringLiteral("COF is at 6.0d — add to 06. TRIP shopping list."), {}, false, {}},
        {QStringLiteral("G2"), QStringLiteral("Phase 1"), QStringLiteral("Fund Wave 2 Expansion (+1 HB1, +2 FRM)"), QStringLiteral("AIC"), 115000.0, 84500.0, true, QStringLiteral("In Progress"), QStringLiteral("Auto-linked to live spendable cash."), {}, false, {}},
        {QStringLiteral("G3"), QStringLiteral("Phase 2"), QStringLiteral("Build Base #2 War Chest (250k AIC)"), QStringLiteral("AIC"), 250000.0, 84500.0, true, QStringLiteral("In Progress"), QStringLiteral("Scout a Normal Env planet in 04. FINDER."), {}, false, {}},
        {QStringLiteral("G0"), QStringLiteral("Phase 0"), QStringLiteral("Complete Wave 1 Expansion on Harmonia"), QStringLiteral("Area"), 207.0, 207.0, false, QStringLiteral("Done"), QStringLiteral("Acknowledged sample milestone."), {}, true, QStringLiteral("2026-12-18")}
    };

    // Sample Growth Log
    d.metrics = {
        {QStringLiteral("2026-12-15 18:00"), 42100, 782400, 10200, 137, 200, 100.0, QStringLiteral("AGRICULTURE"), QStringLiteral("Starter base baseline")},
        {QStringLiteral("2026-12-18 19:30"), 58900, 895200, 16500, 207, 300, 100.0, QStringLiteral("AGRICULTURE"), QStringLiteral("Built Wave 1 (+1 HB1, +2 FRM)")},
        {QStringLiteral("2026-12-21 12:00"), 84500, 968400, 16500, 207, 300, 100.0, QStringLiteral("AGRICULTURE"), QStringLiteral("Haul profit + steady exports")}
    };

    // Start Demo Mode with empty outbound haul and fuel-only return shopping so the
    // guided tutorial lets the user click + on COF, PACK SURPLUS, and + REPAIRS live!
    d.haul = {};
    d.shopping = {
        {QStringLiteral("FF"),  115, QStringLiteral("FUEL"),   0},
        {QStringLiteral("SF"),   80, QStringLiteral("FUEL"),   0}
    };

    // Sample market catalog & buildings so 05. MARKET (Leaderboard + CX Browser) is richly populated in Demo Mode
    d.extraMaterials = {
        {QStringLiteral("FE"),  {}, QStringLiteral("Iron"), QStringLiteral("Metals"), 1.0, 0.2},
        {QStringLiteral("FEO"), {}, QStringLiteral("Iron Ore"), QStringLiteral("Ores"), 1.6, 0.5},
        {QStringLiteral("AL"),  {}, QStringLiteral("Aluminium"), QStringLiteral("Metals"), 0.8, 0.4},
        {QStringLiteral("ALO"), {}, QStringLiteral("Aluminium Ore"), QStringLiteral("Ores"), 1.5, 0.5},
        {QStringLiteral("C"),   {}, QStringLiteral("Carbon"), QStringLiteral("Chemicals"), 0.9, 0.5},
        {QStringLiteral("O"),   {}, QStringLiteral("Oxygen"), QStringLiteral("Gases"), 0.5, 0.5},
        {QStringLiteral("H"),   {}, QStringLiteral("Hydrogen"), QStringLiteral("Gases"), 0.2, 0.5},
        {QStringLiteral("HE3"), {}, QStringLiteral("Helium-3 Isotope"), QStringLiteral("Gases"), 0.1, 0.5},
        {QStringLiteral("AMM"), {}, QStringLiteral("Ammonia"), QStringLiteral("Gases"), 0.6, 0.5},
        {QStringLiteral("LST"), {}, QStringLiteral("Limestone"), QStringLiteral("Minerals"), 1.4, 0.8},
        {QStringLiteral("SIO"), {}, QStringLiteral("Silicon Ore"), QStringLiteral("Ores"), 1.2, 0.6},
        {QStringLiteral("GL"),  {}, QStringLiteral("Glass"), QStringLiteral("Construction"), 1.0, 0.5},
        {QStringLiteral("PE"),  {}, QStringLiteral("Poly-Ethylene"), QStringLiteral("Plastics"), 0.2, 0.2},
        {QStringLiteral("TRU"), {}, QStringLiteral("Truss"), QStringLiteral("Prefabs"), 0.2, 0.5},
        {QStringLiteral("CAF"), {}, QStringLiteral("Caffeinated Beans"), QStringLiteral("Agricultural"), 0.8, 0.8},
        {QStringLiteral("NS"),  {}, QStringLiteral("Nutrient Solution"), QStringLiteral("Chemicals"), 0.5, 0.5},
        {QStringLiteral("GAL"), {}, QStringLiteral("Gallium"), QStringLiteral("Ores"), 1.1, 0.3},
        {QStringLiteral("SI"),  {}, QStringLiteral("Silicon"), QStringLiteral("Metals"), 0.9, 0.4}
    };

    auto addDemoPrice = [&](const QString &t, double ask, double bid, double avg,
                            int supply, int demand, int traded) {
        PriceInfo p;
        p.ticker = t;
        p.exchange = QStringLiteral("AI1");
        p.ask = ask;
        p.bid = bid;
        p.avg = avg;
        p.supply = supply;
        p.demand = demand;
        p.traded = traded;
        d.extraPrices.push_back(p);
    };
    addDemoPrice(QStringLiteral("FE"),  1180, 1110, 1145, 14500, 11200, 3900);
    addDemoPrice(QStringLiteral("FEO"),  185,  172,  178, 42000, 31000, 9800);
    addDemoPrice(QStringLiteral("AL"),  1420, 1340, 1380,  9600,  7800, 2400);
    addDemoPrice(QStringLiteral("ALO"),  215,  198,  206, 36000, 24000, 7400);
    addDemoPrice(QStringLiteral("C"),    340,  318,  328, 28000, 22000, 8200);
    addDemoPrice(QStringLiteral("O"),     88,   82,   85, 84000, 62000, 24000);
    addDemoPrice(QStringLiteral("H"),     94,   88,   91, 78000, 54000, 19500);
    addDemoPrice(QStringLiteral("HE3"),  210,  196,  202, 46000, 38000, 14200);
    addDemoPrice(QStringLiteral("AMM"),  132,  124,  128, 62000, 48000, 16800);
    addDemoPrice(QStringLiteral("LST"),   98,   90,   94, 58000, 41000, 13400);
    addDemoPrice(QStringLiteral("SIO"),  145,  136,  140, 49000, 33000, 10200);
    addDemoPrice(QStringLiteral("GL"),   720,  675,  695,  8800,  6100, 1950);
    addDemoPrice(QStringLiteral("PE"),   105,   96,  100, 26000, 18500, 5400);
    addDemoPrice(QStringLiteral("TRU"), 1290, 1210, 1250,  5200,  3600, 1120);
    addDemoPrice(QStringLiteral("CAF"),  690,  640,  665,  4600,  3200,  890);
    addDemoPrice(QStringLiteral("NS"),   295,  275,  285, 16000, 11500, 3600);
    addDemoPrice(QStringLiteral("GAL"),  310,  285,  298,  9200,  6400, 1700);
    addDemoPrice(QStringLiteral("SI"),  1580, 1490, 1530,  7400,  5800, 1840);

    BuildingInfo pp1{QStringLiteral("PP1"), QStringLiteral("prefabPlant1"), 19, QStringLiteral("CONSTRUCTION"), {80, 0, 0, 0, 0},
                     {{QStringLiteral("BBH"), 4}, {QStringLiteral("BSE"), 4}, {QStringLiteral("BDE"), 4}},
                     {
                         {QStringLiteral("PP1:1xFE-1xLST=>1xBBH"), QStringLiteral("PP1"), QStringLiteral("1xFE 1xLST=>1xBBH"), 6.0,
                          {{QStringLiteral("FE"), 1}, {QStringLiteral("LST"), 1}}, {{QStringLiteral("BBH"), 1}}},
                         {QStringLiteral("PP1:1xAL-1xPE=>1xBSE"), QStringLiteral("PP1"), QStringLiteral("1xAL 1xPE=>1xBSE"), 6.0,
                          {{QStringLiteral("AL"), 1}, {QStringLiteral("PE"), 1}}, {{QStringLiteral("BSE"), 1}}},
                         {QStringLiteral("PP1:1xFE-1xPE=>1xBDE"), QStringLiteral("PP1"), QStringLiteral("1xFE 1xPE=>1xBDE"), 6.0,
                          {{QStringLiteral("FE"), 1}, {QStringLiteral("PE"), 1}}, {{QStringLiteral("BDE"), 1}}},
                         {QStringLiteral("PP1:1xAL-1xGL=>1xBTA"), QStringLiteral("PP1"), QStringLiteral("1xAL 1xGL=>1xBTA"), 6.0,
                          {{QStringLiteral("AL"), 1}, {QStringLiteral("GL"), 1}}, {{QStringLiteral("BTA"), 1}}},
                         {QStringLiteral("PP1:1xFE=>2xTRU"), QStringLiteral("PP1"), QStringLiteral("1xFE=>2xTRU"), 4.8,
                          {{QStringLiteral("FE"), 1}}, {{QStringLiteral("TRU"), 2}}}
                     }};
    BuildingInfo bmp{QStringLiteral("BMP"), QStringLiteral("basicMaterialsPlant"), 12, QStringLiteral("MANUFACTURING"), {100, 0, 0, 0, 0},
                     {{QStringLiteral("BBH"), 4}, {QStringLiteral("BSE"), 4}},
                     {
                         {QStringLiteral("BMP:2xLST-1xSIO=>50xMCG"), QStringLiteral("BMP"), QStringLiteral("2xLST 1xSIO=>50xMCG"), 7.2,
                          {{QStringLiteral("LST"), 2}, {QStringLiteral("SIO"), 1}}, {{QStringLiteral("MCG"), 50}}},
                         {QStringLiteral("BMP:1xSIO-1xLST=>2xGL"), QStringLiteral("BMP"), QStringLiteral("1xSIO 1xLST=>2xGL"), 6.0,
                          {{QStringLiteral("SIO"), 1}, {QStringLiteral("LST"), 1}}, {{QStringLiteral("GL"), 2}}},
                         {QStringLiteral("BMP:1xPG-1xC=>2xPE"), QStringLiteral("BMP"), QStringLiteral("1xPG 1xC=>2xPE"), 4.8,
                          {{QStringLiteral("PG"), 1}, {QStringLiteral("C"), 1}}, {{QStringLiteral("PE"), 2}}}
                     }};
    BuildingInfo sme{QStringLiteral("SME"), QStringLiteral("smelter"), 22, QStringLiteral("METALLURGY"), {50, 0, 0, 0, 0},
                     {{QStringLiteral("BBH"), 4}, {QStringLiteral("BSE"), 6}, {QStringLiteral("MCG"), 40}},
                     {
                         {QStringLiteral("SME:6xFEO-1xC-1xO=>3xFE"), QStringLiteral("SME"), QStringLiteral("6xFEO 1xC 1xO=>3xFE"), 12.0,
                          {{QStringLiteral("FEO"), 6}, {QStringLiteral("C"), 1}, {QStringLiteral("O"), 1}}, {{QStringLiteral("FE"), 3}}},
                         {QStringLiteral("SME:6xALO-1xC-1xO=>3xAL"), QStringLiteral("SME"), QStringLiteral("6xALO 1xC 1xO=>3xAL"), 12.0,
                          {{QStringLiteral("ALO"), 6}, {QStringLiteral("C"), 1}, {QStringLiteral("O"), 1}}, {{QStringLiteral("AL"), 3}}},
                         {QStringLiteral("SME:3xSIO-1xC=>1xSI"), QStringLiteral("SME"), QStringLiteral("3xSIO 1xC=>1xSI"), 10.0,
                          {{QStringLiteral("SIO"), 3}, {QStringLiteral("C"), 1}}, {{QStringLiteral("SI"), 1}}}
                     }};
    BuildingInfo inc{QStringLiteral("INC"), QStringLiteral("incinerator"), 10, QStringLiteral("CHEMISTRY"), {40, 0, 0, 0, 0},
                     {{QStringLiteral("BBH"), 2}, {QStringLiteral("BSE"), 4}},
                     {
                         {QStringLiteral("INC:4xGRN=>4xC"), QStringLiteral("INC"), QStringLiteral("4xGRN=>4xC"), 6.0,
                          {{QStringLiteral("GRN"), 4}}, {{QStringLiteral("C"), 4}}},
                         {QStringLiteral("INC:2xHCP=>3xC"), QStringLiteral("INC"), QStringLiteral("4xBEA=>5xC"), 6.0,
                          {{QStringLiteral("BEA"), 4}}, {{QStringLiteral("C"), 5}}}
                     }};
    BuildingInfo ref{QStringLiteral("REF"), QStringLiteral("refinery"), 27, QStringLiteral("FUEL_REFINING"), {60, 0, 0, 0, 0},
                     {{QStringLiteral("BBH"), 6}, {QStringLiteral("BSE"), 6}, {QStringLiteral("BDE"), 4}},
                     {
                         {QStringLiteral("REF:1xAMM-1xGAL=>100xSF"), QStringLiteral("REF"), QStringLiteral("1xAMM 1xGAL=>100xSF"), 8.0,
                          {{QStringLiteral("AMM"), 1}, {QStringLiteral("GAL"), 1}}, {{QStringLiteral("SF"), 100}}},
                         {QStringLiteral("REF:1xH-1xHE3=>100xFF"), QStringLiteral("REF"), QStringLiteral("1xH 1xHE3=>100xFF"), 8.0,
                          {{QStringLiteral("H"), 1}, {QStringLiteral("HE3"), 1}}, {{QStringLiteral("FF"), 100}}}
                     }};
    BuildingInfo cofFp{QStringLiteral("FP"), QStringLiteral("foodProcessor"), 12, QStringLiteral("FOOD_INDUSTRIES"), {40, 0, 0, 0, 0},
                       {{QStringLiteral("BBH"), 3}, {QStringLiteral("BSE"), 3}, {QStringLiteral("BDE"), 3}},
                       {
                           {QStringLiteral("FP:1xBEA-1xGRN-1xVEG=>10xRAT"), QStringLiteral("FP"), QStringLiteral("1xBEA 1xGRN 1xVEG=>10xRAT"), 6.0,
                            {{QStringLiteral("BEA"), 1}, {QStringLiteral("GRN"), 1}, {QStringLiteral("VEG"), 1}}, {{QStringLiteral("RAT"), 10}}},
                           {QStringLiteral("FP:10xH2O-1xPG=>10xDW"), QStringLiteral("FP"), QStringLiteral("10xH2O 1xPG=>10xDW"), 4.8,
                            {{QStringLiteral("H2O"), 10}, {QStringLiteral("PG"), 1}}, {{QStringLiteral("DW"), 10}}},
                           {QStringLiteral("FP:10xH2O=>7xDW"), QStringLiteral("FP"), QStringLiteral("10xH2O=>7xDW"), 2.4,
                            {{QStringLiteral("H2O"), 10}}, {{QStringLiteral("DW"), 7}}},
                           {QStringLiteral("FP:3xCAF-1xDW=>3xCOF"), QStringLiteral("FP"), QStringLiteral("3xCAF 1xDW=>3xCOF"), 6.0,
                            {{QStringLiteral("CAF"), 3}, {QStringLiteral("DW"), 1}}, {{QStringLiteral("COF"), 3}}}
                       }};
    d.extraBuildings = {pp1, bmp, sme, inc, ref, cofFp};

    return d;
}

} // namespace prun
