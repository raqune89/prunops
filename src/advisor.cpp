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
    const QVector<GoalItem> &existingGoals,
    int maxGoals) {

    QVector<SuggestedGoal> out;
    QSet<QString> existingTitles;
    QSet<QString> existingActiveKeys;
    for (const auto &g : existingGoals) {
        existingTitles.insert(g.title.trimmed().toLower());
        if (!g.archived && !g.checkKey.isEmpty())
            existingActiveKeys.insert(g.checkKey);
    }

    auto push = [&](const SuggestedGoal &s) {
        if (existingTitles.contains(s.title.trimmed().toLower()))
            return;
        if (existingActiveKeys.contains(s.key))
            return;
        for (const auto &prev : out) {
            if (prev.key == s.key)
                return;
        }
        out.push_back(s);
    };

    const QString &ex = settings.exchange;
    const QString cur = ex.startsWith(QStringLiteral("AI")) ? QStringLiteral("AIC")
                      : ex.startsWith(QStringLiteral("CI")) ? QStringLiteral("CIS")
                      : ex.startsWith(QStringLiteral("NC")) ? QStringLiteral("NCC")
                                                            : QStringLiteral("ICA");
    const double cash = company.balances.value(cur, 0.0);

    // Aggregate base storage for burn/fuel/surplus checks
    QHash<QString, double> baseStock;
    for (const auto &st : company.storages) {
        if (st.type == QStringLiteral("STORE")) {
            for (const auto &it : st.items)
                baseStock[it.ticker] += it.amount;
        }
    }

    // 1. URGENT: Low consumable runway (< 7 days) + WATCH buffer top-up (< 14 days)
    QStringList watchTickers;
    double watchTotalCost = 0.0;
    double minWatchDays = 14.0;
    for (const auto &b : company.burnRows) {
        if (b.dailyConsumption <= 0.0)
            continue;
        const double stock = b.stock > 0.0 ? b.stock : baseStock.value(b.ticker, 0.0);
        const double days = stock / b.dailyConsumption;
        const int buy14 = std::max(1, static_cast<int>(qCeil(14.0 * b.dailyConsumption - stock)));
        const double cost = buy14 * gameData.priceFor(b.ticker, ex, QStringLiteral("Ask"));
        if (days < 7.0) {
            push({
                QStringLiteral("burn:%1:%2").arg(b.planetId, b.ticker),
                QStringLiteral("URGENT"),
                QStringLiteral("Phase 0"),
                QStringLiteral("Restock %1 on %2 (buy %3)").arg(b.ticker, b.planetName).arg(buy14),
                QStringLiteral("Milestone"),
                7.0, std::max(0.0, days), false,
                QStringLiteral("Only %1d left (~%2 %3 at %4). Prevent workforce starvation.")
                    .arg(days, 0, 'f', 1).arg(qRound(cost)).arg(cur, ex)
            });
        }
        // Include ALL <14d items (even <7d) so burn:watch never falsely resolves if stock worsens below 7d
        if (days < 14.0) {
            watchTickers << QStringLiteral("%1 (%2d)").arg(b.ticker).arg(days, 0, 'f', 1);
            watchTotalCost += cost;
            minWatchDays = std::min(minWatchDays, days);
        }
    }
    if (!watchTickers.isEmpty()) {
        push({
            QStringLiteral("burn:watch"),
            QStringLiteral("PROFIT"),
            QStringLiteral("Phase 0"),
            QStringLiteral("Top up consumables to 14d buffer (%1)").arg(watchTickers.join(QStringLiteral(", "))),
            QStringLiteral("Milestone"),
            14.0, std::max(0.0, minWatchDays), false,
            QStringLiteral("Keep 14+ days of consumables on hand (~%1 %2 at %3) to avoid emergency CX Ask buys.")
                .arg(qRound(watchTotalCost)).arg(cur, ex)
        });
    }

    // 2. URGENT: Idle production lines (or low queue depth <= 1 queued)
    for (const auto &pl : company.productionLines) {
        if (pl.activeOrders == 0 && pl.capacity > 0) {
            push({
                QStringLiteral("idle:%1:%2").arg(pl.planetId, pl.type),
                QStringLiteral("URGENT"),
                QStringLiteral("Phase 0"),
                QStringLiteral("Queue orders on %1 (%2 idle)").arg(pl.planetId, pl.type),
                QStringLiteral("Milestone"),
                1.0, 0.0, false,
                QStringLiteral("0 active orders (%1 queued). Idle buildings still degrade daily.").arg(pl.queuedOrders)
            });
        }
        // Independent check so lowq never falsely resolves if a line stalls to 0 active orders
        if (pl.queuedOrders <= 1 && pl.capacity > 0) {
            push({
                QStringLiteral("lowq:%1:%2").arg(pl.planetId, pl.type),
                QStringLiteral("URGENT"),
                QStringLiteral("Phase 0"),
                QStringLiteral("Top up %1 queue on %2 (%3 queued)").arg(pl.type, pl.planetId).arg(pl.queuedOrders),
                QStringLiteral("Milestone"),
                2.0, static_cast<double>(std::max(0, pl.queuedOrders)), false,
                QStringLiteral("Only %1 order(s) queued — top up before production stalls overnight.").arg(pl.queuedOrders)
            });
        }
    }

    // 3. URGENT: Buildings at or below 80% condition (matches 01. OPS REPAIRS threshold)
    for (const auto &site : company.sites) {
        int needRepair = 0;
        double lowest = 1.0;
        for (const auto &b : site.buildings) {
            if (b.condition <= 0.80) {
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
                1.0, 0.0, false,
                QStringLiteral("Lowest condition is %1%. Repairing at ≤80% preserves efficiency and avoids rounding waste.")
                    .arg(qRound(lowest * 100.0))
            });
        }
    }

    // 4. URGENT: Low ship FTL fuel or low base fuel reserve
    for (const auto &sh : company.ships) {
        if (sh.ftlFuel > 0.0 && sh.ftlFuel < 150.0) {
            push({
                QStringLiteral("fuel:%1").arg(sh.registration),
                QStringLiteral("URGENT"),
                QStringLiteral("Phase 0"),
                QStringLiteral("Refuel %1 (%2 FF left)").arg(sh.registration).arg(qRound(sh.ftlFuel)),
                QStringLiteral("Milestone"),
                150.0, sh.ftlFuel, false,
                QStringLiteral("Below 150 FF — top up FTL fuel before next inter-system haul.")
            });
        }
    }
    if (baseStock.contains(QStringLiteral("FF")) && baseStock.value(QStringLiteral("FF")) < 100.0) {
        push({
            QStringLiteral("fuel:base"),
            QStringLiteral("URGENT"),
            QStringLiteral("Phase 0"),
            QStringLiteral("Restock base FF fuel reserve (%1 FF on base)").arg(qRound(baseStock.value(QStringLiteral("FF")))),
            QStringLiteral("Milestone"),
            100.0, std::max(0.0, baseStock.value(QStringLiteral("FF"))), false,
            QStringLiteral("Keep 150+ FF reserve on your home base so ships never get stranded after a haul.")
        });
    }

    // 5. Simulate active plans for PROFIT & GROWTH insights
    double totalEmpireProfit = 0.0;
    bool hasSettlersOrHigher = false;
    // Also detect Settler+ buildings directly from live FIO sites (even before syncing base plans!)
    for (const auto &site : company.sites) {
        for (auto it = site.buildingCounts.cbegin(); it != site.buildingCounts.cend(); ++it) {
            if (it.value() <= 0)
                continue;
            const auto habCap = SimulationEngine::habitationCapacity(it.key());
            for (int t = Settler; t < WorkforceCount; ++t) {
                if (habCap[t] > 0)
                    hasSettlersOrHigher = true;
            }
            if (gameData.buildings.contains(it.key())) {
                const auto &bi = gameData.buildings.value(it.key());
                for (int t = Settler; t < WorkforceCount; ++t) {
                    if (bi.workforce[t] > 0)
                        hasSettlersOrHigher = true;
                }
            }
        }
    }
    QSet<QString> seenExpertCategories;

    for (const auto &plan : plans) {
        if (!plan.activeInEmpire)
            continue;
        const PlanetInfo planet = gameData.planetsById.value(plan.planetId);
        const SimulationResult baseSim = SimulationEngine::simulate(
            plan, planet, gameData, ex, settings.buyMode, settings.sellMode);
        totalEmpireProfit += baseSim.dailyNetProfit;
        for (int t = Settler; t < WorkforceCount; ++t) {
            if (baseSim.workforceRequired[t] > 0)
                hasSettlersOrHigher = true;
        }

        // 5a. Housing shortage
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
                    static_cast<double>(baseSim.workforceRequired[t]),
                    static_cast<double>(baseSim.workforceCapacity[t]),
                    false,
                    QStringLiteral("Under-housed workforce linearly reduces production efficiency across your base.")
                });
            }
        }

        // 5b. Profitable disabled luxuries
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
                        1.0, 0.0, false,
                        QStringLiteral("Live simulation shows enabling this luxury increases net profit by +%1 %2/day.")
                            .arg(qRound(gain)).arg(cur)
                    });
                }
            }
        }

        // 5c. Recommend activating first Expert in the base's dominant industry
        const auto liveExperts = SimulationEngine::inferLiveExpertsForPlanet(plan.planetId, company, planet, gameData);
        QHash<QString, int> expArea;
        for (auto it = plan.buildings.cbegin(); it != plan.buildings.cend(); ++it) {
            if (gameData.buildings.contains(it.key())) {
                const auto &bi = gameData.buildings.value(it.key());
                if (!bi.expertise.isEmpty())
                    expArea[bi.expertise] += bi.areaCost * it.value();
            }
        }
        QString topExp;
        int topExpArea = 0;
        for (auto it = expArea.cbegin(); it != expArea.cend(); ++it) {
            if (it.value() > topExpArea) {
                topExpArea = it.value();
                topExp = it.key();
            }
        }
        const int activeTopExperts = std::max(plan.experts.value(topExp, 0), liveExperts.value(topExp, 0));
        if (!topExp.isEmpty() && activeTopExperts == 0 && !seenExpertCategories.contains(topExp)) {
            seenExpertCategories.insert(topExp);
            QString niceExp = topExp;
            niceExp.replace('_', ' ');
            push({
                QStringLiteral("expert:%1:%2").arg(plan.id, topExp),
                QStringLiteral("PROFIT"),
                QStringLiteral("Phase 1"),
                QStringLiteral("Assign 1st %1 Expert on %2").arg(niceExp, baseSim.planetName),
                QStringLiteral("Expert"),
                1.0, 0.0, false,
                QStringLiteral("Free +3.06% permanent efficiency boost on your largest industry on %1 (check EXP %2 in APEX).")
                    .arg(baseSim.planetName, baseSim.planetId)
            });
        }

        // 5d. Unused base area -> evaluate candidate expansions & pick best marginal ROI
        const int freeArea = baseSim.areaLimit - baseSim.areaUsed;
        if (freeArea >= 50) {
            struct ExpansionOpt {
                QString bld;
                double gain = 0.0;
                double cost = 0.0;
                double payback = 9999.0;
            };
            QVector<ExpansionOpt> opts;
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
                for (int t = 0; t < WorkforceCount; ++t) {
                    const int newReq = baseSim.workforceRequired[t] + bi.workforce[t];
                    if (newReq > baseSim.workforceCapacity[t])
                        trial.buildings[QStringLiteral("HB%1").arg(t + 1)] += 1;
                }
                const SimulationResult trialSim = SimulationEngine::simulate(
                    trial, planet, gameData, ex, settings.buyMode, settings.sellMode);
                const double gain = trialSim.dailyNetProfit - baseSim.dailyNetProfit;
                const double cost = trialSim.totalCapEx - baseSim.totalCapEx;
                const double pb = (gain > 0.0 && cost > 0.0) ? (cost / gain) : 9999.0;
                if (gain > 400.0 && pb < 120.0)
                    opts.push_back({it.key(), gain, cost, pb});
            }
            std::sort(opts.begin(), opts.end(), [](const ExpansionOpt &a, const ExpansionOpt &b) {
                return a.payback < b.payback;
            });

            if (!opts.isEmpty()) {
                const auto &best = opts.first();
                push({
                    QStringLiteral("expand:%1:%2").arg(plan.id, best.bld),
                    QStringLiteral("PROFIT"),
                    QStringLiteral("Phase 1"),
                    QStringLiteral("Expand %1 with +%2 (+%3/d, %4d ROI)")
                        .arg(baseSim.planetName, best.bld).arg(qRound(best.gain)).arg(best.payback, 0, 'f', 1),
                    QStringLiteral("AIC"),
                    static_cast<double>(qRound(best.cost)), cash, true,
                    QStringLiteral("Highest marginal ROI expansion on %1 (%2 free Area). Estimated CapEx: %3 %4.")
                        .arg(baseSim.planetName).arg(freeArea).arg(qRound(best.cost)).arg(cur)
                });
            }
            if (opts.size() >= 2) {
                const auto &alt = opts[1];
                push({
                    QStringLiteral("expand2:%1:%2").arg(plan.id, alt.bld),
                    QStringLiteral("PROFIT"),
                    QStringLiteral("Phase 1"),
                    QStringLiteral("Secondary expansion: +%1 on %2 (+%3/d, %4d ROI)")
                        .arg(alt.bld, baseSim.planetName).arg(qRound(alt.gain)).arg(alt.payback, 0, 'f', 1),
                    QStringLiteral("AIC"),
                    static_cast<double>(qRound(alt.cost)), cash, true,
                    QStringLiteral("Alternative profitable expansion to diversify %1 output. Estimated CapEx: %2 %3.")
                        .arg(baseSim.planetName).arg(qRound(alt.cost)).arg(cur)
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
                    QStringLiteral("Currently using %1/%2 Area. Filling your plot multiplies cashflow before buying another permit.")
                        .arg(baseSim.areaUsed).arg(baseSim.areaLimit)
                });
            }
        }
    }

    // 6. Cash cushion check if low liquid cash (< 25k)
    if (cash > 0.0 && cash < 25000.0) {
        push({
            QStringLiteral("cash:cushion"),
            QStringLiteral("PROFIT"),
            QStringLiteral("Phase 0"),
            QStringLiteral("Build 25k %1 operating cash cushion").arg(cur),
            QStringLiteral("AIC"),
            25000.0, cash, true,
            QStringLiteral("Keep at least 25,000 %1 liquid for fuel, consumables, and emergency inputs.").arg(cur)
        });
    }

    // 7. Cashflow & Base #2 / Tier-up / Corp milestones
    if (totalEmpireProfit > 0.0) {
        const double nextTarget = totalEmpireProfit < 15000.0 ? 20000.0
                                : (totalEmpireProfit < 30000.0 ? 35000.0
                                : (totalEmpireProfit < 60000.0 ? 75000.0 : 120000.0));
        push({
            QStringLiteral("cashflow:%1").arg(qRound(nextTarget)),
            QStringLiteral("GROWTH"),
            QStringLiteral("Phase 1"),
            QStringLiteral("Reach %1k %2/day Empire Net Profit").arg(qRound(nextTarget / 1000.0)).arg(cur),
            QStringLiteral("AIC/d"),
            nextTarget, totalEmpireProfit, true,
            QStringLiteral("Active empire net profit is %1 %2/day. Compounding profit accelerates Base #2.").arg(qRound(totalEmpireProfit)).arg(cur)
        });
    }

    const int liveBaseCount = std::max<int>(1, company.sites.size());
    if (liveBaseCount == 1) {
        push({
            QStringLiteral("warchest:base2"),
            QStringLiteral("GROWTH"),
            QStringLiteral("Phase 2"),
            QStringLiteral("Build Base #2 War Chest (250k %1)").arg(cur),
            QStringLiteral("AIC"),
            250000.0, cash, true,
            QStringLiteral("Liquid reserve for HQ upgrade materials + construction prefabs for Base #2.")
        });
        push({
            QStringLiteral("settle:base2"),
            QStringLiteral("GROWTH"),
            QStringLiteral("Phase 3"),
            QStringLiteral("Scout & Settle Base #2 (use 04. FINDER)"),
            QStringLiteral("Bases"),
            2.0, static_cast<double>(liveBaseCount), true,
            QStringLiteral("Filter 04. FINDER for a Normal Env planet near %1 with complementary COGC & deposits.").arg(ex)
        });
    }

    if (!hasSettlersOrHigher) {
        push({
            QStringLiteral("tier:settlers"),
            QStringLiteral("GROWTH"),
            QStringLiteral("Phase 3"),
            QStringLiteral("Plan Settler Tier Transition (HB2 + Settler Industry)"),
            QStringLiteral("Milestone"),
            1.0, 0.0, false,
            QStringLiteral("Use 05. MARKET (Tier: SET) and 02. PLAN to prototype a higher-margin Settler production line.")
        });
    }

    if (company.tier.compare(QStringLiteral("TRIAL"), Qt::CaseInsensitive) == 0
        || company.tier.compare(QStringLiteral("BASIC"), Qt::CaseInsensitive) == 0) {
        push({
            QStringLiteral("acct:corp"),
            QStringLiteral("GROWTH"),
            QStringLiteral("Phase 2"),
            QStringLiteral("Evaluate Corporation / PRO Upgrade"),
            QStringLiteral("Milestone"),
            1.0, 0.0, false,
            QStringLiteral("Currently on %1 tier. Revisit joining a Corp or upgrading to PRO once Base #1 is full.").arg(company.tier)
        });
    }

    // Prioritize: URGENT -> PROFIT -> GROWTH, then cap cleanly at maxGoals
    auto rank = [](const QString &sev) {
        if (sev == QStringLiteral("URGENT")) return 0;
        if (sev == QStringLiteral("PROFIT")) return 1;
        return 2;
    };
    std::stable_sort(out.begin(), out.end(), [&](const SuggestedGoal &a, const SuggestedGoal &b) {
        return rank(a.severity) < rank(b.severity);
    });
    if (maxGoals > 0 && out.size() > maxGoals)
        out.resize(maxGoals);
    return out;
}

} // namespace prun
