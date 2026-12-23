#pragma once

#include "models.h"

#include <QString>
#include <QVector>

namespace prun {

// Atomic JSON persistence for user plans, goals, daily metrics, haul list, and
// app settings. Uses QSaveFile with direct-write fallback disabled so writes
// never truncate existing data on failure.
class PlanStore {
public:
    explicit PlanStore(const QString &dataDir = {}, const QString &envImportPath = {});

    QString dataDir() const { return m_dataDir; }
    void setReadOnly(bool ro) { m_readOnly = ro; }
    bool isReadOnly() const { return m_readOnly; }

    AppSettings loadSettings() const;
    bool saveSettings(const AppSettings &settings) const;

    QVector<BasePlan> loadPlans() const;
    bool savePlans(const QVector<BasePlan> &plans) const;

    QVector<GoalItem> loadGoals() const;
    bool saveGoals(const QVector<GoalItem> &goals) const;

    QVector<DailyMetric> loadMetrics() const;
    bool saveMetrics(const QVector<DailyMetric> &metrics) const;

    QVector<HaulItem> loadHaul() const;
    bool saveHaul(const QVector<HaulItem> &haul) const;

    QVector<ShoppingItem> loadShopping() const;
    bool saveShopping(const QVector<ShoppingItem> &items) const;

    QVector<FlightPlan> loadFlights() const;
    bool saveFlights(const QVector<FlightPlan> &flights) const;

    static QVector<BasePlan> defaultPlans();
    static QVector<GoalItem> defaultGoals();
    static QVector<DailyMetric> defaultMetrics();
    static QVector<HaulItem> defaultHaul();

    static bool writeJsonAtomic(const QString &path, const QByteArray &bytes);
    static QHash<QString, QString> parseDotEnv(const QString &path);

private:
    QString m_dataDir;
    QString m_envImportPath;
    bool m_readOnly = false;
};

} // namespace prun
