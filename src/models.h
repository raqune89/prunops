#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>
#include <array>

namespace prun {

enum WorkforceTier : int {
    Pioneer = 0,
    Settler = 1,
    Technician = 2,
    Engineer = 3,
    Scientist = 4,
    WorkforceCount = 5
};

inline QString workforceTierName(int tier) {
    switch (tier) {
    case Pioneer: return QStringLiteral("PIONEER");
    case Settler: return QStringLiteral("SETTLER");
    case Technician: return QStringLiteral("TECHNICIAN");
    case Engineer: return QStringLiteral("ENGINEER");
    case Scientist: return QStringLiteral("SCIENTIST");
    default: return QStringLiteral("UNKNOWN");
    }
}

inline QString workforceShortCode(int tier) {
    switch (tier) {
    case Pioneer: return QStringLiteral("PIO");
    case Settler: return QStringLiteral("SET");
    case Technician: return QStringLiteral("TECH");
    case Engineer: return QStringLiteral("ENG");
    case Scientist: return QStringLiteral("SCI");
    default: return QStringLiteral("?");
    }
}

inline int workforceTierFromName(const QString &name) {
    const QString u = name.toUpper();
    if (u.startsWith(QStringLiteral("PIO"))) return Pioneer;
    if (u.startsWith(QStringLiteral("SET"))) return Settler;
    if (u.startsWith(QStringLiteral("TEC"))) return Technician;
    if (u.startsWith(QStringLiteral("ENG"))) return Engineer;
    if (u.startsWith(QStringLiteral("SCI"))) return Scientist;
    return -1;
}

inline QStringList expertiseCategories() {
    return {
        QStringLiteral("AGRICULTURE"),
        QStringLiteral("CHEMISTRY"),
        QStringLiteral("CONSTRUCTION"),
        QStringLiteral("ELECTRONICS"),
        QStringLiteral("FOOD_INDUSTRIES"),
        QStringLiteral("FUEL_REFINING"),
        QStringLiteral("MANUFACTURING"),
        QStringLiteral("METALLURGY"),
        QStringLiteral("RESOURCE_EXTRACTION")
    };
}

struct MaterialInfo {
    QString ticker;
    QString materialId;
    QString name;
    QString category;
    double weight = 0.0;
    double volume = 0.0;
};

struct PriceInfo {
    QString ticker;
    QString exchange;
    double ask = 0.0;
    double bid = 0.0;
    double avg = 0.0;
    double mmBuy = 0.0;
    double mmSell = 0.0;
    int supply = 0;
    int demand = 0;
    int traded = 0;
};

struct MaterialAmount {
    QString ticker;
    double amount = 0.0;
};

struct RecipeInfo {
    QString id;              // e.g. "FRM:4xH2O=>4xGRN" or "RIG:H2O"
    QString buildingTicker;
    QString name;            // e.g. "4xH2O=>4xGRN"
    double durationHours = 0.0;
    QVector<MaterialAmount> inputs;
    QVector<MaterialAmount> outputs;
};

struct BuildingInfo {
    QString ticker;
    QString name;
    int areaCost = 0;
    QString expertise;
    std::array<int, WorkforceCount> workforce{0, 0, 0, 0, 0};
    QVector<MaterialAmount> costs;
    QVector<RecipeInfo> recipes;
};

struct WorkforceNeed {
    int tier = Pioneer;
    QString ticker;
    double amountPer100 = 0.0;
    bool isLuxury = false;
    int luxurySlot = 0; // 0 = essential, 1 = luxury 1 (+1/11), 2 = luxury 2 (+2/13)
};

struct PlanetResource {
    QString materialId;
    QString ticker;       // resolved from MaterialId
    QString resourceType; // MINERAL, LIQUID, GASEOUS
    double factor = 0.0;  // 0.0 .. 1.0
};

struct PlanetInfo {
    QString naturalId;
    QString name;
    QString systemId;
    double fertility = -1.0; // -1.0 = infertile
    double gravity = 1.0;
    double temperature = 20.0;
    double pressure = 1.0;
    bool surface = true;     // true = rocky, false = gaseous
    QString activeCogc;      // e.g. "ADVERTISING_AGRICULTURE"
    qint64 cogcEndsMs = 0;
    QVector<PlanetResource> resources;
    QVector<MaterialAmount> coreBuildReqs;
    QHash<QString, double> productionFees; // category -> fee per order
    int jumpsToExchange = -1;
};

struct SiteBuilding {
    QString ticker;
    double condition = 1.0;
    qint64 lastRepairOrCreatedMs = 0;
    QVector<MaterialAmount> repairMaterials;
};

struct SiteInfo {
    QString planetId;
    QString planetName;
    QVector<SiteBuilding> buildings;
    QHash<QString, int> buildingCounts;
};

struct StorageItem {
    QString ticker;
    double amount = 0.0;
};

struct StorageInfo {
    QString id;
    QString name;
    QString type; // STORE, WAREHOUSE_STORE, SHIP_STORE, STL_FUEL_STORE, FTL_FUEL_STORE
    QString planetOrShip;
    QString addressableId;
    double weightCapacity = 0.0;
    double volumeCapacity = 0.0;
    QVector<StorageItem> items;
};

struct ProductionOrderInfo {
    bool active = false;
    double durationMs = 0.0;
    QVector<MaterialAmount> inputs;
    QVector<MaterialAmount> outputs;
};

struct ProductionLineInfo {
    QString planetId;
    QString type;
    int capacity = 0;
    double efficiency = 1.0;
    double condition = 1.0;
    int activeOrders = 0;
    int queuedOrders = 0;
    QHash<QString, double> queuedInputs; // ticker -> total amount needed by unstarted queued orders
    QHash<QString, double> dailyInputs;  // ticker -> live daily input consumption across line orders
    QHash<QString, double> dailyOutputs; // ticker -> live daily output production across line orders
    QVector<ProductionOrderInfo> orders;
};

struct ShipInfo {
    QString shipId;
    QString registration;
    QString name;
    QString storeId;
    QString stlFuelStoreId;
    QString ftlFuelStoreId;
    QString location;
    bool inFlight = false;
    QString destination;
    qint64 arrivalMs = 0;
    double stlFuel = 0.0;
    double ftlFuel = 0.0;
    double weightCapacity = 500.0;
    double volumeCapacity = 500.0;
    double stlFuelCapacity = 1500.0;
    double ftlFuelCapacity = 300.0;
    double operatingEmptyMass = 827.8;
    double shipVolume = 963.0;
    double stlFuelFlowRate = 0.015;
    QVector<MaterialAmount> cargoItems;
    double condition = 1.0;
    qint64 lastRepairOrCreatedMs = 0;
    QVector<MaterialAmount> repairMaterials;
};

struct ContractConditionInfo {
    int conditionIndex = 0;
    QString conditionId;
    QVector<int> dependencyIndices;
    QString type;           // DELIVERY, PROVISION, PAYMENT, PICKUP_SHIPMENT, DELIVERY_SHIPMENT, etc.
    QString party;          // PROVIDER or CUSTOMER
    QString status;         // PENDING, FULFILLED, PARTIALLY_FULFILLED, FAILED
    QString materialTicker; // optional material ticker
    int materialAmount = 0;
    int pickedUpAmount = 0;
    double amount = 0.0;    // currency amount for PAYMENT/LOAN
    QString currency;
    QString address;
    QString destination;
    double weight = 0.0;
    double volume = 0.0;
    qint64 deadlineMs = 0;
    qint64 deadlineDurationMs = 0;
};

struct ContractInfo {
    QString contractLocalId;
    QString name;
    QString preamble;
    QString party;          // PROVIDER or CUSTOMER (the player's role)
    QString status;         // OPEN, PARTIALLY_FULFILLED, FULFILLED, CANCELLED, TERMINATED, BREACHED, ...
    QString partnerName;
    QString partnerCode;
    qint64 dateMs = 0;
    qint64 dueDateMs = 0;
    QVector<ContractConditionInfo> conditions;
};

struct BurnRateRow {
    QString planetId;
    QString planetName;
    QString ticker;
    double dailyConsumption = 0.0;
    double stock = 0.0;
    double daysLeft = 0.0;
    bool essential = true;
};

struct CompanySnapshot {
    QString username;
    QString companyName;
    QString companyCode;
    QString tier;
    qint64 syncedAtMs = 0;
    QHash<QString, double> balances; // currency -> amount
    QVector<SiteInfo> sites;
    QVector<StorageInfo> storages;
    QVector<ProductionLineInfo> productionLines;
    QVector<ShipInfo> ships;
    QVector<ContractInfo> contracts;
    QVector<BurnRateRow> burnRows;
};

struct GameData {
    QHash<QString, MaterialInfo> materialsByTicker;
    QHash<QString, QString> tickerByMaterialId;
    QHash<QString, BuildingInfo> buildings;
    QHash<QString, QHash<QString, PriceInfo>> pricesByExchange; // exchange -> (ticker -> price)
    QVector<WorkforceNeed> workforceNeeds;
    QHash<QString, PlanetInfo> planetsById;

