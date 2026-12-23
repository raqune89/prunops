#include "galaxyindex.h"
#include "simulation.h"

#include <QQueue>
#include <QRegularExpression>
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace prun {

QString GalaxyIndex::exchangeSystemNaturalId(const QString &exchange) {
    const QString ex = exchange.toUpper();
    if (ex == QStringLiteral("AI1") || ex == QStringLiteral("ANT")) return QStringLiteral("ZV-307");
    if (ex == QStringLiteral("CI1") || ex == QStringLiteral("BEN")) return QStringLiteral("UV-351");
    if (ex == QStringLiteral("NC1") || ex == QStringLiteral("MOR")) return QStringLiteral("OT-580");
    if (ex == QStringLiteral("IC1") || ex == QStringLiteral("HRT")) return QStringLiteral("VH-331");
    if (ex == QStringLiteral("CI2") || ex == QStringLiteral("ARC")) return QStringLiteral("AM-783");
    if (ex == QStringLiteral("NC2") || ex == QStringLiteral("HUB")) return QStringLiteral("TD-203");
    return QStringLiteral("ZV-307");
}

QString GalaxyIndex::exchangeCodeForSystemNaturalId(const QString &natId) {
    const QString n = natId.toUpper();
    if (n == QStringLiteral("ZV-307")) return QStringLiteral("AI1");
    if (n == QStringLiteral("UV-351")) return QStringLiteral("CI1");
    if (n == QStringLiteral("OT-580")) return QStringLiteral("NC1");
    if (n == QStringLiteral("VH-331")) return QStringLiteral("IC1");
    if (n == QStringLiteral("AM-783")) return QStringLiteral("CI2");
    if (n == QStringLiteral("TD-203")) return QStringLiteral("NC2");
    return {};
}

QString GalaxyIndex::exchangeStationName(const QString &exchange) {
    const QString ex = exchange.toUpper();
    if (ex == QStringLiteral("AI1") || ex == QStringLiteral("ANT")) return QStringLiteral("Antares Station (AI1)");
    if (ex == QStringLiteral("CI1") || ex == QStringLiteral("BEN")) return QStringLiteral("Benten Station (CI1)");
    if (ex == QStringLiteral("NC1") || ex == QStringLiteral("MOR")) return QStringLiteral("Moria Station (NC1)");
    if (ex == QStringLiteral("IC1") || ex == QStringLiteral("HRT")) return QStringLiteral("Hortus Station (IC1)");
    if (ex == QStringLiteral("CI2") || ex == QStringLiteral("ARC")) return QStringLiteral("Arclight Station (CI2)");
    if (ex == QStringLiteral("NC2") || ex == QStringLiteral("HUB")) return QStringLiteral("Hubur Station (NC2)");
    return exchange;
}

double GalaxyIndex::jumpDistanceParsecs(const StarSystem &a, const StarSystem &b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    const double dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz) / 12.0;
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

QString GalaxyIndex::systemIdForNaturalId(const QString &natId) const {
    return m_systemIdByNaturalId.value(natId.trimmed().toUpper());
}

QVector<PlanetInfo> GalaxyIndex::planetsInSystem(const QString &systemId) const {
    QVector<PlanetInfo> out;
    if (systemId.isEmpty())
        return out;
    for (const PlanetInfo &p : m_planets) {
        if (p.systemId == systemId)
            out.push_back(p);
    }
    std::sort(out.begin(), out.end(), [](const PlanetInfo &a, const PlanetInfo &b) {
        return a.naturalId < b.naturalId;
    });
    return out;
}

RouteResult GalaxyIndex::findRoute(const QString &fromSystemId, const QString &toSystemId) const {
    RouteResult res;
    if (fromSystemId.isEmpty() || toSystemId.isEmpty())
        return res;
    if (!m_systemsById.contains(fromSystemId) || !m_systemsById.contains(toSystemId))
        return res;
    if (fromSystemId == toSystemId) {
        res.reachable = true;
        res.sameSystem = true;
        res.jumpCount = 0;
        res.totalParsecs = 0.0;
        res.systemIds << fromSystemId;
        res.systemNaturalIds << m_systemsById.value(fromSystemId).naturalId;
        return res;
    }

    struct Node {
        double dist = 0.0;
        QString id;
        bool operator>(const Node &other) const { return dist > other.dist; }
    };

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;
    QHash<QString, double> bestDist;
    QHash<QString, QString> prev;
    bestDist[fromSystemId] = 0.0;
    pq.push({0.0, fromSystemId});

    while (!pq.empty()) {
        const Node cur = pq.top();
        pq.pop();
        if (cur.dist > bestDist.value(cur.id, std::numeric_limits<double>::infinity()))
            continue;
        if (cur.id == toSystemId)
            break;
        const auto sysIt = m_systemsById.constFind(cur.id);
        if (sysIt == m_systemsById.constEnd())
            continue;
        for (const QString &nextId : sysIt->connections) {
            const auto nextIt = m_systemsById.constFind(nextId);
            if (nextIt == m_systemsById.constEnd())
                continue;
            double hop = jumpDistanceParsecs(*sysIt, *nextIt);
            if (hop <= 0.0)
                hop = 1.0; // fallback for unpositioned test graphs
            const double nd = cur.dist + hop;
            if (nd + 1e-9 < bestDist.value(nextId, std::numeric_limits<double>::infinity())) {
                bestDist[nextId] = nd;
                prev[nextId] = cur.id;
                pq.push({nd, nextId});
            }
        }
    }

    if (!prev.contains(toSystemId))
        return res;

    QStringList rev;
    QString walk = toSystemId;
    while (!walk.isEmpty()) {
        rev << walk;
        if (walk == fromSystemId)
            break;
        walk = prev.value(walk);
    }
    std::reverse(rev.begin(), rev.end());

    res.reachable = true;
    res.sameSystem = false;
    res.systemIds = rev;
    res.jumpCount = std::max(0, static_cast<int>(rev.size()) - 1);
    for (int i = 0; i < rev.size(); ++i) {
        res.systemNaturalIds << m_systemsById.value(rev[i]).naturalId;
        if (i + 1 < rev.size()) {
            const double pc = jumpDistanceParsecs(m_systemsById.value(rev[i]), m_systemsById.value(rev[i + 1]));
            res.hopParsecs.push_back(pc);
            res.totalParsecs += pc;
        }
    }
    return res;
}

ResolvedLocation GalaxyIndex::resolveLocation(const QString &idOrName, const CompanySnapshot &company,
                                              const GameData &gameData) const {
    ResolvedLocation out;
    const QString raw = idOrName.trimmed();
    if (raw.isEmpty())
        return out;
    const QString up = raw.toUpper();

    // 1. Direct CX codes (AI1, CI1, NC1, IC1, CI2, NC2 or ANT/BEN/MOR/HRT/ARC/HUB)
    static const QHash<QString, QString> kCxMap = {
        {QStringLiteral("AI1"), QStringLiteral("AI1")}, {QStringLiteral("ANT"), QStringLiteral("AI1")},
        {QStringLiteral("ANTARES STATION"), QStringLiteral("AI1")},
        {QStringLiteral("CI1"), QStringLiteral("CI1")}, {QStringLiteral("BEN"), QStringLiteral("CI1")},
        {QStringLiteral("BENTEN STATION"), QStringLiteral("CI1")},
        {QStringLiteral("NC1"), QStringLiteral("NC1")}, {QStringLiteral("MOR"), QStringLiteral("NC1")},
        {QStringLiteral("MORIA STATION"), QStringLiteral("NC1")},
        {QStringLiteral("IC1"), QStringLiteral("IC1")}, {QStringLiteral("HRT"), QStringLiteral("IC1")},
        {QStringLiteral("HORTUS STATION"), QStringLiteral("IC1")},
        {QStringLiteral("CI2"), QStringLiteral("CI2")}, {QStringLiteral("ARC"), QStringLiteral("CI2")},
        {QStringLiteral("ARCLIGHT STATION"), QStringLiteral("CI2")},
        {QStringLiteral("NC2"), QStringLiteral("NC2")}, {QStringLiteral("HUB"), QStringLiteral("NC2")},
        {QStringLiteral("HUBUR STATION"), QStringLiteral("NC2")},
    };
    if (kCxMap.contains(up)) {
        const QString ex = kCxMap.value(up);
        const QString nat = exchangeSystemNaturalId(ex);
        const QString sysId = m_systemIdByNaturalId.value(nat);
        const auto sys = m_systemsById.value(sysId);
        out.locationId = ex;
        out.label = exchangeStationName(ex);
        out.systemId = sysId;
        out.systemNaturalId = nat;
        out.systemName = sys.name.isEmpty() ? nat : sys.name;
        out.isStation = true;
        out.exchangeCode = ex;
        out.gravity = 0.0;
        out.valid = !sysId.isEmpty();
        return out;
    }

    auto fillFromPlanet = [&](const PlanetInfo &p) {
        const auto sys = m_systemsById.value(p.systemId);
        out.locationId = p.naturalId;
        out.label = p.name.isEmpty() || p.name == p.naturalId
                        ? p.naturalId
                        : QStringLiteral("%1 (%2)").arg(p.name, p.naturalId);
        out.systemId = p.systemId;
        out.systemNaturalId = sys.naturalId.isEmpty() ? p.naturalId.left(6) : sys.naturalId;
        out.systemName = sys.name.isEmpty() ? out.systemNaturalId : sys.name;
        out.isStation = false;
        out.gravity = p.gravity > 0.0 ? p.gravity : 1.0;
        out.valid = !out.systemId.isEmpty();
    };

    // 2. Extract planet/system natural ID from strings like "Antares IV (ZV-896) - Harmonia (ZV-896b)"
    static const QRegularExpression kPlanetNatRe(QStringLiteral(R"(\b([A-Z]{2}-\d{3}[a-z])\b)"),
                                                 QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression kSystemNatRe(QStringLiteral(R"(\b([A-Z]{2}-\d{3})\b)"),
                                                 QRegularExpression::CaseInsensitiveOption);

    const bool mentionsStation = up.contains(QStringLiteral("STATION"));
    if (mentionsStation) {
        const auto sm = kSystemNatRe.match(raw);
        if (sm.hasMatch()) {
            const QString sysNat = sm.captured(1).toUpper();
            const QString cx = exchangeCodeForSystemNaturalId(sysNat);
            const QString sysId = m_systemIdByNaturalId.value(sysNat);
            if (!cx.isEmpty()) {
                return resolveLocation(cx, company, gameData);
            }
            if (!sysId.isEmpty()) {
                const auto sys = m_systemsById.value(sysId);
                out.locationId = sysNat + QStringLiteral(":STATION");
                out.label = sys.name.isEmpty() ? sysNat + QStringLiteral(" Station")
                                               : sys.name + QStringLiteral(" Station");
                out.systemId = sysId;
                out.systemNaturalId = sysNat;
                out.systemName = sys.name;
                out.isStation = true;
                out.gravity = 0.0;
                out.valid = true;
                return out;
            }
        }
    }

    // 3. Exact planet natural ID match (or extracted from parentheses)
    QString candidateNat = raw;
    if (const auto pm = kPlanetNatRe.match(raw); pm.hasMatch())
        candidateNat = pm.captured(1);
    const QString candUpper = candidateNat.toUpper();

    for (const auto &it : gameData.planetsById) {
        if (it.naturalId.toUpper() == candUpper) {
            fillFromPlanet(it);
            if (out.valid)
                return out;
        }
    }
    for (const PlanetInfo &p : m_planets) {
        if (p.naturalId.toUpper() == candUpper) {
            fillFromPlanet(p);
            return out;
        }
    }

    // 4. Match by company base name / planet name
    for (const auto &site : company.sites) {
        if (site.planetName.compare(raw, Qt::CaseInsensitive) == 0
            || site.planetId.compare(raw, Qt::CaseInsensitive) == 0) {
            if (site.planetId != raw)
                return resolveLocation(site.planetId, company, gameData);
        }
    }
    for (const auto &p : gameData.planetsById) {
        if (p.name.compare(raw, Qt::CaseInsensitive) == 0) {
            fillFromPlanet(p);
            if (out.valid)
                return out;
        }
    }
    for (const PlanetInfo &p : m_planets) {
        if (p.name.compare(raw, Qt::CaseInsensitive) == 0) {
            fillFromPlanet(p);
            return out;
        }
    }

    // 5. System natural ID or system name fallback (orbit / CX check)
    QString sysCandidate = raw;
    if (const auto sm = kSystemNatRe.match(raw); sm.hasMatch())
        sysCandidate = sm.captured(1).toUpper();
    const QString sysId = m_systemIdByNaturalId.value(sysCandidate.toUpper());
    if (!sysId.isEmpty()) {
        const QString cx = exchangeCodeForSystemNaturalId(sysCandidate.toUpper());
        if (!cx.isEmpty() && (mentionsStation || raw.compare(cx, Qt::CaseInsensitive) == 0))
            return resolveLocation(cx, company, gameData);
        const auto sys = m_systemsById.value(sysId);
        out.locationId = sys.naturalId;
        out.label = sys.name.isEmpty() ? sys.naturalId : QStringLiteral("%1 (%2)").arg(sys.name, sys.naturalId);
        out.systemId = sysId;
        out.systemNaturalId = sys.naturalId;
        out.systemName = sys.name;
        out.isStation = mentionsStation;
        out.exchangeCode = cx;
        out.gravity = 0.0;
        out.valid = true;
        return out;
    }

    // Match by star system name
    for (const auto &s : m_systemsById) {
        if (s.name.compare(raw, Qt::CaseInsensitive) == 0 || s.systemId == raw) {
            out.locationId = s.naturalId;
            out.label = s.name.isEmpty() ? s.naturalId : QStringLiteral("%1 (%2)").arg(s.name, s.naturalId);
            out.systemId = s.systemId;
            out.systemNaturalId = s.naturalId;
            out.systemName = s.name;
            out.isStation = mentionsStation;
            out.exchangeCode = exchangeCodeForSystemNaturalId(s.naturalId);
            out.gravity = 0.0;
            out.valid = true;
            return out;
        }
    }

    return out;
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
