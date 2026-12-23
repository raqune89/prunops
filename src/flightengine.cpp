#include "flightengine.h"

#include <QUuid>
#include <algorithm>
#include <cmath>
#include <functional>

namespace prun {

namespace {

struct CargoEntry {
    QString ticker;
    double qty = 0.0;
    double unitWeight = 0.0;
    double unitVolume = 0.0;
};

void lookupMaterialMetrics(const QString &ticker, const GameData &gameData,
                           double customW, double customV,
                           double &outUnitW, double &outUnitV) {
    if (customW > 0.0 || customV > 0.0) {
        outUnitW = std::max(0.0, customW);
        outUnitV = std::max(0.0, customV);
        return;
    }
    const auto it = gameData.materialsByTicker.constFind(ticker.toUpper());
    if (it != gameData.materialsByTicker.constEnd()) {
        outUnitW = it->weight;
        outUnitV = it->volume;
    } else {
        outUnitW = 0.0;
        outUnitV = 0.0;
    }
}

QHash<QString, double> baseStoreStockForLocation(const CompanySnapshot &company,
                                                 const QString &locationId,
                                                 const QString &label) {
    QHash<QString, double> stock;
    if (locationId.isEmpty() && label.isEmpty())
        return stock;

    QString targetPlanetId;
    for (const auto &site : company.sites) {
        if (site.planetId.compare(locationId, Qt::CaseInsensitive) == 0
            || (!site.planetName.isEmpty() && label.contains(site.planetName, Qt::CaseInsensitive))) {
            targetPlanetId = site.planetId;
            break;
        }
    }

    for (const auto &st : company.storages) {
        if (st.type != QStringLiteral("STORE") && st.type != QStringLiteral("WAREHOUSE_STORE"))
            continue;
        bool match = false;
        if (!targetPlanetId.isEmpty() && st.type == QStringLiteral("STORE")) {
            if (st.name.compare(targetPlanetId, Qt::CaseInsensitive) == 0
                || st.planetOrShip.compare(targetPlanetId, Qt::CaseInsensitive) == 0
                || (company.sites.size() == 1 && st.name.isEmpty())) {
                match = true;
            }
        }
        if (!match && !st.name.isEmpty()
            && (st.name.compare(locationId, Qt::CaseInsensitive) == 0
                || label.contains(st.name, Qt::CaseInsensitive))) {
            match = true;
        }
        if (match) {
            for (const auto &it : st.items)
                stock[it.ticker.toUpper()] += it.amount;
        }
    }
    return stock;
}

} // namespace

QString FlightEngine::makeId(const QString &prefix) {
    return prefix + QStringLiteral("_") + QUuid::createUuid().toString(QUuid::Id128).left(8);
}

QString FlightEngine::actionTypeToString(FlightActionType t) {
    switch (t) {
    case FlightActionType::Load: return QStringLiteral("LOAD");
    case FlightActionType::Unload: return QStringLiteral("UNLOAD");
    case FlightActionType::Buy: return QStringLiteral("BUY");
    case FlightActionType::Sell: return QStringLiteral("SELL");
    case FlightActionType::RefuelSf: return QStringLiteral("REFUEL_SF");
    case FlightActionType::RefuelFf: return QStringLiteral("REFUEL_FF");
    }
    return QStringLiteral("LOAD");
}

FlightActionType FlightEngine::actionTypeFromString(const QString &s) {
    const QString u = s.trimmed().toUpper();
    if (u == QStringLiteral("UNLOAD") || u == QStringLiteral("DROP")) return FlightActionType::Unload;
    if (u == QStringLiteral("BUY")) return FlightActionType::Buy;
    if (u == QStringLiteral("SELL")) return FlightActionType::Sell;
    if (u == QStringLiteral("REFUEL_SF") || u == QStringLiteral("SF")) return FlightActionType::RefuelSf;
    if (u == QStringLiteral("REFUEL_FF") || u == QStringLiteral("FF")) return FlightActionType::RefuelFf;
    return FlightActionType::Load;
}

ResolvedShipSpec FlightEngine::resolveShip(const FlightPlan &plan, const CompanySnapshot &company) {
    ResolvedShipSpec spec;
    if (!plan.shipId.isEmpty()) {
        for (const auto &sh : company.ships) {
            if (sh.shipId == plan.shipId || sh.registration == plan.shipId) {
                spec.id = sh.shipId;
                spec.label = sh.name.isEmpty() ? sh.registration : QStringLiteral("%1 (%2)").arg(sh.name, sh.registration);
                spec.isLiveShip = true;
                spec.weightCapacity = sh.weightCapacity > 0.0 ? sh.weightCapacity : 500.0;
                spec.volumeCapacity = sh.volumeCapacity > 0.0 ? sh.volumeCapacity : 500.0;
                spec.stlFuelCapacity = sh.stlFuelCapacity > 0.0 ? sh.stlFuelCapacity : 1500.0;
                spec.ftlFuelCapacity = sh.ftlFuelCapacity > 0.0 ? sh.ftlFuelCapacity : 300.0;
                spec.operatingEmptyMass = sh.operatingEmptyMass > 0.0 ? sh.operatingEmptyMass : 827.8;
                spec.shipVolume = sh.shipVolume > 0.0 ? sh.shipVolume : 963.0;
                spec.stlFuelFlowRate = sh.stlFuelFlowRate > 0.0 ? sh.stlFuelFlowRate : 0.015;
                spec.liveLocation = sh.inFlight && !sh.destination.isEmpty() ? sh.destination : sh.location;
                if (plan.useLiveShipState) {
                    spec.startSf = std::clamp(sh.stlFuel, 0.0, spec.stlFuelCapacity);
                    spec.startFf = std::clamp(sh.ftlFuel, 0.0, spec.ftlFuelCapacity);
                    spec.startCargo = sh.cargoItems;
                } else {
                    spec.startSf = std::clamp(plan.startSf, 0.0, spec.stlFuelCapacity);
                    spec.startFf = std::clamp(plan.startFf, 0.0, spec.ftlFuelCapacity);
                }
                return spec;
            }
        }
    }

    const QString preset = plan.shipPreset.trimmed().toUpper();
    spec.id = preset.isEmpty() ? QStringLiteral("STARTER") : preset;
    if (preset == QStringLiteral("WCB")) {
        spec.label = QStringLiteral("WCB (1000t / 1000m³)");
        spec.weightCapacity = 1000.0;
        spec.volumeCapacity = 1000.0;
        spec.stlFuelCapacity = 2000.0;
        spec.ftlFuelCapacity = 400.0;
        spec.operatingEmptyMass = 1100.0;
        spec.shipVolume = 1400.0;
        spec.stlFuelFlowRate = 0.020;
    } else if (preset == QStringLiteral("VCB")) {
        spec.label = QStringLiteral("VCB (2000t / 1000m³)");
        spec.weightCapacity = 2000.0;
        spec.volumeCapacity = 1000.0;
        spec.stlFuelCapacity = 2500.0;
        spec.ftlFuelCapacity = 500.0;
        spec.operatingEmptyMass = 1400.0;
        spec.shipVolume = 1800.0;
        spec.stlFuelFlowRate = 0.024;
    } else if (preset == QStringLiteral("LCB")) {
        spec.label = QStringLiteral("LCB (3000t / 1000m³)");
        spec.weightCapacity = 3000.0;
        spec.volumeCapacity = 1000.0;
        spec.stlFuelCapacity = 3000.0;
        spec.ftlFuelCapacity = 600.0;
        spec.operatingEmptyMass = 1800.0;
        spec.shipVolume = 2200.0;
        spec.stlFuelFlowRate = 0.028;
    } else if (preset == QStringLiteral("CUSTOM")) {
        spec.label = QStringLiteral("Custom Ship");
        spec.weightCapacity = std::max(1.0, plan.customWeightCap);
        spec.volumeCapacity = std::max(1.0, plan.customVolumeCap);
        spec.stlFuelCapacity = std::max(1.0, plan.customStlCap);
        spec.ftlFuelCapacity = std::max(1.0, plan.customFtlCap);
        spec.operatingEmptyMass = std::max(10.0, plan.customOem);
        spec.shipVolume = std::max(10.0, plan.customShipVolume);
        spec.stlFuelFlowRate = std::max(0.001, plan.customStlFlow);
    } else {
        spec.label = QStringLiteral("Starter (500t / 500m³)");
        spec.weightCapacity = 500.0;
        spec.volumeCapacity = 500.0;
        spec.stlFuelCapacity = 1500.0;
        spec.ftlFuelCapacity = 300.0;
        spec.operatingEmptyMass = 827.8;
        spec.shipVolume = 963.0;
        spec.stlFuelFlowRate = 0.015;
    }
    spec.startSf = std::clamp(plan.startSf, 0.0, spec.stlFuelCapacity);
    spec.startFf = std::clamp(plan.startFf, 0.0, spec.ftlFuelCapacity);
    return spec;
}

FlightSimResult FlightEngine::simulate(const FlightPlan &plan, const GameData &gameData,
                                       const GalaxyIndex &galaxy, const CompanySnapshot &company,
                                       const AppSettings &settings, const QString &currencyCode) {
    FlightSimResult sim;
    sim.ship = resolveShip(plan, company);
    sim.startCash = company.balances.value(currencyCode, 0.0);
    sim.endCash = sim.startCash;

    if (plan.stops.isEmpty())
        return sim;

    const double sfPrice = gameData.priceFor(QStringLiteral("SF"), settings.exchange, settings.buyMode);
    const double ffPrice = gameData.priceFor(QStringLiteral("FF"), settings.exchange, settings.buyMode);

    QHash<QString, CargoEntry> cargo;
    for (const auto &it : sim.ship.startCargo) {
        if (it.amount <= 0.0)
            continue;
        double uw = 0.0, uv = 0.0;
        lookupMaterialMetrics(it.ticker, gameData, 0.0, 0.0, uw, uv);
        auto &e = cargo[it.ticker.toUpper()];
        e.ticker = it.ticker.toUpper();
        e.qty += it.amount;
        e.unitWeight = uw;
        e.unitVolume = uv;
    }

    double sf = sim.ship.startSf;
    double ff = sim.ship.startFf;
    double cash = sim.startCash;

    QVector<ResolvedLocation> resolvedStops;
    resolvedStops.reserve(plan.stops.size());
    for (const auto &st : plan.stops) {
        ResolvedLocation rl = galaxy.resolveLocation(st.locationId.isEmpty() ? st.label : st.locationId, company, gameData);
        if (!rl.valid && !st.systemId.isEmpty()) {
            rl.locationId = st.locationId;
            rl.label = st.label;
            rl.systemId = st.systemId;
            rl.systemNaturalId = st.systemNaturalId;
            rl.isStation = st.isStation;
            rl.exchangeCode = st.exchangeCode;
            rl.valid = true;
        }
        resolvedStops.push_back(rl);
    }

    bool anyBlocked = false;
    bool anyTight = false;

    for (int i = 0; i < plan.stops.size(); ++i) {
        const FlightStop &st = plan.stops[i];
        const ResolvedLocation &rl = resolvedStops[i];

        FlightStopResult sr;
        sr.stopIndex = i;
        sr.id = st.id;
        sr.locationId = rl.valid ? rl.locationId : st.locationId;
        sr.label = !st.label.isEmpty() ? st.label : rl.label;
        sr.systemId = rl.valid ? rl.systemId : st.systemId;
        sr.systemNaturalId = rl.valid ? rl.systemNaturalId : st.systemNaturalId;
        sr.isStation = rl.valid ? rl.isStation : st.isStation;
        sr.exchangeCode = !rl.exchangeCode.isEmpty() ? rl.exchangeCode : st.exchangeCode;
        sr.sfBefore = sf;
        sr.ffBefore = ff;
        sr.cashBefore = cash;

        const QString stopCx = !sr.exchangeCode.isEmpty() ? sr.exchangeCode : settings.exchange;
        const QHash<QString, double> baseStock = baseStoreStockForLocation(company, sr.locationId, sr.label);
        sr.hasBaseStore = !baseStock.isEmpty();
        QHash<QString, double> loadedFromBase;

        for (const auto &act : st.actions) {
            FlightActionResult ar;
            ar.id = act.id;
            ar.type = act.type;
            ar.ticker = act.ticker.trimmed().toUpper();
            ar.qty = std::max(0.0, act.qty);
            ar.executedQty = ar.qty;
            ar.note = act.note;

            double uw = 0.0, uv = 0.0;
            lookupMaterialMetrics(ar.ticker, gameData, act.customWeight, act.customVolume, uw, uv);
            ar.weight = ar.qty * uw;
            ar.volume = ar.qty * uv;

            if (act.type == FlightActionType::Load) {
                auto &e = cargo[ar.ticker];
                e.ticker = ar.ticker;
                e.qty += ar.qty;
                e.unitWeight = uw;
                e.unitVolume = uv;
                loadedFromBase[ar.ticker] += ar.qty;
            } else if (act.type == FlightActionType::Unload) {
                auto &e = cargo[ar.ticker];
                if (ar.qty > e.qty + 1e-6) {
                    ar.warning = QStringLiteral("Short %1 %2 on board").arg(std::ceil(ar.qty - e.qty)).arg(ar.ticker);
                    sr.alerts << QStringLiteral("Stop %1: %2").arg(i + 1).arg(ar.warning);
                    anyBlocked = true;
                    ar.executedQty = std::max(0.0, e.qty);
                    e.qty = 0.0;
                } else {
                    e.qty = std::max(0.0, e.qty - ar.qty);
                }
                if (e.qty <= 1e-6)
                    cargo.remove(ar.ticker);
            } else if (act.type == FlightActionType::Buy) {
                auto &e = cargo[ar.ticker];
                e.ticker = ar.ticker;
                e.qty += ar.qty;
                e.unitWeight = uw;
                e.unitVolume = uv;
                const double unitP = gameData.priceFor(ar.ticker, stopCx, settings.buyMode);
                const double cost = ar.qty * unitP;
                ar.cashDelta = -cost;
                cash -= cost;
                sim.totalBuyCost += cost;
            } else if (act.type == FlightActionType::Sell) {
                auto &e = cargo[ar.ticker];
                if (ar.qty > e.qty + 1e-6) {
                    ar.warning = QStringLiteral("Short %1 %2 on board").arg(std::ceil(ar.qty - e.qty)).arg(ar.ticker);
                    sr.alerts << QStringLiteral("Stop %1: %2").arg(i + 1).arg(ar.warning);
                    anyBlocked = true;
                    ar.executedQty = std::max(0.0, e.qty);
                    e.qty = 0.0;
                } else {
                    e.qty = std::max(0.0, e.qty - ar.qty);
                }
                if (e.qty <= 1e-6)
                    cargo.remove(ar.ticker);
                const double unitP = gameData.priceFor(ar.ticker, stopCx, settings.sellMode);
                const double rev = ar.executedQty * unitP;
                ar.cashDelta = rev;
                cash += rev;
                sim.totalSellRevenue += rev;
            } else if (act.type == FlightActionType::RefuelSf) {
                const double headroom = std::max(0.0, sim.ship.stlFuelCapacity - sf);
                if (ar.qty > headroom + 1e-6) {
                    ar.warning = QStringLiteral("SF tank capped at %1").arg(qRound(sim.ship.stlFuelCapacity));
                    sr.stockWarnings << ar.warning;
                    anyTight = true;
                    ar.executedQty = headroom;
                }
                sf += ar.executedQty;
                if (sr.isStation && !sr.exchangeCode.isEmpty()) {
                    const double unitP = gameData.priceFor(QStringLiteral("SF"), stopCx, settings.buyMode);
                    const double cost = ar.executedQty * unitP;
                    ar.cashDelta = -cost;
                    cash -= cost;
                    sim.totalBuyCost += cost;
                }
            } else if (act.type == FlightActionType::RefuelFf) {
                const double headroom = std::max(0.0, sim.ship.ftlFuelCapacity - ff);
                if (ar.qty > headroom + 1e-6) {
                    ar.warning = QStringLiteral("FF tank capped at %1").arg(qRound(sim.ship.ftlFuelCapacity));
                    sr.stockWarnings << ar.warning;
                    anyTight = true;
                    ar.executedQty = headroom;
                }
                ff += ar.executedQty;
                if (sr.isStation && !sr.exchangeCode.isEmpty()) {
                    const double unitP = gameData.priceFor(QStringLiteral("FF"), stopCx, settings.buyMode);
                    const double cost = ar.executedQty * unitP;
                    ar.cashDelta = -cost;
                    cash -= cost;
                    sim.totalBuyCost += cost;
                }
            }

            sr.actions.push_back(ar);
        }

        // Base stock reality check for LOAD actions at owned bases/warehouses
        if (sr.hasBaseStore) {
            for (auto it = loadedFromBase.constBegin(); it != loadedFromBase.constEnd(); ++it) {
                const double avail = baseStock.value(it.key(), 0.0);
                if (it.value() > avail + 1e-6) {
                    sr.stockWarnings << QStringLiteral("Only %1 %2 in %3 store")
                                            .arg(qRound(avail)).arg(it.key(), sr.label);
                    anyTight = true;
                }
            }
        }

        // Compute departing hold load
        double departW = 0.0;
        double departV = 0.0;
        for (auto it = cargo.constBegin(); it != cargo.constEnd(); ++it) {
            const auto &e = it.value();
            if (e.qty <= 1e-6)
                continue;
            FlightCargoRow row;
            row.ticker = e.ticker;
            row.qty = e.qty;
            row.unitWeight = e.unitWeight;
            row.unitVolume = e.unitVolume;
            row.totalWeight = e.qty * e.unitWeight;
            row.totalVolume = e.qty * e.unitVolume;
            row.holdPct = std::max(row.totalWeight / std::max(1.0, sim.ship.weightCapacity),
                                   row.totalVolume / std::max(1.0, sim.ship.volumeCapacity)) * 100.0;
            departW += row.totalWeight;
            departV += row.totalVolume;
            sr.cargoAfter.push_back(row);
        }
        std::sort(sr.cargoAfter.begin(), sr.cargoAfter.end(), [](const FlightCargoRow &a, const FlightCargoRow &b) {
            if (std::abs(a.totalWeight - b.totalWeight) > 1e-6)
                return a.totalWeight > b.totalWeight;
            return a.ticker < b.ticker;
        });

        sr.weightAfter = departW;
        sr.volumeAfter = departV;
        sr.holdPctAfter = std::max(departW / std::max(1.0, sim.ship.weightCapacity),
                                   departV / std::max(1.0, sim.ship.volumeCapacity)) * 100.0;
        sr.overweight = departW > sim.ship.weightCapacity + 1e-6;
        sr.overVolume = departV > sim.ship.volumeCapacity + 1e-6;
        if (sr.overweight) {
            sr.alerts << QStringLiteral("Stop %1: Overweight %2/%3t")
                             .arg(i + 1).arg(QString::number(departW, 'f', 1)).arg(qRound(sim.ship.weightCapacity));
            anyBlocked = true;
        }
        if (sr.overVolume) {
            sr.alerts << QStringLiteral("Stop %1: Over-volume %2/%3m³")
                             .arg(i + 1).arg(QString::number(departV, 'f', 1)).arg(qRound(sim.ship.volumeCapacity));
            anyBlocked = true;
        }
        if (cash < -1e-6) {
            sr.alerts << QStringLiteral("Stop %1: Cash short %2").arg(i + 1).arg(qRound(-cash));
            anyBlocked = true;
        }

        sr.sfAfter = sf;
        sr.ffAfter = ff;
        sr.cashAfter = cash;
        sim.stops.push_back(sr);

        if (sr.weightAfter > sim.peakWeight) sim.peakWeight = sr.weightAfter;
        if (sr.volumeAfter > sim.peakVolume) sim.peakVolume = sr.volumeAfter;
        if (sr.holdPctAfter > sim.peakHoldPct) {
            sim.peakHoldPct = sr.holdPctAfter;
            sim.bottleneckLegIndex = (i + 1 < plan.stops.size()) ? i : std::max(0, i - 1);
        }

        // Simulate leg i -> i + 1
        if (i + 1 < plan.stops.size()) {
            const ResolvedLocation &nextRl = resolvedStops[i + 1];
            FlightLegResult leg;
            leg.legIndex = i;
            leg.fromStopIndex = i;
            leg.toStopIndex = i + 1;
            leg.weightCarried = departW;
            leg.volumeCarried = departV;
            leg.holdPct = sr.holdPctAfter;
            leg.sfBefore = sf;
            leg.ffBefore = ff;

            const RouteResult rr = galaxy.findRoute(rl.systemId, nextRl.systemId);
            leg.reachable = rr.reachable;
            leg.sameSystem = rr.sameSystem;
            leg.jumpCount = rr.jumpCount;
            leg.totalParsecs = rr.totalParsecs;
            leg.systemIds = rr.systemIds;
            leg.systemNaturalIds = rr.systemNaturalIds;
            leg.hopParsecs = rr.hopParsecs;

            if (!rr.reachable) {
                leg.alerts << QStringLiteral("Unroutable leg");
                anyBlocked = true;
            } else {
                // FTL fuel calibrated directly against live FIO flight segments: round(pc * shipVol / 208.5)
                double autoFf = 0.0;
                if (!rr.sameSystem) {
                    for (double hopPc : rr.hopParsecs)
                        autoFf += std::max(1.0, std::round(hopPc * sim.ship.shipVolume / 208.5));
                }
                // STL fuel calibrated by mass factor & takeoff/landing gravity
                const double totalMass = sim.ship.operatingEmptyMass + departW + sf * 0.06 + ff * 0.05;
                const double massFactor = std::max(0.5, totalMass / 1000.0) * (sim.ship.stlFuelFlowRate / 0.015);
                const double takeoffSf = rl.isStation ? 0.0 : std::round(36.0 * std::clamp(rl.gravity, 0.4, 2.5) * massFactor);
                const double transitSf = rr.sameSystem ? std::round(48.0 * massFactor) : std::round(82.0 * massFactor);
                const double landingSf = nextRl.isStation ? 0.0 : std::round(30.0 * std::clamp(nextRl.gravity, 0.4, 2.5) * massFactor);
                leg.autoSf = takeoffSf + transitSf + landingSf;
                leg.autoFf = autoFf;
            }

            leg.sfOverridden = st.overrideSf >= 0.0;
            leg.ffOverridden = st.overrideFf >= 0.0;
            leg.sfBurn = leg.sfOverridden ? st.overrideSf : leg.autoSf;
            leg.ffBurn = leg.ffOverridden ? st.overrideFf : leg.autoFf;

            sf -= leg.sfBurn;
            ff -= leg.ffBurn;
            leg.sfAfter = sf;
            leg.ffAfter = ff;
            leg.fuelCost = leg.sfBurn * sfPrice + leg.ffBurn * ffPrice;

            bool legBlocked = !leg.reachable || sr.overweight || sr.overVolume;
            bool legTight = sr.holdPctAfter > 90.0 && !sr.overweight && !sr.overVolume;
            if (leg.sfAfter < -1e-6) {
                leg.alerts << QStringLiteral("Short %1 SF").arg(std::ceil(-leg.sfAfter));
                legBlocked = true;
            } else if (leg.sfAfter < sim.ship.stlFuelCapacity * 0.15) {
                leg.alerts << QStringLiteral("Low SF (%1 left)").arg(qRound(leg.sfAfter));
                legTight = true;
            }
            if (leg.ffAfter < -1e-6) {
                leg.alerts << QStringLiteral("Short %1 FF").arg(std::ceil(-leg.ffAfter));
                legBlocked = true;
            } else if (leg.ffAfter < sim.ship.ftlFuelCapacity * 0.15) {
                leg.alerts << QStringLiteral("Low FF (%1 left)").arg(qRound(leg.ffAfter));
                legTight = true;
            }

            if (legBlocked) {
                leg.status = QStringLiteral("BLOCKED");
                leg.statusTone = QStringLiteral("red");
                anyBlocked = true;
            } else if (legTight) {
                leg.status = QStringLiteral("TIGHT");
                leg.statusTone = QStringLiteral("yellow");
                anyTight = true;
            }

            sim.totalSfBurn += leg.sfBurn;
            sim.totalFfBurn += leg.ffBurn;
            sim.totalFuelCost += leg.fuelCost;
            sim.totalJumps += leg.jumpCount;
            sim.totalParsecs += leg.totalParsecs;
            sim.legs.push_back(leg);
        }
    }

    sim.endCash = cash;
    sim.netCashFlow = (sim.totalSellRevenue - sim.totalBuyCost) - sim.totalFuelCost;

    if (anyBlocked) {
        sim.status = QStringLiteral("BLOCKED");
        sim.statusTone = QStringLiteral("red");
    } else if (anyTight) {
        sim.status = QStringLiteral("TIGHT");
        sim.statusTone = QStringLiteral("yellow");
    } else {
        sim.status = QStringLiteral("CLEAR");
        sim.statusTone = QStringLiteral("green");
    }

    for (const auto &s : sim.stops) {
        if (!s.alerts.isEmpty()) {
            sim.firstAlert = s.alerts.first();
            break;
        }
    }
    if (sim.firstAlert.isEmpty()) {
        for (const auto &l : sim.legs) {
            if (!l.alerts.isEmpty()) {
                sim.firstAlert = QStringLiteral("Leg %1: %2").arg(l.legIndex + 1).arg(l.alerts.first());
                break;
            }
        }
    }
    if (sim.firstAlert.isEmpty()) {
        for (const auto &s : sim.stops) {
            if (!s.stockWarnings.isEmpty()) {
                sim.firstAlert = s.stockWarnings.first();
                break;
            }
        }
    }

    return sim;
}

RefuelNeeded FlightEngine::computeRefuelNeeded(const FlightSimResult &sim, int stopIndex) {
    RefuelNeeded r;
    if (stopIndex < 0 || stopIndex >= sim.stops.size())
        return r;
    double remSf = 0.0;
    double remFf = 0.0;
    for (int i = stopIndex; i < sim.legs.size(); ++i) {
        remSf += sim.legs[i].sfBurn;
        remFf += sim.legs[i].ffBurn;
    }
    const double curSf = sim.stops[stopIndex].sfAfter;
    const double curFf = sim.stops[stopIndex].ffAfter;
    r.sfNeeded = std::max(0.0, std::ceil(remSf - curSf));
    r.ffNeeded = std::max(0.0, std::ceil(remFf - curFf));
    const double maxSfAdd = std::max(0.0, sim.ship.stlFuelCapacity - curSf);
    const double maxFfAdd = std::max(0.0, sim.ship.ftlFuelCapacity - curFf);
    r.sfAddable = std::min(r.sfNeeded, maxSfAdd);
    r.ffAddable = std::min(r.ffNeeded, maxFfAdd);
    r.cappedByTank = (r.sfNeeded > maxSfAdd + 1e-6) || (r.ffNeeded > maxFfAdd + 1e-6);
    r.needsIntermediateRefuel = r.cappedByTank;
    return r;
}

FlightPlan FlightEngine::convertQuickTripToFlight(const QVector<HaulItem> &haul,
                                                  const QVector<ShoppingItem> &shopping,
                                                  const CompanySnapshot &company,
                                                  const GalaxyIndex &galaxy,
                                                  const GameData &gameData,
                                                  const AppSettings &settings) {
    FlightPlan fp;
    fp.id = makeId(QStringLiteral("flt"));
    fp.name = QStringLiteral("CX Quick Trip (%1)").arg(settings.exchange);
    if (!company.ships.isEmpty()) {
        fp.shipId = company.ships.first().shipId;
        fp.useLiveShipState = true;
    } else {
        fp.shipPreset = QStringLiteral("STARTER");
        fp.useLiveShipState = false;
    }

    const QString homeId = !settings.homePlanet.isEmpty()
                               ? settings.homePlanet
                               : (!company.sites.isEmpty() ? company.sites.first().planetId : QStringLiteral("ZV-896b"));
    const ResolvedLocation homeLoc = galaxy.resolveLocation(homeId, company, gameData);
    const ResolvedLocation cxLoc = galaxy.resolveLocation(settings.exchange, company, gameData);

    FlightStop s1;
    s1.id = makeId(QStringLiteral("stp"));
    s1.locationId = homeLoc.valid ? homeLoc.locationId : homeId;
    s1.label = homeLoc.valid ? homeLoc.label : homeId;
    s1.systemId = homeLoc.systemId;
    s1.systemNaturalId = homeLoc.systemNaturalId;
    for (const auto &h : haul) {
        if (h.qty > 0.0 && !h.ticker.isEmpty())
            s1.actions.push_back({makeId(QStringLiteral("act")), FlightActionType::Load, h.ticker.toUpper(), h.qty, 0.0, 0.0, QStringLiteral("Quick Trip Out")});
    }

    FlightStop s2;
    s2.id = makeId(QStringLiteral("stp"));
    s2.locationId = cxLoc.valid ? cxLoc.locationId : settings.exchange;
    s2.label = cxLoc.valid ? cxLoc.label : settings.exchange;
    s2.systemId = cxLoc.systemId;
    s2.systemNaturalId = cxLoc.systemNaturalId;
    s2.isStation = true;
    s2.exchangeCode = settings.exchange;
    for (const auto &h : haul) {
        if (h.qty > 0.0 && !h.ticker.isEmpty())
            s2.actions.push_back({makeId(QStringLiteral("act")), FlightActionType::Sell, h.ticker.toUpper(), h.qty, 0.0, 0.0, QStringLiteral("Quick Trip Out")});
    }
    for (const auto &sh : shopping) {
        if (sh.qty > 0.0 && !sh.ticker.isEmpty())
            s2.actions.push_back({makeId(QStringLiteral("act")), FlightActionType::Buy, sh.ticker.toUpper(), sh.qty, 0.0, 0.0, sh.source});
    }

    FlightStop s3;
    s3.id = makeId(QStringLiteral("stp"));
    s3.locationId = s1.locationId;
    s3.label = s1.label;
    s3.systemId = s1.systemId;
    s3.systemNaturalId = s1.systemNaturalId;
    for (const auto &sh : shopping) {
        if (sh.qty > 0.0 && !sh.ticker.isEmpty())
            s3.actions.push_back({makeId(QStringLiteral("act")), FlightActionType::Unload, sh.ticker.toUpper(), sh.qty, 0.0, 0.0, sh.source});
    }

    fp.stops.push_back(s1);
    fp.stops.push_back(s2);
    fp.stops.push_back(s3);
    return fp;
}

bool FlightEngine::appendContractStops(FlightPlan &plan, const ContractInfo &contract,
                                       const GalaxyIndex &galaxy, const CompanySnapshot &company,
                                       const GameData &gameData) {
    bool added = false;
    auto findOrAddStop = [&](const ResolvedLocation &rl, const QString &fallbackLabel) -> FlightStop & {
        const QString locId = rl.valid ? rl.locationId : fallbackLabel;
        if (!plan.stops.isEmpty() && plan.stops.last().locationId.compare(locId, Qt::CaseInsensitive) == 0)
            return plan.stops.last();
        FlightStop s;
        s.id = makeId(QStringLiteral("stp"));
        s.locationId = locId;
        s.label = rl.valid ? rl.label : fallbackLabel;
        s.systemId = rl.systemId;
        s.systemNaturalId = rl.systemNaturalId;
        s.isStation = rl.isStation;
        s.exchangeCode = rl.exchangeCode;
        plan.stops.push_back(s);
        return plan.stops.last();
    };

    const QString tag = QStringLiteral("Contract %1").arg(contract.contractLocalId);
    for (const auto &c : contract.conditions) {
        if (c.status == QStringLiteral("FULFILLED"))
            continue;
        if (c.type == QStringLiteral("PICKUP_SHIPMENT")) {
            const ResolvedLocation src = galaxy.resolveLocation(c.address, company, gameData);
            FlightStop &pickup = findOrAddStop(src, c.address);
            pickup.actions.push_back({makeId(QStringLiteral("act")), FlightActionType::Load,
                                      QStringLiteral("SHIPMENT"), 1.0, c.weight, c.volume, tag});
            added = true;
        } else if (c.type == QStringLiteral("DELIVERY_SHIPMENT")) {
            const ResolvedLocation dst = galaxy.resolveLocation(c.destination, company, gameData);
            FlightStop &drop = findOrAddStop(dst, c.destination);
            drop.actions.push_back({makeId(QStringLiteral("act")), FlightActionType::Unload,
                                    QStringLiteral("SHIPMENT"), 1.0, c.weight, c.volume, tag});
            added = true;
        } else if ((c.type == QStringLiteral("DELIVERY") || c.type == QStringLiteral("PROVISION"))
                   && !c.materialTicker.isEmpty() && c.materialAmount > 0) {
            const QString addr = !c.destination.isEmpty() ? c.destination : c.address;
            const ResolvedLocation dst = galaxy.resolveLocation(addr, company, gameData);
            FlightStop &drop = findOrAddStop(dst, addr);
            drop.actions.push_back({makeId(QStringLiteral("act")), FlightActionType::Unload,
                                    c.materialTicker.toUpper(), static_cast<double>(c.materialAmount), 0.0, 0.0, tag});
            added = true;
        }
    }
    return added;
}

OptimizeRouteResult FlightEngine::optimizeRoute(const FlightPlan &plan,
                                                const OptimizeRouteOptions &opts,
                                                const GameData &gameData,
                                                const GalaxyIndex &galaxy,
                                                const CompanySnapshot &company,
                                                const AppSettings &settings,
                                                const QString &currencyCode) {
    OptimizeRouteResult res;
    const int n = plan.stops.size();
    if (n < 2) {
        res.message = QStringLiteral("Add at least 2 stops to optimize.");
        return res;
    }

    const int startIdx = std::clamp(opts.startStopIndex, 0, n - 1);
    int endIdx = (opts.endStopIndex >= 0 && opts.endStopIndex < n) ? opts.endStopIndex : -1;
    bool appendReturn = false;
    if (endIdx < 0 && opts.returnToStart) {
        appendReturn = true;
    } else if (endIdx == startIdx) {
        // Explicit start == end means closed loop back to start stop
        if (n < 3) {
            appendReturn = false;
            endIdx = -1;
        }
    }

    const FlightSimResult baseSim = simulate(plan, gameData, galaxy, company, settings, currencyCode);
    res.oldJumps = baseSim.totalJumps;
    res.oldParsecs = baseSim.totalParsecs;
    res.oldFf = baseSim.totalFfBurn;

    // Resolve system IDs for each stop
    QVector<QString> sysIds(n);
    for (int i = 0; i < n; ++i) {
        const auto rl = galaxy.resolveLocation(
            plan.stops[i].locationId.isEmpty() ? plan.stops[i].label : plan.stops[i].locationId,
            company, gameData);
        sysIds[i] = rl.valid ? rl.systemId : plan.stops[i].systemId;
    }

    // Pairwise routing cost matrix
    const double kInf = 1e15;
    QVector<QVector<double>> cost(n, QVector<double>(n, kInf));
    for (int a = 0; a < n; ++a) {
        cost[a][a] = 0.0;
        for (int b = 0; b < n; ++b) {
            if (a == b)
                continue;
            const RouteResult rr = galaxy.findRoute(sysIds[a], sysIds[b]);
            if (!rr.reachable)
                continue;
            cost[a][b] = opts.minimizeJumps
                             ? (static_cast<double>(rr.jumpCount) * 1000.0 + rr.totalParsecs)
                             : rr.totalParsecs;
        }
    }

    // Identify intermediate free stops to permute
    QVector<int> freeStops;
    for (int i = 0; i < n; ++i) {
        if (i == startIdx)
            continue;
        if (endIdx >= 0 && endIdx != startIdx && i == endIdx)
            continue;
        freeStops.push_back(i);
    }
    const int k = freeStops.size();
    const bool hasFixedEnd = (endIdx >= 0 && endIdx != startIdx) || appendReturn || (endIdx == startIdx);
    const int fixedEndTarget = (endIdx >= 0) ? endIdx : startIdx;

    // Build precedence constraints among free stops (LOAD/BUY before UNLOAD/SELL)
    QVector<int> mustPrecede(k, 0);
    if (opts.respectCargoOrder && k > 1 && k <= 20) {
        // Items already available on ship or loaded at start stop don't force an internal pickup dependency
        QSet<QString> availableAtStart;
        if (baseSim.ship.isLiveShip && plan.useLiveShipState) {
            for (const auto &it : baseSim.ship.startCargo) {
                if (it.amount > 0.0)
                    availableAtStart.insert(it.ticker.toUpper());
            }
        }
        for (const auto &act : plan.stops[startIdx].actions) {
            if (act.type == FlightActionType::Load || act.type == FlightActionType::Buy)
                availableAtStart.insert(act.ticker.toUpper());
        }

        // Map (ticker, note) and ticker -> free stop indices that supply it
        QHash<QString, QVector<int>> producersByTicker;
        for (int fi = 0; fi < k; ++fi) {
            const auto &st = plan.stops[freeStops[fi]];
            for (const auto &act : st.actions) {
                if (act.type == FlightActionType::Load || act.type == FlightActionType::Buy) {
                    const QString t = act.ticker.toUpper();
                    if (!producersByTicker[t].contains(fi))
                        producersByTicker[t].push_back(fi);
                }
            }
        }

        for (int fi = 0; fi < k; ++fi) {
            const auto &st = plan.stops[freeStops[fi]];
            for (const auto &act : st.actions) {
                if (act.type != FlightActionType::Unload && act.type != FlightActionType::Sell)
                    continue;
                const QString t = act.ticker.toUpper();
                if (t == QStringLiteral("SF") || t == QStringLiteral("FF"))
                    continue;
                // Prefer matching contract/note pair first
                int matchedProd = -1;
                if (!act.note.isEmpty()) {
                    for (int pi : producersByTicker.value(t)) {
                        if (pi == fi)
                            continue;
                        for (const auto &pa : plan.stops[freeStops[pi]].actions) {
                            if ((pa.type == FlightActionType::Load || pa.type == FlightActionType::Buy)
                                && pa.ticker.toUpper() == t && pa.note == act.note) {
                                matchedProd = pi;
                                break;
                            }
                        }
                        if (matchedProd >= 0)
                            break;
                    }
                }
                if (matchedProd < 0 && !availableAtStart.contains(t)) {
                    const auto &prods = producersByTicker.value(t);
                    if (prods.size() == 1 && prods[0] != fi)
                        matchedProd = prods[0];
                }
                if (matchedProd >= 0)
                    mustPrecede[fi] |= (1 << matchedProd);
            }
        }

        // Break any trivial 2-cycles or unreachable cycles safely via DFS check
        auto hasCycle = [&]() -> bool {
            QVector<int> state(k, 0); // 0=unvisited, 1=visiting, 2=done
            std::function<bool(int)> dfs = [&](int u) -> bool {
                state[u] = 1;
                for (int v = 0; v < k; ++v) {
                    if ((mustPrecede[u] & (1 << v)) == 0)
                        continue;
                    if (state[v] == 1)
                        return true;
                    if (state[v] == 0 && dfs(v))
                        return true;
                }
                state[u] = 2;
                return false;
            };
            for (int i = 0; i < k; ++i) {
                if (state[i] == 0 && dfs(i))
                    return true;
            }
            return false;
        };
        if (hasCycle())
            mustPrecede.fill(0);
    }

    QVector<int> bestMiddle;
    if (k == 0) {
        bestMiddle.clear();
    } else if (k <= 12) {
        // Exact Held-Karp bitmask DP with precedence masks
        const int fullMask = (1 << k) - 1;
        const int states = 1 << k;
        QVector<QVector<double>> dp(states, QVector<double>(k, kInf));
        QVector<QVector<int>> parent(states, QVector<int>(k, -1));

        for (int i = 0; i < k; ++i) {
            if (mustPrecede[i] != 0)
                continue;
            dp[1 << i][i] = cost[startIdx][freeStops[i]];
        }

        for (int mask = 1; mask < states; ++mask) {
            for (int last = 0; last < k; ++last) {
                const double cur = dp[mask][last];
                if (cur >= kInf * 0.5 || (mask & (1 << last)) == 0)
                    continue;
                for (int nxt = 0; nxt < k; ++nxt) {
                    if ((mask & (1 << nxt)) != 0)
                        continue;
                    if ((mask & mustPrecede[nxt]) != mustPrecede[nxt])
                        continue;
                    const double step = cost[freeStops[last]][freeStops[nxt]];
                    if (step >= kInf * 0.5)
                        continue;
                    const int nm = mask | (1 << nxt);
                    if (cur + step < dp[nm][nxt]) {
                        dp[nm][nxt] = cur + step;
                        parent[nm][nxt] = last;
                    }
                }
            }
        }

        double bestTotal = kInf;
        int bestLast = -1;
        for (int last = 0; last < k; ++last) {
            double total = dp[fullMask][last];
            if (total >= kInf * 0.5)
                continue;
            if (hasFixedEnd)
                total += cost[freeStops[last]][fixedEndTarget];
            if (total < bestTotal) {
                bestTotal = total;
                bestLast = last;
            }
        }

        if (bestLast < 0) {
            res.message = QStringLiteral("No reachable route connects all stops.");
            return res;
        }

        QVector<int> rev;
        int m = fullMask;
        int cur = bestLast;
        while (cur >= 0) {
            rev.push_back(freeStops[cur]);
            const int p = parent[m][cur];
            m &= ~(1 << cur);
            cur = p;
        }
        std::reverse(rev.begin(), rev.end());
        bestMiddle = rev;
    } else {
        // Greedy precedence-aware nearest neighbor for large routes (>12 free stops)
        int usedMask = 0;
        int curStop = startIdx;
        bestMiddle.reserve(k);
        for (int step = 0; step < k; ++step) {
            int bestNext = -1;
            double bestC = kInf;
            for (int i = 0; i < k; ++i) {
                if ((usedMask & (1 << i)) != 0)
                    continue;
                if ((usedMask & mustPrecede[i]) != mustPrecede[i])
                    continue;
                const double c = cost[curStop][freeStops[i]];
                if (c < bestC) {
                    bestC = c;
                    bestNext = i;
                }
            }
            if (bestNext < 0) {
                res.message = QStringLiteral("No reachable route connects all stops.");
                return res;
            }
            usedMask |= (1 << bestNext);
            curStop = freeStops[bestNext];
            bestMiddle.push_back(curStop);
        }
    }

    // Assemble ordered stop index list
    QVector<int> ordered;
    ordered.push_back(startIdx);
    for (int idx : bestMiddle)
        ordered.push_back(idx);
    if (endIdx >= 0 && endIdx != startIdx)
        ordered.push_back(endIdx);
    else if (endIdx == startIdx && !appendReturn)
        ordered.push_back(startIdx);

    res.valid = true;
    res.appendReturnStop = appendReturn;
    res.orderedStopIndices = ordered;

    // Build candidate plan and simulate exactly
    FlightPlan cand = plan;
    applyOptimizedOrder(cand, res);
    const FlightSimResult newSim = simulate(cand, gameData, galaxy, company, settings, currencyCode);

    res.newJumps = newSim.totalJumps;
    res.newParsecs = newSim.totalParsecs;
    res.newFf = newSim.totalFfBurn;
    for (const auto &s : newSim.stops)
        res.orderedLabels << s.label;

    const double savedFf = res.oldFf - res.newFf;
    const double savedPc = res.oldParsecs - res.newParsecs;
    const int savedJumps = res.oldJumps - res.newJumps;
    res.improved = (savedFf > 0.5) || (savedPc > 0.05) || (savedJumps > 0) || appendReturn;

    if (res.improved && (savedFf > 0.5 || savedPc > 0.05 || savedJumps > 0)) {
        res.message = QStringLiteral("Saves %1 FF · %2 pc · %3 jump(s)")
                          .arg(qRound(std::max(0.0, savedFf)))
                          .arg(QString::number(std::max(0.0, savedPc), 'f', 1))
                          .arg(std::max(0, savedJumps));
    } else if (appendReturn) {
        res.message = QStringLiteral("Closed loop returning to %1").arg(plan.stops[startIdx].label);
    } else {
        res.message = QStringLiteral("Current order is already optimal.");
    }
    return res;
}

void FlightEngine::applyOptimizedOrder(FlightPlan &plan, const OptimizeRouteResult &res) {
    if (!res.valid || res.orderedStopIndices.isEmpty())
        return;
    QVector<FlightStop> reordered;
    reordered.reserve(res.orderedStopIndices.size() + (res.appendReturnStop ? 1 : 0));
    for (int idx : res.orderedStopIndices) {
        if (idx >= 0 && idx < plan.stops.size()) {
            FlightStop copy = plan.stops[idx];
            copy.overrideSf = -1.0;
            copy.overrideFf = -1.0;
            reordered.push_back(copy);
        }
    }
    if (res.appendReturnStop && !reordered.isEmpty()) {
        FlightStop ret;
        ret.id = makeId(QStringLiteral("stp"));
        ret.locationId = reordered.first().locationId;
        ret.label = reordered.first().label;
        ret.systemId = reordered.first().systemId;
        ret.systemNaturalId = reordered.first().systemNaturalId;
        ret.isStation = reordered.first().isStation;
        ret.exchangeCode = reordered.first().exchangeCode;
        reordered.push_back(ret);
    }
    plan.stops = reordered;
}

} // namespace prun