    double priceFor(const QString &ticker, const QString &exchange, const QString &mode) const {
        const auto exIt = pricesByExchange.constFind(exchange);
        if (exIt == pricesByExchange.constEnd())
            return 0.0;
        const auto pIt = exIt->constFind(ticker);
        if (pIt == exIt->constEnd())
            return 0.0;
        const PriceInfo &p = pIt.value();
        auto fallback = [&]() {
            if (p.avg > 0.0) return p.avg;
            if (p.ask > 0.0) return p.ask;
            if (p.bid > 0.0) return p.bid;
            if (p.mmSell > 0.0) return p.mmSell;
            return p.mmBuy;
        };
        if (mode == QStringLiteral("Ask"))
            return p.ask > 0.0 ? p.ask : fallback();
        if (mode == QStringLiteral("Bid"))
            return p.bid > 0.0 ? p.bid : fallback();
        if (mode == QStringLiteral("Mid")) {
            if (p.ask > 0.0 && p.bid > 0.0)
                return (p.ask + p.bid) * 0.5;
            return fallback();
        }
        // Avg
        return p.avg > 0.0 ? p.avg : fallback();
    }
};

struct RecipeAllocation {
    QString buildingTicker;
    QString recipeId;
    double share = 1.0; // relative weight or building-equivalents assigned to this recipe
};

struct BasePlan {
    QString id;
    QString name;
    QString planetId;
    bool activeInEmpire = true;
    bool syncLiveRecipes = false;
    int areaLimit = 500;
    QString cogcProgram = QStringLiteral("AUTO"); // "AUTO" uses planet active COGC, "NONE", or program name
    QHash<QString, int> experts;                  // expertise -> 0..5
    double corpBonusPct = 0.0;                    // optional extra % (e.g. Corp HQ / faction bonus)
    std::array<std::array<bool, 2>, WorkforceCount> luxuries{{
        {true, true}, {true, true}, {true, true}, {true, true}, {true, true}
    }};
    QMap<QString, int> buildings;                 // buildingTicker -> count (excluding CM)
    QVector<RecipeAllocation> recipes;
    QString notes;
};

struct GoalItem {
    QString id;
    QString phase;
    QString title;
    QString type; // "Area", "AIC", "AIC/d", "Expert", "Milestone", "Bases"
    double target = 0.0;
    double current = 0.0;
    bool autoLink = false; // auto-link current from live cash / cashflow / area / bases
    QString status = QStringLiteral("Not Started"); // Not Started, In Progress, Ready, Done
    QString notes;
    QString checkKey;      // optional Advisor key for live FIO condition verification on sync
    bool archived = false; // true once user acknowledges completion -> shown in Completed tab
    QString completedDate; // YYYY-MM-DD when acknowledged
};

struct DailyMetric {
    QString date; // YYYY-MM-DD
    double spendableAic = 0.0;
    double liquidationValue = 0.0;
    double dailyCashflow = 0.0;
    int areaUsed = 0;
    int pioneers = 0;
    double satisfactionPct = 100.0;
    QString activeCogc;
    QString notes;
};

struct HaulItem {
    QString ticker;
    double qty = 0.0;
};

struct ShoppingItem {
    QString ticker;
    double qty = 0.0;
    QString source = QStringLiteral("MANUAL"); // BURN, BUILD, FUEL, IMPORT, MKT, MANUAL
    int priority = 2; // 0=Fuel/Short, 1=Restock, 2=Build/Import/Manual
};

enum class FlightActionType {
    Load = 0,
    Unload,
    Buy,
    Sell,
    RefuelSf,
    RefuelFf
};

struct FlightAction {
    QString id;
    FlightActionType type = FlightActionType::Load;
    QString ticker;
    double qty = 0.0;
    double customWeight = 0.0;
    double customVolume = 0.0;
    QString note;
};

struct FlightStop {
    QString id;
    QString locationId;
    QString label;
    QString systemId;
    QString systemNaturalId;
    bool isStation = false;
    QString exchangeCode;
    QVector<FlightAction> actions;
    double overrideSf = -1.0;
    double overrideFf = -1.0;
};

struct FlightPlan {
    QString id;
    QString name;
    QString shipId;
    QString shipPreset = QStringLiteral("STARTER");
    bool useLiveShipState = true;
    double customWeightCap = 500.0;
    double customVolumeCap = 500.0;
    double customStlCap = 1500.0;
    double customFtlCap = 300.0;
    double customShipVolume = 963.0;
    double customOem = 827.8;
    double customStlFlow = 0.015;
    double startSf = 1500.0;
    double startFf = 300.0;
    QVector<FlightStop> stops;
};

struct AppSettings {
    QString fioUsername;
    QString fioApiKey;
    QString companyCode;
    QString homePlanet;
    QString exchange = QStringLiteral("AI1");
    QString buyMode = QStringLiteral("Ask");
    QString sellMode = QStringLiteral("Bid");
    double shipWeightCap = 500.0;
    double shipVolumeCap = 500.0;
    double roundTripSf = 252.0;
    double roundTripFf = 136.0;
    double uiZoom = 1.0;
    bool onboardingSeen = false;
    bool checkUpdatesOnLaunch = true;
    QString skippedUpdateVersion;
    QString lastSeenVersion;
    QHash<QString, QString> shipAliases; // ship registration -> custom display name
};

struct BuildingSimBreakdown {
    QString ticker;
    QString name;
    int count = 0;
    int totalArea = 0;
    double efficiency = 1.0;
    double revenuePerDay = 0.0;
    double inputCostPerDay = 0.0;
    double degradationPerDay = 0.0;
    double netProfitPerDay = 0.0;
    double capEx = 0.0;
};

struct MaterialIoRow {
    QString ticker;
    QString name;
    double producedPerDay = 0.0;
    double consumedPerDay = 0.0;
    double workforceBurnPerDay = 0.0;
    double netPerDay = 0.0; // produced - consumed - burn
    double unitPrice = 0.0;
    double netValuePerDay = 0.0;
    double weightPerDay = 0.0;
    double volumePerDay = 0.0;
};

struct ShoppingListRow {
    QString ticker;
    QString name;
    int needed = 0;
    int inStock = 0;
    int toBuy = 0;
    double unitAsk = 0.0;
    double totalCost = 0.0;
    double weight = 0.0;
    double volume = 0.0;
};

struct SimulationResult {
    QString planId;
    QString planName;
    QString planetId;
    QString planetName;
    int areaUsed = 0;       // includes 25 for CM
    int areaLimit = 500;
    QString activeCogc;
    double fertilityEff = 0.0;

    std::array<int, WorkforceCount> workforceRequired{0, 0, 0, 0, 0};
    std::array<int, WorkforceCount> workforceCapacity{0, 0, 0, 0, 0};
    std::array<double, WorkforceCount> workforceSatisfaction{1.0, 1.0, 1.0, 1.0, 1.0};

    double dailyRevenue = 0.0;
    double dailyInputCost = 0.0;
    double dailyWorkforceCost = 0.0;
    double dailyDegradationCost = 0.0;
    double dailyProductionFees = 0.0;
    double dailyNetProfit = 0.0;
    double profitPerArea = 0.0;
    double totalCapEx = 0.0;
    double paybackDays = 0.0;

    double exportWeightPerDay = 0.0;
    double exportVolumePerDay = 0.0;
    double importWeightPerDay = 0.0;
    double importVolumePerDay = 0.0;

    QVector<BuildingSimBreakdown> buildings;
    QVector<MaterialIoRow> materialIo;
    QVector<ShoppingListRow> shoppingList;
    double shoppingTotalCost = 0.0;
    double shoppingTotalWeight = 0.0;
    double shoppingTotalVolume = 0.0;
    double shoppingShipLoads = 0.0;
};

} // namespace prun
