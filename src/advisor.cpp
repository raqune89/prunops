#include "advisor.h"
#include "simulation.h"

#include <QtMath>
#include <algorithm>

namespace prun {

QString AdvisorEngine::detectExchangeFromBalances(const QHash<QString, double> &balances, const QString &fallback) {
    QString bestCur;
    double bestAmt = -1.0;
    for (auto it = balances.cbegin(); it != balances.cend(); ++it) {
        if (it.value() > bestAmt) {
            bestAmt = it.value();
            bestCur = it.key().toUpper();
        }
    }
    if (bestCur == QStringLiteral("AIC")) return QStringLiteral("AI1");
    if (bestCur == QStringLiteral("CIS")) return QStringLiteral("CI1");
    if (bestCur == QStringLiteral("NCC")) return QStringLiteral("NC1");
    if (bestCur == QStringLiteral("ICA")) return QStringLiteral("IC1");
    return fallback;
}

QVector<SuggestedGoal> AdvisorEngine::suggestGoals(
    const CompanySnapshot &company,
    const QVector<BasePlan> &plans,
    const GameData &gameData,
    const AppSettings &settings,
    const QVector<GoalItem> &existingGoals) {

    QVector<SuggestedGoal> out;
    QSet<QString> existingTitles;
    for (const auto &g : existingGoals)
        existingTitles.insert(g.title.trimmed().toLower());

    auto push = [&](const SuggestedGoal &s) {
        if (existingTitles.contains(s.title.trimmed().toLower()))
            return;
        for (const auto &prev : out) {
            if (prev.key == s.key)
                return;
        }
        out.push_back(s);
    };

    const QString &ex = settings.exchange;
    const double cash = company.balances.value(
        ex.startsWith(QStringLiteral("AI")) ? QStringLiteral("AIC")
        : ex.startsWith(QStringLiteral("CI")) ? QStringLiteral("CIS")
        : ex.startsWith(QStringLiteral("NC")) ? QStringLiteral("NCC")
                                              : QStringLiteral("ICA"), 0.0);

    // 1. URGENT: Low consumable runway (< 7 days)
    QHash<QString, double> baseStock;
    for (const auto &st : company.storages) {
        if (st.type == QStringLiteral("STORE")) {
            for (const auto &it : st.items)
                baseStock[it.ticker] += it.amount;
        }
    }
    for (const auto &b : company.burnRows) {
        if (b.dailyConsumption <= 0.0)
            continue;
        const double stock = b.stock > 0.0 ? b.stock : baseStock.value(b.ticker, 0.0);
        const double days = stock / b.dailyConsumption;
        if (days < 7.0) {
            const int buy14 = std::max(1, static_cast<int>(qCeil(14.0 * b.dailyConsumption - stock)));
            const double cost = buy14 * gameData.priceFor(b.ticker, ex, QStringLiteral("Ask"));
            push({
                QStringLiteral("burn:%1:%2").arg(b.planetId, b.ticker),
                QStringLiteral("URGENT"),
                QStringLiteral("Phase 0"),
                QStringLiteral("Restock %1 on %2 (buy %3)").arg(b.ticker, b.planetName).arg(buy14),
                QStringLiteral("Milestone"),
                1, 0, false,
                QStringLiteral("Only %1d remaining (~%2 %3 at %4). Prevent workforce starvation.")
                    .arg(days, 0, 'f', 1).arg(qRound(cost)).arg(ex).arg(ex)
            });
        }
    }

    // 2. URGENT: Idle production lines
    for (const auto &pl : company.productionLines) {
        if (pl.activeOrders == 0 && pl.capacity > 0) {
            push({
                QStringLiteral("idle:%1:%2").arg(pl.planetId, pl.type),
                QStringLiteral("URGENT"),
                QStringLiteral("Phase 0"),
                QStringLiteral("Queue orders on %1 (%2 idle)").arg(pl.planetId, pl.type),
                QStringLiteral("Milestone"),
                1, 0, false,
                QStringLiteral("Production line has 0 active orders (%1 queued). Idle buildings still degrade daily.")
                    .arg(pl.queuedOrders)
            });
        }
    }

    // 3. URGENT: Buildings below 85% condition (repair window)
    for (const auto &site : company.sites) {
        int needRepair = 0;
        double lowest = 1.0;
        for (const auto &b : site.buildings) {
            if (b.condition < 0.85) {
                needRepair++;
                lowest = std::min(lowest, b.condition);
            }
        }
        if (needRepair > 0) {
            push({
                QStringLiteral("repair:%1").arg(site.planetId),
                QStringLiteral("URGENT"),
                QStringLiteral("Phase 0"),
                QStringLiteral("Repair %1 building(s) on %2").arg(needRepair).arg(site.planetName),
                QStringLiteral("Milestone"),
                1, 0, false,
                QStringLiteral("Lowest condition is %1%. Repairing around 80–85% keeps efficiency high and repair cost optimal.")
                    .arg(qRound(lowest * 100.0))
            });
        }
    }

    // 4. URGENT: Ships with low FTL fuel (< 150 FF)
    for (const auto &sh : company.ships) {
        if (sh.ftlFuel > 0.0 && sh.ftlFuel < 150.0) {
            push({
                QStringLiteral("fuel:%1").arg(sh.registration),
                QStringLiteral("URGENT"),
                QStringLiteral("Phase 0"),
                QStringLiteral("Refuel %1 (%2 FF left)").arg(sh.registration).arg(qRound(sh.ftlFuel)),
                QStringLiteral("Milestone"),
                1, 0, false,
                QStringLiteral("Low FTL fuel (< 150 FF). Top up before launching inter-system flights.")
            });
        }
    }

    // 5. Simulate active plans for PROFIT & GROWTH insights
    double totalEmpireProfit = 0.0;
    int maxBaseArea = 0;
    bool hasSettlersOrHigher = false;

    for (const auto &plan : plans) {
        if (!plan.activeInEmpire)
            continue;
        const PlanetInfo planet = gameData.planetsById.value(plan.planetId);
        const SimulationResult baseSim = SimulationEngine::simulate(
            plan, planet, gameData, ex, settings.buyMode, settings.sellMode);
        totalEmpireProfit += baseSim.dailyNetProfit;
        maxBaseArea = std::max(maxBaseArea, baseSim.areaUsed);
        for (int t = Settler; t < WorkforceCount; ++t) {
            if (baseSim.workforceRequired[t] > 0)
                hasSettlersOrHigher = true;
        }

        // 5a. Housing shortage check
        for (int t = 0; t < WorkforceCount; ++t) {
            if (baseSim.workforceRequired[t] > baseSim.workforceCapacity[t]) {
                push({
                    QStringLiteral("hab:%1:%2").arg(plan.id).arg(t),
                    QStringLiteral("URGENT"),
                    QStringLiteral("Phase 1"),
                    QStringLiteral("Add %1 housing on %2 (%3/%4)")
                        .arg(workforceShortCode(t), baseSim.planetName)
                        .arg(baseSim.workforceCapacity[t]).arg(baseSim.workforceRequired[t]),
                    QStringLiteral("Milestone"),
                    1, 0, false,
                    QStringLiteral("Under-housed workforce linearly reduces production efficiency across your base.")
                });
            }
        }

        // 5b. Profitability test for currently disabled luxuries
        for (int t = 0; t < WorkforceCount; ++t) {
            if (baseSim.workforceRequired[t] <= 0)
                continue;
            for (int slot = 0; slot < 2; ++slot) {
                if (plan.luxuries[t][slot])
                    continue;
                BasePlan testPlan = plan;
                testPlan.luxuries[t][slot] = true;
                const SimulationResult testSim = SimulationEngine::simulate(
                    testPlan, planet, gameData, ex, settings.buyMode, settings.sellMode);
                const double gain = testSim.dailyNetProfit - baseSim.dailyNetProfit;
                if (gain > 150.0) {
                    push({
                        QStringLiteral("lux:%1:%2:%3").arg(plan.id).arg(t).arg(slot),
                        QStringLiteral("PROFIT"),
                        QStringLiteral("Phase 1"),
                        QStringLiteral("Enable %1 luxury %2 on %3 (+%4/d)")
                            .arg(workforceShortCode(t)).arg(slot + 1).arg(baseSim.planetName).arg(qRound(gain)),
                        QStringLiteral("Milestone"),
                        1, 0, false,
                        QStringLiteral("Live simulation shows enabling this luxury boosts net profit by +%1/day after consumable cost.")
                            .arg(qRound(gain))
                    });
                }
            }
        }

        // 5c. Unused base area -> suggest highest-ROI expansion wave matching planet COGC
        const int freeArea = baseSim.areaLimit - baseSim.areaUsed;
        if (freeArea >= 60) {
            // Evaluate adding +1 of each building currently on this base (plus HB1 if needed)
            QString bestBld;
            double bestGain = 0.0;
            double bestPayback = 9999.0;
            double bestCost = 0.0;
            for (auto it = plan.buildings.cbegin(); it != plan.buildings.cend(); ++it) {
                if (!gameData.buildings.contains(it.key()))
                    continue;
                const BuildingInfo &bi = gameData.buildings.value(it.key());
                if (bi.recipes.isEmpty() && it.key() != QStringLiteral("RIG")
                    && it.key() != QStringLiteral("EXT") && it.key() != QStringLiteral("COL"))
                    continue;
                if (bi.areaCost > freeArea)
                    continue;

                BasePlan trial = plan;
                trial.buildings[it.key()] += 1;
                // Auto-add housing if needed for this trial
                for (int t = 0; t < WorkforceCount; ++t) {
                    const int newReq = baseSim.workforceRequired[t] + bi.workforce[t];
                    if (newReq > baseSim.workforceCapacity[t]) {
                        const QString hb = QStringLiteral("HB%1").arg(t + 1);
                        trial.buildings[hb] += 1;
                    }
                }
                const SimulationResult trialSim = SimulationEngine::simulate(
                    trial, planet, gameData, ex, settings.buyMode, settings.sellMode);
                const double gain = trialSim.dailyNetProfit - baseSim.dailyNetProfit;
                const double cost = trialSim.totalCapEx - baseSim.totalCapEx;
                const double pb = (gain > 0.0 && cost > 0.0) ? (cost / gain) : 9999.0;
                if (gain > 500.0 && pb < bestPayback) {
                    bestPayback = pb;
                    bestGain = gain;
                    bestCost = cost;
                    bestBld = it.key();
                }
            }
            if (!bestBld.isEmpty()) {
                push({
                    QStringLiteral("expand:%1:%2").arg(plan.id, bestBld),
                    QStringLiteral("PROFIT"),
                    QStringLiteral("Phase 1"),
                    QStringLiteral("Expand %1 with +%2 (+%3/d, %4d ROI)")
                        .arg(baseSim.planetName, bestBld).arg(qRound(bestGain)).arg(bestPayback, 0, 'f', 1),
                    QStringLiteral("AIC"),
                    static_cast<double>(qRound(bestCost)), cash, true,
                    QStringLiteral("Best marginal ROI expansion on %1 using %2 free Area. Estimated CapEx: %3.")
                        .arg(baseSim.planetName).arg(freeArea).arg(qRound(bestCost))
                });
            }

            if (baseSim.areaUsed < 400 && baseSim.areaLimit >= 500) {
                push({
                    QStringLiteral("fill:%1").arg(plan.id),
                    QStringLiteral("GROWTH"),
                    QStringLiteral("Phase 1"),
                    QStringLiteral("Fill %1 to 450/%2 Area").arg(baseSim.planetName).arg(baseSim.areaLimit),
                    QStringLiteral("Area"),
                    450.0, static_cast<double>(baseSim.areaUsed), true,
                    QStringLiteral("Currently using %1/%2 Area. Filling your starter plot multiplies daily cashflow without needing another base permit.")
                        .arg(baseSim.areaUsed).arg(baseSim.areaLimit)
                });
            }
        }
    }

    // 6. Cashflow & Base #2 / Tier-up milestones
    if (totalEmpireProfit > 0.0) {
        const double nextTarget = totalEmpireProfit < 15000.0 ? 20000.0
                                : (totalEmpireProfit < 30000.0 ? 35000.0
                                : (totalEmpireProfit < 60000.0 ? 75000.0 : 120000.0));
        push({
            QStringLiteral("cashflow:%1").arg(qRound(nextTarget)),
            QStringLiteral("GROWTH"),
            QStringLiteral("Phase 1"),
            QStringLiteral("Reach %1k/day Empire Net Profit").arg(qRound(nextTarget / 1000.0)),
            QStringLiteral("AIC/d"),
            nextTarget, totalEmpireProfit, true,
            QStringLiteral("Current active empire net profit is %1/day. Compounding cashflow funds faster expansion.")
                .arg(qRound(totalEmpireProfit))
        });
    }

    const int liveBaseCount = std::max<int>(1, company.sites.size());
    if (liveBaseCount == 1) {
        push({
            QStringLiteral("warchest:base2"),
            QStringLiteral("GROWTH"),
            QStringLiteral("Phase 2"),
            QStringLiteral("Build Base #2 War Chest (250k)"),
            QStringLiteral("AIC"),
            250000, cash, true,
            QStringLiteral("Liquid reserve to purchase HQ upgrade materials + construction mats for your 2nd base.")
        });
        push({
            QStringLiteral("settle:base2"),
            QStringLiteral("GROWTH"),
            QStringLiteral("Phase 3"),
            QStringLiteral("Scout & Settle Base #2 (use 04. FINDER)"),
            QStringLiteral("Bases"),
            2, 1, false,
            QStringLiteral("Use 04. FINDER to pick a normal-environment planet near %1 with complementary COGC & resources.").arg(ex)
        });
    }

    if (!hasSettlersOrHigher && totalEmpireProfit >= 20000.0) {
        push({
            QStringLiteral("tier:settlers"),
            QStringLiteral("GROWTH"),
            QStringLiteral("Phase 3"),
            QStringLiteral("Upgrade to Settler Tier (HB2 + Settler Industry)"),
            QStringLiteral("Milestone"),
            1, 0, false,
            QStringLiteral("With >20k/day net profit, Settler-tier production unlocks higher-margin, lower-competition markets.")
        });
    }

    // Sort: URGENT -> PROFIT -> GROWTH
    auto rank = [](const QString &sev) {
        if (sev == QStringLiteral("URGENT")) return 0;
        if (sev == QStringLiteral("PROFIT")) return 1;
        return 2;
    };
    std::sort(out.begin(), out.end(), [&](const SuggestedGoal &a, const SuggestedGoal &b) {
        return rank(a.severity) < rank(b.severity);
    });
    return out;
}

} // namespace prun
