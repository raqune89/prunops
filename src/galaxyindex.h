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

struct ResolvedLocation {
    QString locationId;
    QString label;
    QString systemId;
    QString systemNaturalId;
    QString systemName;
    bool isStation = false;
    QString exchangeCode;
    double gravity = 1.0;
    bool valid = false;
};

struct RouteResult {
    bool reachable = false;
    bool sameSystem = false;
    int jumpCount = 0;
    double totalParsecs = 0.0;
    QStringList systemIds;
    QStringList systemNaturalIds;
    QVector<double> hopParsecs;
};

class GalaxyIndex {
public:
    static QString exchangeSystemNaturalId(const QString &exchange);
    static QString exchangeCodeForSystemNaturalId(const QString &natId);
    static QString exchangeStationName(const QString &exchange);
    static bool isNormalEnvironment(const PlanetInfo &planet);
    static double jumpDistanceParsecs(const StarSystem &a, const StarSystem &b);

    void setSystems(const QVector<StarSystem> &systems);
    void setPlanets(const QVector<PlanetInfo> &planets);

    int planetCount() const { return m_planets.size(); }
    int systemCount() const { return m_systemsById.size(); }
    const QHash<QString, StarSystem> &systemsById() const { return m_systemsById; }
    const QVector<PlanetInfo> &planets() const { return m_planets; }
    QString systemIdForNaturalId(const QString &natId) const;
    QVector<PlanetInfo> planetsInSystem(const QString &systemId) const;

    // BFS jump distances from the given CX exchange hub (systemId -> jumps).
    QHash<QString, int> computeJumpsFromExchange(const QString &exchange) const;

    // Dijkstra shortest path between two star systems weighted by exact FIO parsec distance.
    RouteResult findRoute(const QString &fromSystemId, const QString &toSystemId) const;

    // Resolve CX code, planet natural ID, planet name, system natural ID, or FIO location string.
    ResolvedLocation resolveLocation(const QString &idOrName, const CompanySnapshot &company,
                                     const GameData &gameData) const;

    // Filter and rank planets (sorted by jumps, then matching resource/fertility).
    QVector<PlanetInfo> search(const PlanetFilter &filter) const;

private:
    QHash<QString, StarSystem> m_systemsById;
    QHash<QString, QString> m_systemIdByNaturalId;
    QVector<PlanetInfo> m_planets;
};

} // namespace prun
