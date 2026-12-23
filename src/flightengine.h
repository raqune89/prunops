#pragma once

#include "galaxyindex.h"
#include "models.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

namespace prun {

struct ResolvedShipSpec {
    QString id;
    QString label;
    bool isLiveShip = false;
    double weightCapacity = 500.0;
    double volumeCapacity = 500.0;
    double stlFuelCapacity = 1500.0;
    double ftlFuelCapacity = 300.0;
    double operatingEmptyMass = 827.8;
    double shipVolume = 963.0;
    double stlFuelFlowRate = 0.015;
    double startSf = 1500.0;
    double startFf = 300.0;
    QVector<MaterialAmount> startCargo;
    QString liveLocation;
};

struct FlightCargoRow {
    QString ticker;
    double qty = 0.0;
    double unitWeight = 0.0;
    double unitVolume = 0.0;
    double totalWeight = 0.0;
    double totalVolume = 0.0;
    double holdPct = 0.0;
};

struct FlightActionResult {
    QString id;
    FlightActionType type = FlightActionType::Load;
    QString ticker;
    double qty = 0.0;
    double executedQty = 0.0;
    double weight = 0.0;
    double volume = 0.0;
    double cashDelta = 0.0;
    QString warning;
    QString note;
};

struct FlightStopResult {
    int stopIndex = 0;
    QString id;
    QString locationId;
    QString label;
    QString systemId;
    QString systemNaturalId;
    bool isStation = false;
    QString exchangeCode;
    bool hasBaseStore = false;
    double sfBefore = 0.0;
    double ffBefore = 0.0;
    double sfAfter = 0.0;
    double ffAfter = 0.0;
    double cashBefore = 0.0;
    double cashAfter = 0.0;
    double weightAfter = 0.0;
    double volumeAfter = 0.0;
    double holdPctAfter = 0.0;
    bool overweight = false;
    bool overVolume = false;
    QStringList alerts;
    QStringList stockWarnings;
    QVector<FlightActionResult> actions;
    QVector<FlightCargoRow> cargoAfter;
};

struct FlightLegResult {
    int legIndex = 0;
    int fromStopIndex = 0;
    int toStopIndex = 0;
    bool reachable = false;
    bool sameSystem = false;
    int jumpCount = 0;
    double totalParsecs = 0.0;
    QStringList systemIds;
    QStringList systemNaturalIds;
    QVector<double> hopParsecs;
    double autoSf = 0.0;
    double autoFf = 0.0;
    double sfBurn = 0.0;
    double ffBurn = 0.0;
    bool sfOverridden = false;
    bool ffOverridden = false;
    double sfBefore = 0.0;
    double ffBefore = 0.0;
    double sfAfter = 0.0;
    double ffAfter = 0.0;
    double weightCarried = 0.0;
    double volumeCarried = 0.0;
    double holdPct = 0.0;
    double fuelCost = 0.0;
    QString status = QStringLiteral("CLEAR"); // CLEAR, TIGHT, BLOCKED
    QString statusTone = QStringLiteral("green");
    QStringList alerts;
};

struct FlightSimResult {
    ResolvedShipSpec ship;
    QString status = QStringLiteral("EMPTY"); // EMPTY, CLEAR, TIGHT, BLOCKED
    QString statusTone = QStringLiteral("muted");
    QString firstAlert;
    double startCash = 0.0;
    double endCash = 0.0;
    double totalBuyCost = 0.0;
    double totalSellRevenue = 0.0;
    double totalSfBurn = 0.0;
    double totalFfBurn = 0.0;
    double totalFuelCost = 0.0;
    double netCashFlow = 0.0;
    double peakWeight = 0.0;
    double peakVolume = 0.0;
    double peakHoldPct = 0.0;
    int bottleneckLegIndex = -1;
    int totalJumps = 0;
    double totalParsecs = 0.0;
    QVector<FlightStopResult> stops;
    QVector<FlightLegResult> legs;
};

struct RefuelNeeded {
    double sfNeeded = 0.0;
    double ffNeeded = 0.0;
    double sfAddable = 0.0;
    double ffAddable = 0.0;
    bool cappedByTank = false;
    bool needsIntermediateRefuel = false;
};

struct OptimizeRouteOptions {
    int startStopIndex = 0;
    int endStopIndex = -1;       // -1 = open-ended (unless returnToStart is true)
    bool returnToStart = false;  // if true & endStopIndex < 0, append return stop matching start
    bool minimizeJumps = false;  // false = minimize parsec/FF distance, true = minimize jump count
    bool respectCargoOrder = true; // keep LOAD/BUY stops before matching UNLOAD/SELL stops
};

struct OptimizeRouteResult {
    bool valid = false;
    bool improved = false;
    bool appendReturnStop = false;
    QVector<int> orderedStopIndices;
    QStringList orderedLabels;
    int oldJumps = 0;
    double oldParsecs = 0.0;
    double oldFf = 0.0;
    int newJumps = 0;
    double newParsecs = 0.0;
    double newFf = 0.0;
    QString message;
};

class FlightEngine {
public:
    static QString actionTypeToString(FlightActionType t);
    static FlightActionType actionTypeFromString(const QString &s);

    static ResolvedShipSpec resolveShip(const FlightPlan &plan, const CompanySnapshot &company);
    static FlightSimResult simulate(const FlightPlan &plan, const GameData &gameData,
                                    const GalaxyIndex &galaxy, const CompanySnapshot &company,
                                    const AppSettings &settings, const QString &currencyCode);

    static RefuelNeeded computeRefuelNeeded(const FlightSimResult &sim, int stopIndex);

    static OptimizeRouteResult optimizeRoute(const FlightPlan &plan,
                                             const OptimizeRouteOptions &opts,
                                             const GameData &gameData,
                                             const GalaxyIndex &galaxy,
                                             const CompanySnapshot &company,
                                             const AppSettings &settings,
                                             const QString &currencyCode);
    static void applyOptimizedOrder(FlightPlan &plan, const OptimizeRouteResult &res);

    static FlightPlan convertQuickTripToFlight(const QVector<HaulItem> &haul,
                                               const QVector<ShoppingItem> &shopping,
                                               const CompanySnapshot &company,
                                               const GalaxyIndex &galaxy,
                                               const GameData &gameData,
                                               const AppSettings &settings);

    static bool appendContractStops(FlightPlan &plan, const ContractInfo &contract,
                                    const GalaxyIndex &galaxy, const CompanySnapshot &company,
                                    const GameData &gameData);

    static QString makeId(const QString &prefix);
};

} // namespace prun
