#include "simulation.h"

#include <QtMath>
#include <algorithm>

namespace prun {

namespace {

constexpr double kBaseEssentialsSatisfaction = 143.0 / 180.0; // ~0.794444 (exact inverse of (12/11)*(15/13))
constexpr double kLux1Factor = 12.0 / 11.0;
constexpr double kLux2Factor = 15.0 / 13.0;
constexpr double kDegradationDays = 180.0;
constexpr int kCoreModuleArea = 25;

bool isLuxurySlot1(const QString &ticker) {
    // Luxury slot 1 (smaller bonus +1/11): PWO, REP, MED, FIM/VG etc.
    static const QSet<QString> slot1 = {
        QStringLiteral("PWO"), QStringLiteral("REP"), QStringLiteral("SC"),
        QStringLiteral("VG"), QStringLiteral("NST")
    };
    return slot1.contains(ticker);
}

bool isLuxuryMaterial(const QString &ticker) {
    static const QSet<QString> lux = {
        QStringLiteral("PWO"), QStringLiteral("COF"),
        QStringLiteral("REP"), QStringLiteral("KOM"),
        QStringLiteral("SC"),  QStringLiteral("ALE"),
        QStringLiteral("VG"),  QStringLiteral("GIN"),
        QStringLiteral("NST"), QStringLiteral("WIN")
    };
    return lux.contains(ticker);
}

QVector<WorkforceNeed> effectiveWorkforceNeeds(const GameData &data) {
    if (!data.workforceNeeds.isEmpty())
        return data.workforceNeeds;

    // Fallback default Pioneer & Settler needs if FIO hasn't synced yet.
    return {
        {Pioneer, QStringLiteral("RAT"), 4.0, false, 0},
        {Pioneer, QStringLiteral("DW"),  4.0, false, 0},
        {Pioneer, QStringLiteral("OVE"), 0.5, false, 0},
        {Pioneer, QStringLiteral("PWO"), 0.2, true,  1},
        {Pioneer, QStringLiteral("COF"), 0.5, true,  2},
        {Settler, QStringLiteral("RAT"), 6.0, false, 0},
        {Settler, QStringLiteral("DW"),  5.0, false, 0},
        {Settler, QStringLiteral("EXO"), 0.5, false, 0},
        {Settler, QStringLiteral("PT"),  0.5, false, 0},
        {Settler, QStringLiteral("REP"), 0.2, true,  1},
        {Settler, QStringLiteral("KOM"), 1.0, true,  2},
    };
}

} // namespace

double SimulationEngine::fertilityEfficiency(double rawFertility) {
    if (rawFertility <= -1.0)
        return 0.0;
    return std::max(0.0, 1.0 + rawFertility * (10.0 / 33.0));
}

double SimulationEngine::expertMultiplier(int experts) {
    static constexpr std::array<double, 6> kCurve{1.0, 1.0306, 1.0696, 1.1248, 1.1974, 1.2840};
    return kCurve[std::clamp(experts, 0, 5)];
}

QHash<QString, int> SimulationEngine::inferLiveExpertsForPlanet(
    const QString &planetId,
    const CompanySnapshot &company,
    const PlanetInfo &planet,
    const GameData &data) {
    QHash<QString, int> out;
    if (planetId.isEmpty())
        return out;

    const double fertEff = fertilityEfficiency(planet.fertility);
    for (const auto &pl : company.productionLines) {
        if (pl.planetId != planetId || pl.capacity <= 0 || pl.efficiency <= 0.2)
            continue;

        const BuildingInfo *matched = nullptr;
        for (auto it = data.buildings.cbegin(); it != data.buildings.cend(); ++it) {
            if (it->name.compare(pl.type, Qt::CaseInsensitive) == 0
                || it->ticker.compare(pl.type, Qt::CaseInsensitive) == 0) {
                matched = &it.value();
                break;
            }
        }
        if (!matched || matched->expertise.isEmpty())
            continue;

        double base = (pl.condition > 0.05) ? pl.condition : 1.0;
        if (matched->ticker == QStringLiteral("FRM") || matched->ticker == QStringLiteral("ORC")) {
            if (fertEff <= 0.01)
                continue;
            base *= fertEff;
        }
        if (!planet.activeCogc.isEmpty()) {
            if (planet.activeCogc == (QStringLiteral("ADVERTISING_") + matched->expertise)) {
                base *= 1.25;
            } else {
                for (int t = 0; t < WorkforceCount; ++t) {
                    if (matched->workforce[t] > 0
                        && planet.activeCogc == (QStringLiteral("WORKFORCE_") + workforceTierName(t) + QStringLiteral("S"))) {
                        base *= 1.10;
                        break;
                    }
                }
            }
        }
        if (base <= 0.01)
            continue;

        const double ratio = pl.efficiency / base;
        int bestLvl = 0;
        double bestDiff = 1e9;
        for (int lvl = 0; lvl <= 5; ++lvl) {
            const double diff = std::abs(ratio - expertMultiplier(lvl));
            if (diff < bestDiff) {
                bestDiff = diff;
                bestLvl = lvl;
            }
        }
        // Only accept a clean match (within 1.5% of an exact expert curve point)
        if (ratio >= 0.97 && bestDiff <= 0.015) {
            out[matched->expertise] = std::max(out.value(matched->expertise, 0), bestLvl);
        }
    }
    return out;
}

double SimulationEngine::workforceSatisfaction(bool essentialsMet, bool lux1, bool lux2) {
    if (!essentialsMet)
        return 0.0;
    double sat = kBaseEssentialsSatisfaction;
    if (lux1)
        sat *= kLux1Factor;
    if (lux2)
        sat *= kLux2Factor;
    return std::min(1.0, sat);
}

std::array<int, WorkforceCount> SimulationEngine::habitationCapacity(const QString &ticker) {
    if (ticker == QStringLiteral("HB1")) return {100, 0, 0, 0, 0};
    if (ticker == QStringLiteral("HB2")) return {0, 100, 0, 0, 0};
    if (ticker == QStringLiteral("HB3")) return {0, 0, 100, 0, 0};
    if (ticker == QStringLiteral("HB4")) return {0, 0, 0, 100, 0};
    if (ticker == QStringLiteral("HB5")) return {0, 0, 0, 0, 100};
    if (ticker == QStringLiteral("HBB")) return {75, 75, 0, 0, 0};
    if (ticker == QStringLiteral("HBC")) return {0, 75, 75, 0, 0};
    if (ticker == QStringLiteral("HBM")) return {0, 0, 75, 75, 0};
    if (ticker == QStringLiteral("HBL")) return {0, 0, 0, 75, 75};
    return {0, 0, 0, 0, 0};
}

QVector<MaterialAmount> SimulationEngine::environmentalCosts(const PlanetInfo &planet, int areaCost) {
    QVector<MaterialAmount> extra;
    if (areaCost <= 0)
        return extra;

    // Surface: rocky requires MCG x 4/Area, gaseous requires AEF x ceil(Area/3).
    if (planet.surface) {
        extra.push_back({QStringLiteral("MCG"), static_cast<double>(areaCost * 4)});
    } else {
        extra.push_back({QStringLiteral("AEF"), static_cast<double>(qCeil(areaCost / 3.0))});
    }

    // Pressure extremes
    if (planet.pressure < 0.25) {
        extra.push_back({QStringLiteral("SEA"), static_cast<double>(areaCost)});
    } else if (planet.pressure > 2.0) {
        extra.push_back({QStringLiteral("HSE"), 1.0});
    }

    // Gravity extremes
    if (planet.gravity < 0.25) {
        extra.push_back({QStringLiteral("MGC"), 1.0});
    } else if (planet.gravity > 2.5) {
        extra.push_back({QStringLiteral("BL"), 1.0});
    }

    // Temperature extremes
    if (planet.temperature < -25.0) {
        extra.push_back({QStringLiteral("INS"), static_cast<double>(areaCost * 10)});
    } else if (planet.temperature > 75.0) {
        extra.push_back({QStringLiteral("TSH"), 1.0});
    }

    return extra;
}

QVector<MaterialAmount> SimulationEngine::buildingBuildMaterials(const BuildingInfo &building, const PlanetInfo &planet) {
    QMap<QString, double> totals;
    for (const auto &c : building.costs)
        totals[c.ticker] += c.amount;
    for (const auto &e : environmentalCosts(planet, building.areaCost))
        totals[e.ticker] += e.amount;

    QVector<MaterialAmount> out;
    out.reserve(totals.size());
    for (auto it = totals.cbegin(); it != totals.cend(); ++it)
        out.push_back({it.key(), it.value()});
    return out;
}

QVector<RecipeInfo> SimulationEngine::recipesForBuildingOnPlanet(const BuildingInfo &building, const PlanetInfo &planet) {
    const QString &bt = building.ticker;
    if (bt == QStringLiteral("RIG") || bt == QStringLiteral("EXT") || bt == QStringLiteral("COL")) {
        const QString wantedType = (bt == QStringLiteral("RIG")) ? QStringLiteral("LIQUID")
                                 : (bt == QStringLiteral("EXT")) ? QStringLiteral("MINERAL")
                                                                 : QStringLiteral("GASEOUS");
        const double dailyScale = (bt == QStringLiteral("COL")) ? 60.0 : 70.0;
        const double baseHours = (bt == QStringLiteral("COL")) ? 6.0 : (bt == QStringLiteral("RIG") ? 4.8 : 12.0);

        QVector<RecipeInfo> out;
        for (const auto &res : planet.resources) {
            if (res.resourceType.compare(wantedType, Qt::CaseInsensitive) != 0 || res.factor <= 0.0)
                continue;
            const QString ticker = res.ticker.isEmpty() ? res.materialId.left(6) : res.ticker;
            const double perDay = res.factor * dailyScale;
            const double batchQty = perDay * (baseHours / 24.0);
            RecipeInfo rec;
            rec.id = QStringLiteral("%1:%2").arg(bt, ticker);
            rec.buildingTicker = bt;
            rec.name = QStringLiteral("Extract %1 (%2%)").arg(ticker).arg(res.factor * 100.0, 0, 'f', 1);
            rec.durationHours = baseHours;
            rec.outputs.push_back({ticker, batchQty});
            out.push_back(rec);
        }
        return out;
    }
    return building.recipes;
}

SimulationResult SimulationEngine::simulate(
    const BasePlan &plan,
    const PlanetInfo &planet,
    const GameData &data,
    const QString &exchange,
    const QString &buyMode,
    const QString &sellMode,
    const QHash<QString, int> &baselineBuildings,
    const QHash<QString, double> &ownedInventory,
    double shipWeightCap,
    double shipVolumeCap,
    bool includeCoreInShopping) {

    SimulationResult res;
    res.planId = plan.id;
    res.planName = plan.name;
    res.planetId = planet.naturalId.isEmpty() ? plan.planetId : planet.naturalId;
    res.planetName = planet.name.isEmpty() ? res.planetId : planet.name;
    res.areaLimit = plan.areaLimit;
    res.areaUsed = kCoreModuleArea;
    res.fertilityEff = fertilityEfficiency(planet.fertility);

    // Resolve active COGC program
    if (plan.cogcProgram == QStringLiteral("AUTO"))
        res.activeCogc = planet.activeCogc;
    else if (plan.cogcProgram == QStringLiteral("NONE"))
        res.activeCogc.clear();
    else
        res.activeCogc = plan.cogcProgram;

    // Pass 1: Area, Workforce Required, Habitation Capacity, CapEx & Degradation
    QHash<QString, double> buildingCostCache;
    double nonCoreCapEx = 0.0;

    for (auto it = plan.buildings.cbegin(); it != plan.buildings.cend(); ++it) {
        const QString &ticker = it.key();
        const int count = it.value();
        if (count <= 0)
            continue;
        const auto bIt = data.buildings.constFind(ticker);
        if (bIt == data.buildings.constEnd())
            continue;
        const BuildingInfo &b = bIt.value();

        res.areaUsed += b.areaCost * count;
        for (int t = 0; t < WorkforceCount; ++t)
            res.workforceRequired[t] += b.workforce[t] * count;

        const auto hab = habitationCapacity(ticker);
        for (int t = 0; t < WorkforceCount; ++t)
            res.workforceCapacity[t] += hab[t] * count;

        double oneCost = 0.0;
        for (const auto &mat : buildingBuildMaterials(b, planet))
            oneCost += mat.amount * data.priceFor(mat.ticker, exchange, buyMode);
        buildingCostCache[ticker] = oneCost;
        nonCoreCapEx += oneCost * count;
    }

    // Core Module CapEx (not amortized in degradation unless repaired separately; included in total CapEx)
    double coreCapEx = 0.0;
    for (const auto &req : planet.coreBuildReqs)
        coreCapEx += req.amount * data.priceFor(req.ticker, exchange, buyMode);
    res.totalCapEx = nonCoreCapEx + coreCapEx;
    res.dailyDegradationCost = nonCoreCapEx / kDegradationDays;

    // Pass 2: Workforce Satisfaction & Consumable Burn
    QMap<QString, double> producedMap;
    QMap<QString, double> consumedMap;
    QMap<QString, double> burnMap;

    const auto needs = effectiveWorkforceNeeds(data);
    for (int t = 0; t < WorkforceCount; ++t) {
        const int req = res.workforceRequired[t];
        const int cap = res.workforceCapacity[t];
        const int activeWorkers = std::min(req, cap);
        const double availability = req > 0 ? std::min(1.0, static_cast<double>(cap) / req) : 1.0;
        const bool lux1 = plan.luxuries[t][0];
        const bool lux2 = plan.luxuries[t][1];
        const double sat = workforceSatisfaction(true, lux1, lux2);
        res.workforceSatisfaction[t] = sat * availability;

        if (activeWorkers <= 0)
            continue;

        for (const auto &need : needs) {
            if (need.tier != t)
                continue;
            const bool lux = need.isLuxury || isLuxuryMaterial(need.ticker);
            if (lux) {
                const int slot = need.luxurySlot > 0 ? need.luxurySlot : (isLuxurySlot1(need.ticker) ? 1 : 2);
                if (slot == 1 && !lux1)
                    continue;
                if (slot == 2 && !lux2)
                    continue;
            }
            const double dailyQty = (activeWorkers / 100.0) * need.amountPer100;
            burnMap[need.ticker] += dailyQty;
            res.dailyWorkforceCost += dailyQty * data.priceFor(need.ticker, exchange, buyMode);
        }
    }

    // Helper: efficiency for a production building on this planet
    auto buildingEfficiency = [&](const BuildingInfo &b) -> double {
        int totalWorkers = 0;
        double weightedSat = 0.0;
        for (int t = 0; t < WorkforceCount; ++t) {
            if (b.workforce[t] > 0) {
                totalWorkers += b.workforce[t];
                weightedSat += b.workforce[t] * res.workforceSatisfaction[t];
            }
        }
        double eff = totalWorkers > 0 ? (weightedSat / totalWorkers) : 1.0;

        // Fertility applies to FRM (and Orchard if added)
        if (b.ticker == QStringLiteral("FRM") || b.ticker == QStringLiteral("ORC"))
            eff *= res.fertilityEff;

        // Experts
        if (!b.expertise.isEmpty())
            eff *= expertMultiplier(plan.experts.value(b.expertise, 0));

        // COGC +25% matching expertise or +10% workforce COGC
        if (!res.activeCogc.isEmpty()) {
            if (!b.expertise.isEmpty() && res.activeCogc == (QStringLiteral("ADVERTISING_") + b.expertise)) {
                eff *= 1.25;
            } else {
                for (int t = 0; t < WorkforceCount; ++t) {
                    if (b.workforce[t] > 0 && res.activeCogc == (QStringLiteral("WORKFORCE_") + workforceTierName(t) + QStringLiteral("S"))) {
                        eff *= 1.10;
                        break;
                    }
                }
            }
        }

        // Optional company/corp HQ bonus %
        if (plan.corpBonusPct != 0.0)
            eff *= (1.0 + plan.corpBonusPct / 100.0);

        return std::max(0.0, eff);
    };

    // Pass 3: Production Recipes & Per-Building Breakdown
    for (auto it = plan.buildings.cbegin(); it != plan.buildings.cend(); ++it) {
        const QString &bt = it.key();
        const int count = it.value();
        if (count <= 0)
            continue;
        const auto bIt = data.buildings.constFind(bt);
        if (bIt == data.buildings.constEnd())
            continue;
        const BuildingInfo &b = bIt.value();

        BuildingSimBreakdown row;
        row.ticker = bt;
        row.name = b.name;
        row.count = count;
        row.totalArea = b.areaCost * count;
        row.capEx = buildingCostCache.value(bt) * count;
        row.degradationPerDay = row.capEx / kDegradationDays;

        const QVector<RecipeInfo> availRecipes = recipesForBuildingOnPlanet(b, planet);
        if (availRecipes.isEmpty()) {
            // Habitation / Storage building
            row.efficiency = 1.0;
            row.netProfitPerDay = -row.degradationPerDay;
            res.buildings.push_back(row);
            continue;
        }

        row.efficiency = buildingEfficiency(b);

        // Gather user recipe allocations for this building
        QVector<RecipeAllocation> allocs;
        double totalShare = 0.0;
        for (const auto &a : plan.recipes) {
            if (a.buildingTicker == bt && a.share > 0.0) {
                allocs.push_back(a);
                totalShare += a.share;
            }
        }
        // If no recipe assigned yet, default to first available recipe
        if (allocs.isEmpty()) {
            allocs.push_back({bt, availRecipes.first().id, 1.0});
            totalShare = 1.0;
        }

        for (const auto &a : allocs) {
            const RecipeInfo *rec = nullptr;
            for (const auto &cand : availRecipes) {
                if (cand.id == a.recipeId || cand.name == a.recipeId) {
                    rec = &cand;
                    break;
                }
            }
            if (!rec)
                rec = &availRecipes.first();
            if (rec->durationHours <= 0.0)
                continue;

            const double assignedBuildings = count * (a.share / totalShare);
            const double batchesPerDay = assignedBuildings * (24.0 / rec->durationHours) * row.efficiency;

            for (const auto &out : rec->outputs) {
                const double qty = out.amount * batchesPerDay;
                producedMap[out.ticker] += qty;
                const double val = qty * data.priceFor(out.ticker, exchange, sellMode);
                row.revenuePerDay += val;
            }
            for (const auto &in : rec->inputs) {
                const double qty = in.amount * batchesPerDay;
                consumedMap[in.ticker] += qty;
                const double val = qty * data.priceFor(in.ticker, exchange, buyMode);
                row.inputCostPerDay += val;
            }
        }

        // Planetary production fee is daily per building at its highest workforce tier, scaled by efficiency.
        if (!b.expertise.isEmpty()) {
            int highestTier = -1;
            for (int t = WorkforceCount - 1; t >= 0; --t) {
                if (b.workforce[t] > 0) {
                    highestTier = t;
                    break;
                }
            }
            if (highestTier >= 0) {
                const QString feeKey = b.expertise + QStringLiteral(":") + workforceTierName(highestTier);
                const double dailyFee = planet.productionFees.value(feeKey, 0.0);
                res.dailyProductionFees += dailyFee * count * row.efficiency;
            }
        }

        // Building's own workforce share for per-building net readout
        double bldWorkforceCost = 0.0;
        for (int t = 0; t < WorkforceCount; ++t) {
            if (b.workforce[t] > 0 && res.workforceRequired[t] > 0) {
                // Approximate building's proportional share of workforce cost
                const double share = static_cast<double>(b.workforce[t] * count) / res.workforceRequired[t];
                for (const auto &need : needs) {
                    if (need.tier != t) continue;
                    const bool lux = need.isLuxury || isLuxuryMaterial(need.ticker);
                    if (lux) {
                        const int slot = need.luxurySlot > 0 ? need.luxurySlot : (isLuxurySlot1(need.ticker) ? 1 : 2);
                        if ((slot == 1 && !plan.luxuries[t][0]) || (slot == 2 && !plan.luxuries[t][1]))
                            continue;
                    }
                    const int activeWorkers = std::min(res.workforceRequired[t], res.workforceCapacity[t]);
                    const double dailyQty = (activeWorkers / 100.0) * need.amountPer100 * share;
                    bldWorkforceCost += dailyQty * data.priceFor(need.ticker, exchange, buyMode);
                }
            }
        }

        row.netProfitPerDay = row.revenuePerDay - row.inputCostPerDay - bldWorkforceCost - row.degradationPerDay;
        res.dailyRevenue += row.revenuePerDay;
        res.dailyInputCost += row.inputCostPerDay;
        res.buildings.push_back(row);
    }

    // Pass 4: Material I/O Net Balance (true net profit uses net exports/imports so internal loops don't pay bid/ask spread!)
    QSet<QString> allTickers;
    for (auto it = producedMap.cbegin(); it != producedMap.cend(); ++it) allTickers.insert(it.key());
    for (auto it = consumedMap.cbegin(); it != consumedMap.cend(); ++it) allTickers.insert(it.key());
    for (auto it = burnMap.cbegin(); it != burnMap.cend(); ++it) allTickers.insert(it.key());

    double netExportValue = 0.0;
    double netImportCost = 0.0;

    for (const QString &t : allTickers) {
        MaterialIoRow io;
        io.ticker = t;
        const auto mIt = data.materialsByTicker.constFind(t);
        io.name = (mIt != data.materialsByTicker.constEnd()) ? mIt->name : t;
        io.producedPerDay = producedMap.value(t, 0.0);
        io.consumedPerDay = consumedMap.value(t, 0.0);
        io.workforceBurnPerDay = burnMap.value(t, 0.0);
        io.netPerDay = io.producedPerDay - io.consumedPerDay - io.workforceBurnPerDay;

        const double unitW = (mIt != data.materialsByTicker.constEnd()) ? mIt->weight : 0.0;
        const double unitV = (mIt != data.materialsByTicker.constEnd()) ? mIt->volume : 0.0;
        io.weightPerDay = std::abs(io.netPerDay) * unitW;
        io.volumePerDay = std::abs(io.netPerDay) * unitV;

        if (io.netPerDay >= 0.0) {
            io.unitPrice = data.priceFor(t, exchange, sellMode);
            io.netValuePerDay = io.netPerDay * io.unitPrice;
            netExportValue += io.netValuePerDay;
            res.exportWeightPerDay += io.weightPerDay;
            res.exportVolumePerDay += io.volumePerDay;
        } else {
            io.unitPrice = data.priceFor(t, exchange, buyMode);
            io.netValuePerDay = io.netPerDay * io.unitPrice; // negative
            netImportCost += std::abs(io.netValuePerDay);
            res.importWeightPerDay += io.weightPerDay;
            res.importVolumePerDay += io.volumePerDay;
        }
        res.materialIo.push_back(io);
    }

    std::sort(res.materialIo.begin(), res.materialIo.end(), [](const MaterialIoRow &a, const MaterialIoRow &b) {
        return a.netValuePerDay > b.netValuePerDay;
    });

    // True Net Profit accounts for internal consumption cleanly (net exports - net imports - degradation - fees)
    res.dailyNetProfit = netExportValue - netImportCost - res.dailyDegradationCost - res.dailyProductionFees;
    res.profitPerArea = res.areaUsed > 0 ? (res.dailyNetProfit / res.areaUsed) : 0.0;
    res.paybackDays = res.dailyNetProfit > 0.0 ? (res.totalCapEx / res.dailyNetProfit) : 0.0;

    // Pass 5: Net Construction Shopping List (Planned - Baseline - Owned Inventory)
    QMap<QString, int> neededMats;
    if (includeCoreInShopping) {
        for (const auto &req : planet.coreBuildReqs)
            neededMats[req.ticker] += qRound(req.amount);
    }
    for (auto it = plan.buildings.cbegin(); it != plan.buildings.cend(); ++it) {
        const int delta = it.value() - baselineBuildings.value(it.key(), 0);
        if (delta <= 0)
            continue;
        const auto bIt = data.buildings.constFind(it.key());
        if (bIt == data.buildings.constEnd())
            continue;
        for (const auto &mat : buildingBuildMaterials(bIt.value(), planet))
            neededMats[mat.ticker] += qRound(mat.amount) * delta;
    }

    for (auto it = neededMats.cbegin(); it != neededMats.cend(); ++it) {
        if (it.value() <= 0)
            continue;
        ShoppingListRow s;
        s.ticker = it.key();
        const auto mIt = data.materialsByTicker.constFind(s.ticker);
        s.name = (mIt != data.materialsByTicker.constEnd()) ? mIt->name : s.ticker;
        s.needed = it.value();
        s.inStock = static_cast<int>(std::floor(ownedInventory.value(s.ticker, 0.0)));
        s.toBuy = std::max(0, s.needed - s.inStock);
        s.unitAsk = data.priceFor(s.ticker, exchange, buyMode);
        s.totalCost = s.toBuy * s.unitAsk;
        const double unitW = (mIt != data.materialsByTicker.constEnd()) ? mIt->weight : 0.0;
        const double unitV = (mIt != data.materialsByTicker.constEnd()) ? mIt->volume : 0.0;
        s.weight = s.needed * unitW;
        s.volume = s.needed * unitV;
        res.shoppingTotalCost += s.totalCost;
        res.shoppingTotalWeight += s.weight;
        res.shoppingTotalVolume += s.volume;
        res.shoppingList.push_back(s);
    }
    std::sort(res.shoppingList.begin(), res.shoppingList.end(), [](const ShoppingListRow &a, const ShoppingListRow &b) {
        return a.totalCost > b.totalCost;
    });
    res.shoppingShipLoads = std::max(
        shipWeightCap > 0.0 ? res.shoppingTotalWeight / shipWeightCap : 0.0,
        shipVolumeCap > 0.0 ? res.shoppingTotalVolume / shipVolumeCap : 0.0);

    return res;
}

} // namespace prun
