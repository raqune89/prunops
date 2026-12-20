#include "galaxyindex.h"
#include "simulation.h"

#include <QQueue>
#include <algorithm>

namespace prun {

QString GalaxyIndex::exchangeSystemNaturalId(const QString &exchange) {
    const QString ex = exchange.toUpper();
    if (ex == QStringLiteral("AI1")) return QStringLiteral("ZV-307");
    if (ex == QStringLiteral("CI1")) return QStringLiteral("UV-351");
    if (ex == QStringLiteral("NC1")) return QStringLiteral("OT-580");
    if (ex == QStringLiteral("IC1")) return QStringLiteral("VH-331");
    if (ex == QStringLiteral("CI2")) return QStringLiteral("AM-783");
    if (ex == QStringLiteral("NC2")) return QStringLiteral("TD-203");
    return QStringLiteral("ZV-307");
}

bool GalaxyIndex::isNormalEnvironment(const PlanetInfo &p) {
    return p.surface
        && p.gravity >= 0.25 && p.gravity <= 2.5
        && p.temperature >= -25.0 && p.temperature <= 75.0
        && p.pressure >= 0.25 && p.pressure <= 2.0;
}

void GalaxyIndex::setSystems(const QVector<StarSystem> &systems) {
    m_systemsById.clear();
    m_systemIdByNaturalId.clear();
    for (const auto &s : systems) {
        m_systemsById[s.systemId] = s;
        if (!s.naturalId.isEmpty())
            m_systemIdByNaturalId[s.naturalId] = s.systemId;
    }
}

void GalaxyIndex::setPlanets(const QVector<PlanetInfo> &planets) {
    m_planets = planets;
}

QHash<QString, int> GalaxyIndex::computeJumpsFromExchange(const QString &exchange) const {
    QHash<QString, int> dist;
    const QString startNat = exchangeSystemNaturalId(exchange);
    const QString startId = m_systemIdByNaturalId.value(startNat);
    if (startId.isEmpty())
        return dist;

    QQueue<QString> q;
    dist[startId] = 0;
    q.enqueue(startId);
    while (!q.isEmpty()) {
        const QString cur = q.dequeue();
        const int d = dist.value(cur);
        const auto it = m_systemsById.constFind(cur);
        if (it == m_systemsById.constEnd())
            continue;
        for (const QString &next : it->connections) {
            if (!dist.contains(next)) {
                dist[next] = d + 1;
                q.enqueue(next);
            }
        }
    }
    return dist;
}

QVector<PlanetInfo> GalaxyIndex::search(const PlanetFilter &filter) const {
    const QHash<QString, int> jumps = computeJumpsFromExchange(filter.exchange);
    const QString qLower = filter.query.trimmed().toLower();
    const QString resUpper = filter.resourceTicker.trimmed().toUpper();
    const QString cogcUpper = filter.cogcFilter.trimmed().toUpper();

    struct Ranked {
        PlanetInfo planet;
        double matchFactor = 0.0;
    };
    QVector<Ranked> matches;

    for (const PlanetInfo &src : m_planets) {
        if (!qLower.isEmpty()) {
            const bool idMatch = src.naturalId.toLower().contains(qLower);
            const bool nameMatch = src.name.toLower().contains(qLower);
            if (!idMatch && !nameMatch)
                continue;
        }
        if (filter.fertileOnly && src.fertility <= -1.0)
            continue;
        if (filter.normalEnvOnly && !isNormalEnvironment(src))
            continue;
        if (!cogcUpper.isEmpty() && !src.activeCogc.toUpper().contains(cogcUpper))
            continue;

        const int j = jumps.value(src.systemId, -1);
        if (filter.maxJumps < 99 && (j < 0 || j > filter.maxJumps))
            continue;

        double resFactor = 0.0;
        if (!resUpper.isEmpty()) {
            bool found = false;
            for (const auto &r : src.resources) {
                if (r.ticker.compare(resUpper, Qt::CaseInsensitive) == 0
                    && r.factor * 100.0 >= filter.minConcentrationPct) {
                    found = true;
                    resFactor = std::max(resFactor, r.factor);
                }
            }
            if (!found)
                continue;
        }

        PlanetInfo p = src;
        p.jumpsToExchange = j;
        matches.push_back({p, resFactor});
    }

    std::sort(matches.begin(), matches.end(), [&](const Ranked &a, const Ranked &b) {
        const int ja = a.planet.jumpsToExchange < 0 ? 999 : a.planet.jumpsToExchange;
        const int jb = b.planet.jumpsToExchange < 0 ? 999 : b.planet.jumpsToExchange;
        if (ja != jb)
            return ja < jb;
        if (!resUpper.isEmpty() && a.matchFactor != b.matchFactor)
            return a.matchFactor > b.matchFactor;
        if (a.planet.fertility != b.planet.fertility)
            return a.planet.fertility > b.planet.fertility;
        return a.planet.naturalId < b.planet.naturalId;
    });

    QVector<PlanetInfo> out;
    const int limit = std::min<int>(matches.size(), std::max(1, filter.maxResults));
    out.reserve(limit);
    for (int i = 0; i < limit; ++i)
        out.push_back(matches[i].planet);
    return out;
}

} // namespace prun
