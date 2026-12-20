#pragma once

#include "fioclient.h"
#include "models.h"

#include <QHash>
#include <QString>
#include <QVector>

namespace prun {

struct PlanetFilter {
    QString query;
    QString exchange = QStringLiteral("AI1");
    QString resourceTicker;
    double minConcentrationPct = 0.0;
    bool fertileOnly = false;
    bool normalEnvOnly = false;
    QString cogcFilter; // empty or substring e.g. "AGRICULTURE"
    int maxJumps = 99;
    int maxResults = 150;
};

class GalaxyIndex {
public:
    static QString exchangeSystemNaturalId(const QString &exchange);
    static bool isNormalEnvironment(const PlanetInfo &planet);

    void setSystems(const QVector<StarSystem> &systems);
    void setPlanets(const QVector<PlanetInfo> &planets);

    int planetCount() const { return m_planets.size(); }
    int systemCount() const { return m_systemsById.size(); }

    // BFS jump distances from the given CX exchange hub (systemId -> jumps).
    QHash<QString, int> computeJumpsFromExchange(const QString &exchange) const;

    // Filter and rank planets (sorted by jumps, then matching resource/fertility).
    QVector<PlanetInfo> search(const PlanetFilter &filter) const;

private:
    QHash<QString, StarSystem> m_systemsById;
    QHash<QString, QString> m_systemIdByNaturalId;
    QVector<PlanetInfo> m_planets;
};

} // namespace prun
