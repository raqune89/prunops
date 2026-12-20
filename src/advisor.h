#pragma once

#include "models.h"

#include <QString>
#include <QVector>

namespace prun {

struct SuggestedGoal {
    QString key;       // stable dedupe key
    QString severity;  // "URGENT", "PROFIT", "GROWTH"
    QString phase;     // "Phase 0", "Phase 1", "Phase 2", "Phase 3"
    QString title;
    QString type;      // "AIC", "AIC/d", "Area", "Bases", "Expert", "Milestone"
    double target = 0.0;
    double current = 0.0;
    bool autoLink = false;
    QString rationale;
};

// Inspects any player's live FIO company snapshot, active plans, and market
// prices to generate up to maxGoals prioritized, mathematically verified goals.
class AdvisorEngine {
public:
    static QString detectExchangeFromBalances(const QHash<QString, double> &balances,
                                              const QString &fallback = QStringLiteral("AI1"));

    static QVector<SuggestedGoal> suggestGoals(
        const CompanySnapshot &company,
        const QVector<BasePlan> &plans,
        const GameData &gameData,
        const AppSettings &settings,
        const QVector<GoalItem> &existingGoals = {},
        int maxGoals = 10);
};

} // namespace prun
