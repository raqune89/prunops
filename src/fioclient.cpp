#include "fioclient.h"
#include "planstore.h"

#include <QDateTime>
#include <QDir>
#include <QEventLoopLocker>
#include <QFile>
#include <QFutureWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QtConcurrent>

namespace prun {

namespace {

const QString kFioBaseUrl = QStringLiteral("https://rest.fnar.net");

QByteArray readFileBytes(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

QStringList splitCsvLine(const QString &line) {
    QStringList out;
    QString cur;
    bool inQuotes = false;
    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                cur += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            out << cur.trimmed();
            cur.clear();
        } else {
            cur += c;
        }
    }
    out << cur.trimmed();
    return out;
}

QJsonObject compactPlanetToJson(const PlanetInfo &p) {
    QJsonArray resArr;
    for (const auto &r : p.resources) {
        resArr.append(QJsonObject{
            {QStringLiteral("t"), r.ticker},
            {QStringLiteral("k"), r.resourceType},
            {QStringLiteral("f"), r.factor}
        });
    }
    QJsonArray reqArr;
    for (const auto &m : p.coreBuildReqs) {
        reqArr.append(QJsonObject{{QStringLiteral("t"), m.ticker}, {QStringLiteral("a"), m.amount}});
    }
    return QJsonObject{
        {QStringLiteral("id"), p.naturalId},
        {QStringLiteral("n"), p.name},
        {QStringLiteral("sys"), p.systemId},
        {QStringLiteral("fe"), p.fertility},
        {QStringLiteral("g"), p.gravity},
        {QStringLiteral("te"), p.temperature},
        {QStringLiteral("pr"), p.pressure},
        {QStringLiteral("su"), p.surface},
        {QStringLiteral("cg"), p.activeCogc},
        {QStringLiteral("ce"), p.cogcEndsMs},
        {QStringLiteral("r"), resArr},
        {QStringLiteral("b"), reqArr}
    };
}

PlanetInfo compactJsonToPlanet(const QJsonObject &o) {
    PlanetInfo p;
    p.naturalId = o.value(QStringLiteral("id")).toString();
    p.name = o.value(QStringLiteral("n")).toString();
    p.systemId = o.value(QStringLiteral("sys")).toString();
    p.fertility = o.value(QStringLiteral("fe")).toDouble(-1.0);
    p.gravity = o.value(QStringLiteral("g")).toDouble(1.0);
    p.temperature = o.value(QStringLiteral("te")).toDouble(20.0);
    p.pressure = o.value(QStringLiteral("pr")).toDouble(1.0);
    p.surface = o.value(QStringLiteral("su")).toBool(true);
    p.activeCogc = o.value(QStringLiteral("cg")).toString();
    p.cogcEndsMs = static_cast<qint64>(o.value(QStringLiteral("ce")).toDouble(0.0));
    for (const QJsonValue &rv : o.value(QStringLiteral("r")).toArray()) {
        const QJsonObject ro = rv.toObject();
        p.resources.push_back({QString(), ro.value(QStringLiteral("t")).toString(),
                               ro.value(QStringLiteral("k")).toString(), ro.value(QStringLiteral("f")).toDouble()});
    }
    for (const QJsonValue &bv : o.value(QStringLiteral("b")).toArray()) {
        const QJsonObject bo = bv.toObject();
        p.coreBuildReqs.push_back({bo.value(QStringLiteral("t")).toString(), bo.value(QStringLiteral("a")).toDouble()});
    }
    return p;
}

} // namespace

FioClient::FioClient(const QString &cacheDir, QObject *parent)
    : QObject(parent)
    , m_cacheDir(cacheDir) {
    QDir().mkpath(m_cacheDir);
    QDir().mkpath(m_cacheDir + QStringLiteral("/planets"));
}

QString FioClient::cachePath(const QString &filename) const {
    return m_cacheDir + QStringLiteral("/") + filename;
}

void FioClient::parseMaterialsJson(const QByteArray &bytes, GameData &data) {
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isArray())
        return;
    data.materialsByTicker.clear();
    data.tickerByMaterialId.clear();
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        MaterialInfo m;
        m.ticker = o.value(QStringLiteral("Ticker")).toString();
        m.materialId = o.value(QStringLiteral("MaterialId")).toString();
        m.name = o.value(QStringLiteral("Name")).toString();
        m.category = o.value(QStringLiteral("CategoryName")).toString();
        m.weight = o.value(QStringLiteral("Weight")).toDouble();
        m.volume = o.value(QStringLiteral("Volume")).toDouble();
        if (!m.ticker.isEmpty()) {
            data.materialsByTicker[m.ticker] = m;
            if (!m.materialId.isEmpty())
                data.tickerByMaterialId[m.materialId] = m.ticker;
        }
    }
}

void FioClient::parseBuildingsJson(const QByteArray &bytes, GameData &data) {
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isArray())
        return;
    data.buildings.clear();
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        BuildingInfo b;
        b.ticker = o.value(QStringLiteral("Ticker")).toString();
        b.name = o.value(QStringLiteral("Name")).toString();
        b.areaCost = o.value(QStringLiteral("AreaCost")).toInt();
        b.expertise = o.value(QStringLiteral("Expertise")).toString();
        b.workforce[Pioneer] = o.value(QStringLiteral("Pioneers")).toInt();
        b.workforce[Settler] = o.value(QStringLiteral("Settlers")).toInt();
        b.workforce[Technician] = o.value(QStringLiteral("Technicians")).toInt();
        b.workforce[Engineer] = o.value(QStringLiteral("Engineers")).toInt();
        b.workforce[Scientist] = o.value(QStringLiteral("Scientists")).toInt();

        for (const QJsonValue &cv : o.value(QStringLiteral("BuildingCosts")).toArray()) {
            const QJsonObject co = cv.toObject();
            const QString t = co.value(QStringLiteral("CommodityTicker")).toString();
            const double a = co.value(QStringLiteral("Amount")).toDouble();
            if (!t.isEmpty() && a > 0.0)
                b.costs.push_back({t, a});
        }

        for (const QJsonValue &rv : o.value(QStringLiteral("Recipes")).toArray()) {
            const QJsonObject ro = rv.toObject();
            RecipeInfo r;
            r.buildingTicker = b.ticker;
            r.id = ro.value(QStringLiteral("StandardRecipeName")).toString();
            if (r.id.isEmpty())
                r.id = ro.value(QStringLiteral("BuildingRecipeId")).toString();
            r.name = ro.value(QStringLiteral("RecipeName")).toString(r.id);
            r.durationHours = ro.value(QStringLiteral("DurationMs")).toDouble() / 3600000.0;
            for (const QJsonValue &iv : ro.value(QStringLiteral("Inputs")).toArray()) {
                const QJsonObject io = iv.toObject();
                r.inputs.push_back({io.value(QStringLiteral("CommodityTicker")).toString(),
                                    io.value(QStringLiteral("Amount")).toDouble()});
            }
            for (const QJsonValue &ov : ro.value(QStringLiteral("Outputs")).toArray()) {
                const QJsonObject oo = ov.toObject();
                r.outputs.push_back({oo.value(QStringLiteral("CommodityTicker")).toString(),
                                     oo.value(QStringLiteral("Amount")).toDouble()});
            }
            if (!r.outputs.isEmpty() && r.durationHours > 0.0)
                b.recipes.push_back(r);
        }

        if (!b.ticker.isEmpty())
            data.buildings[b.ticker] = b;
    }
}

void FioClient::parseWorkforceNeedsJson(const QByteArray &bytes, GameData &data) {
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isArray())
        return;
    static const QSet<QString> kLux1 = {QStringLiteral("PWO"), QStringLiteral("REP"), QStringLiteral("SC"), QStringLiteral("VG"), QStringLiteral("NST")};
    static const QSet<QString> kLux2 = {QStringLiteral("COF"), QStringLiteral("KOM"), QStringLiteral("ALE"), QStringLiteral("GIN"), QStringLiteral("WIN")};

    data.workforceNeeds.clear();
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        const int tier = workforceTierFromName(o.value(QStringLiteral("WorkforceType")).toString());
        if (tier < 0)
            continue;
        for (const QJsonValue &nv : o.value(QStringLiteral("Needs")).toArray()) {
            const QJsonObject no = nv.toObject();
            WorkforceNeed wn;
            wn.tier = tier;
            wn.ticker = no.value(QStringLiteral("MaterialTicker")).toString();
            wn.amountPer100 = no.value(QStringLiteral("Amount")).toDouble();
            if (kLux1.contains(wn.ticker)) {
                wn.isLuxury = true;
                wn.luxurySlot = 1;
            } else if (kLux2.contains(wn.ticker)) {
                wn.isLuxury = true;
                wn.luxurySlot = 2;
            }
            if (!wn.ticker.isEmpty())
                data.workforceNeeds.push_back(wn);
        }
    }
}

void FioClient::parseExchangeAllJson(const QByteArray &bytes, GameData &data) {
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isArray())
        return;
    data.pricesByExchange.clear();
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        PriceInfo p;
        p.ticker = o.value(QStringLiteral("MaterialTicker")).toString();
        p.exchange = o.value(QStringLiteral("ExchangeCode")).toString();
        p.ask = o.value(QStringLiteral("Ask")).toDouble();
        p.bid = o.value(QStringLiteral("Bid")).toDouble();
        p.avg = o.value(QStringLiteral("PriceAverage")).toDouble();
        p.mmBuy = o.value(QStringLiteral("MMBuy")).toDouble();
        p.mmSell = o.value(QStringLiteral("MMSell")).toDouble();
        p.supply = o.value(QStringLiteral("Supply")).toInt();
        p.demand = o.value(QStringLiteral("Demand")).toInt();
        p.traded = o.value(QStringLiteral("Traded")).toInt();
        if (!p.ticker.isEmpty() && !p.exchange.isEmpty())
            data.pricesByExchange[p.exchange][p.ticker] = p;
    }
}

PlanetInfo FioClient::parsePlanetObject(const QJsonObject &o, const QHash<QString, QString> &tickerByMaterialId) {
    PlanetInfo p;
    p.naturalId = o.value(QStringLiteral("PlanetNaturalId")).toString();
    p.name = o.value(QStringLiteral("PlanetName")).toString(p.naturalId);
    p.systemId = o.value(QStringLiteral("SystemId")).toString();
    p.fertility = o.value(QStringLiteral("Fertility")).toDouble(-1.0);
    p.gravity = o.value(QStringLiteral("Gravity")).toDouble(1.0);
    p.temperature = o.value(QStringLiteral("Temperature")).toDouble(20.0);
    p.pressure = o.value(QStringLiteral("Pressure")).toDouble(1.0);
    p.surface = o.value(QStringLiteral("Surface")).toBool(true);

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    qint64 bestEnd = 0;
    for (const QJsonValue &cv : o.value(QStringLiteral("COGCPrograms")).toArray()) {
        const QJsonObject co = cv.toObject();
        const qint64 start = static_cast<qint64>(co.value(QStringLiteral("StartEpochMs")).toDouble());
        const qint64 end = static_cast<qint64>(co.value(QStringLiteral("EndEpochMs")).toDouble());
        if (start <= nowMs && nowMs <= end && end >= bestEnd) {
            bestEnd = end;
            p.activeCogc = co.value(QStringLiteral("ProgramType")).toString();
            p.cogcEndsMs = end;
        }
    }

    for (const QJsonValue &rv : o.value(QStringLiteral("Resources")).toArray()) {
        const QJsonObject ro = rv.toObject();
        PlanetResource r;
        r.materialId = ro.value(QStringLiteral("MaterialId")).toString();
        r.ticker = tickerByMaterialId.value(r.materialId);
        r.resourceType = ro.value(QStringLiteral("ResourceType")).toString();
        r.factor = ro.value(QStringLiteral("Factor")).toDouble();
        p.resources.push_back(r);
    }

    for (const QJsonValue &bv : o.value(QStringLiteral("BuildRequirements")).toArray()) {
        const QJsonObject bo = bv.toObject();
        p.coreBuildReqs.push_back({bo.value(QStringLiteral("MaterialTicker")).toString(),
                                   bo.value(QStringLiteral("MaterialAmount")).toDouble()});
    }

    for (const QJsonValue &fv : o.value(QStringLiteral("ProductionFees")).toArray()) {
        const QJsonObject fo = fv.toObject();
        const QString cat = fo.value(QStringLiteral("Category")).toString();
        const QString wf = fo.value(QStringLiteral("WorkforceLevel")).toString();
        const double fee = fo.value(QStringLiteral("FeeAmount")).toDouble();
        if (!cat.isEmpty() && !wf.isEmpty() && fee > 0.0)
            p.productionFees[cat + QStringLiteral(":") + wf] = fee;
    }

    return p;
}

QVector<StarSystem> FioClient::parseSystemsJson(const QByteArray &bytes) {
    QVector<StarSystem> out;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isArray())
        return out;
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        StarSystem s;
        s.systemId = o.value(QStringLiteral("SystemId")).toString();
        s.naturalId = o.value(QStringLiteral("NaturalId")).toString();
        s.name = o.value(QStringLiteral("Name")).toString();
        s.x = o.value(QStringLiteral("PositionX")).toDouble(0.0);
        s.y = o.value(QStringLiteral("PositionY")).toDouble(0.0);
        s.z = o.value(QStringLiteral("PositionZ")).toDouble(0.0);
        s.sectorId = o.value(QStringLiteral("SectorId")).toString();
        for (const QJsonValue &cv : o.value(QStringLiteral("Connections")).toArray()) {
            const QString conn = cv.toObject().value(QStringLiteral("ConnectingId")).toString();
            if (!conn.isEmpty())
                s.connections << conn;
        }
        if (!s.systemId.isEmpty())
            out.push_back(s);
    }
    return out;
}

void FioClient::parseCompanyUserJson(const QByteArray &bytes, CompanySnapshot &company) {
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isObject())
        return;
    const QJsonObject o = doc.object();
    company.username = o.value(QStringLiteral("UserName")).toString(company.username);
    company.companyName = o.value(QStringLiteral("CompanyName")).toString(company.companyName);
    company.companyCode = o.value(QStringLiteral("CompanyCode")).toString(company.companyCode);
    company.tier = o.value(QStringLiteral("SubscriptionLevel")).toString(company.tier);
    company.syncedAtMs = static_cast<qint64>(o.value(QStringLiteral("Timestamp")).toDouble(company.syncedAtMs));
}

void FioClient::parseSitesJson(const QByteArray &bytes, CompanySnapshot &company) {
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isArray())
        return;
    company.sites.clear();
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        SiteInfo s;
        s.planetId = o.value(QStringLiteral("PlanetIdentifier")).toString();
        s.planetName = o.value(QStringLiteral("PlanetName")).toString(s.planetId);
        for (const QJsonValue &bv : o.value(QStringLiteral("Buildings")).toArray()) {
            const QJsonObject bo = bv.toObject();
            const QString t = bo.value(QStringLiteral("BuildingTicker")).toString();
            const double cond = bo.value(QStringLiteral("Condition")).toDouble(1.0);
            if (!t.isEmpty()) {
                SiteBuilding sb;
                sb.ticker = t;
                sb.condition = cond;
                const qint64 lastRep = static_cast<qint64>(bo.value(QStringLiteral("BuildingLastRepair")).toDouble(0.0));
                const qint64 created = static_cast<qint64>(bo.value(QStringLiteral("BuildingCreated")).toDouble(0.0));
                sb.lastRepairOrCreatedMs = lastRep > 0 ? lastRep : created;
                for (const QJsonValue &rv : bo.value(QStringLiteral("RepairMaterials")).toArray()) {
                    const QJsonObject ro = rv.toObject();
                    const QString rt = ro.value(QStringLiteral("MaterialTicker")).toString();
                    const double ramt = ro.value(QStringLiteral("MaterialAmount")).toDouble();
                    if (!rt.isEmpty() && ramt > 0.0)
                        sb.repairMaterials.push_back({rt, ramt});
                }
                s.buildings.push_back(sb);
                s.buildingCounts[t] += 1;
            }
        }
        company.sites.push_back(s);
    }
}

void FioClient::parseStorageJson(const QByteArray &bytes, CompanySnapshot &company) {
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isArray())
        return;
    company.storages.clear();
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        StorageInfo st;
        st.id = o.value(QStringLiteral("StorageId")).toString();
        st.name = o.value(QStringLiteral("Name")).toString();
        st.type = o.value(QStringLiteral("Type")).toString(QStringLiteral("STORE"));
        st.addressableId = o.value(QStringLiteral("AddressableId")).toString();
        st.weightCapacity = o.value(QStringLiteral("WeightCapacity")).toDouble(0.0);
        st.volumeCapacity = o.value(QStringLiteral("VolumeCapacity")).toDouble(0.0);
        st.planetOrShip = st.name.isEmpty() ? st.addressableId.left(8) : st.name;
        for (const QJsonValue &iv : o.value(QStringLiteral("StorageItems")).toArray()) {
            const QJsonObject io = iv.toObject();
            const QString t = io.value(QStringLiteral("MaterialTicker")).toString();
            const double amt = io.value(QStringLiteral("MaterialAmount")).toDouble();
            if (!t.isEmpty() && amt > 0.0)
                st.items.push_back({t, amt});
        }
        company.storages.push_back(st);
    }
}

void FioClient::parseProductionJson(const QByteArray &bytes, CompanySnapshot &company) {
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isArray())
        return;
    company.productionLines.clear();
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        ProductionLineInfo pl;
        pl.planetId = o.value(QStringLiteral("PlanetNaturalId")).toString();
        pl.type = o.value(QStringLiteral("Type")).toString();
        pl.capacity = o.value(QStringLiteral("Capacity")).toInt();
        pl.efficiency = o.value(QStringLiteral("Efficiency")).toDouble(1.0);
        pl.condition = o.value(QStringLiteral("Condition")).toDouble(1.0);
        const QJsonArray orders = o.value(QStringLiteral("Orders")).toArray();
        double totalDurationMs = 0.0;
        for (const QJsonValue &ov : orders) {
            const QJsonObject oo = ov.toObject();
            ProductionOrderInfo ord;
            ord.active = oo.value(QStringLiteral("StartedEpochMs")).toDouble() > 0.0;
            ord.durationMs = std::max(0.0, oo.value(QStringLiteral("DurationMs")).toDouble());
            totalDurationMs += ord.durationMs;
            for (const QJsonValue &iv : oo.value(QStringLiteral("Inputs")).toArray()) {
                const QJsonObject io = iv.toObject();
                const QString t = io.value(QStringLiteral("MaterialTicker")).toString();
                const double amt = io.value(QStringLiteral("MaterialAmount")).toDouble();
                if (!t.isEmpty() && amt > 0.0)
                    ord.inputs.push_back({t, amt});
            }
            for (const QJsonValue &outv : oo.value(QStringLiteral("Outputs")).toArray()) {
                const QJsonObject outo = outv.toObject();
                const QString t = outo.value(QStringLiteral("MaterialTicker")).toString();
                const double amt = outo.value(QStringLiteral("MaterialAmount")).toDouble();
                if (!t.isEmpty() && amt > 0.0)
                    ord.outputs.push_back({t, amt});
            }
            if (ord.active) {
                pl.activeOrders++;
            } else {
                pl.queuedOrders++;
                for (const auto &in : ord.inputs)
                    pl.queuedInputs[in.ticker] += in.amount;
            }
            pl.orders.push_back(ord);
        }
        // Compute live daily production input/output rates directly from real FIO orders
        // (duration-weighted across the line's orders scaled to 24h * capacity, matching XIT BURN)
        if (totalDurationMs > 0.0 && pl.capacity > 0) {
            const double scale = (86400000.0 * static_cast<double>(pl.capacity)) / totalDurationMs;
            for (const auto &ord : pl.orders) {
                for (const auto &in : ord.inputs)
                    pl.dailyInputs[in.ticker] += in.amount * scale;
                for (const auto &out : ord.outputs)
                    pl.dailyOutputs[out.ticker] += out.amount * scale;
            }
        }
        company.productionLines.push_back(pl);
    }
}

void FioClient::parseShipsAndFlightsJson(const QByteArray &shipsBytes, const QByteArray &flightsBytes, CompanySnapshot &company) {
    company.ships.clear();
    QHash<QString, QJsonObject> flightByShip;
    const QJsonDocument fdoc = QJsonDocument::fromJson(flightsBytes);
    if (fdoc.isArray()) {
        for (const QJsonValue &fv : fdoc.array()) {
            const QJsonObject fo = fv.toObject();
            flightByShip[fo.value(QStringLiteral("ShipId")).toString()] = fo;
        }
    }

    const QJsonDocument sdoc = QJsonDocument::fromJson(shipsBytes);
    QJsonArray arr;
    if (sdoc.isObject())
        arr = sdoc.object().value(QStringLiteral("Ships")).toArray();
    else if (sdoc.isArray())
        arr = sdoc.array();

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    for (const QJsonValue &sv : arr) {
        const QJsonObject so = sv.toObject();
        ShipInfo sh;
        sh.shipId = so.value(QStringLiteral("ShipId")).toString();
        sh.registration = so.value(QStringLiteral("Registration")).toString();
        sh.name = so.value(QStringLiteral("Name")).toString();
        sh.storeId = so.value(QStringLiteral("StoreId")).toString();
        sh.stlFuelStoreId = so.value(QStringLiteral("StlFuelStoreId")).toString();
        sh.ftlFuelStoreId = so.value(QStringLiteral("FtlFuelStoreId")).toString();
        sh.location = so.value(QStringLiteral("Location")).toString();
        sh.operatingEmptyMass = so.value(QStringLiteral("OperatingEmptyMass")).toDouble(827.8);
        sh.shipVolume = so.value(QStringLiteral("Volume")).toDouble(963.0);
        sh.stlFuelFlowRate = so.value(QStringLiteral("StlFuelFlowRate")).toDouble(0.015);
        sh.condition = so.value(QStringLiteral("Condition")).toDouble(1.0);
        const qint64 lastRep = static_cast<qint64>(so.value(QStringLiteral("LastRepairEpochMs")).toDouble(0.0));
        const qint64 comm = static_cast<qint64>(so.value(QStringLiteral("CommissioningTimeEpochMs")).toDouble(0.0));
        sh.lastRepairOrCreatedMs = lastRep > 0 ? lastRep : comm;
        for (const QJsonValue &rv : so.value(QStringLiteral("RepairMaterials")).toArray()) {
            const QJsonObject ro = rv.toObject();
            const QString rt = ro.value(QStringLiteral("MaterialTicker")).toString();
            const double ramt = ro.value(QStringLiteral("Amount")).toDouble(
                ro.value(QStringLiteral("MaterialAmount")).toDouble());
            if (!rt.isEmpty() && ramt > 0.0)
                sh.repairMaterials.push_back({rt, ramt});
        }
        if (flightByShip.contains(sh.shipId)) {
            const QJsonObject fo = flightByShip.value(sh.shipId);
            const qint64 arrMs = static_cast<qint64>(fo.value(QStringLiteral("ArrivalTimeEpochMs")).toDouble());
            if (arrMs > nowMs) {
                sh.inFlight = true;
                sh.destination = fo.value(QStringLiteral("Destination")).toString();
                sh.arrivalMs = arrMs;
            }
        }
        // Attach cargo hold and fuel tanks from matching storages (ID match first, name/registration fallback)
        bool matchedStoreById = false;
        bool matchedStlById = false;
        bool matchedFtlById = false;
        for (const auto &st : company.storages) {
            if (!sh.storeId.isEmpty() && st.id == sh.storeId) {
                matchedStoreById = true;
                if (st.weightCapacity > 0.0) sh.weightCapacity = st.weightCapacity;
                if (st.volumeCapacity > 0.0) sh.volumeCapacity = st.volumeCapacity;
                for (const auto &it : st.items)
                    sh.cargoItems.push_back({it.ticker, it.amount});
            } else if (!sh.stlFuelStoreId.isEmpty() && st.id == sh.stlFuelStoreId) {
                matchedStlById = true;
                if (st.weightCapacity > 0.0) sh.stlFuelCapacity = std::floor(st.weightCapacity / 0.06);
                for (const auto &it : st.items) {
                    if (it.ticker == QStringLiteral("SF"))
                        sh.stlFuel += it.amount;
                }
            } else if (!sh.ftlFuelStoreId.isEmpty() && st.id == sh.ftlFuelStoreId) {
                matchedFtlById = true;
                if (st.weightCapacity > 0.0) sh.ftlFuelCapacity = std::floor(st.weightCapacity / 0.05);
                for (const auto &it : st.items) {
                    if (it.ticker == QStringLiteral("FF"))
                        sh.ftlFuel += it.amount;
                }
            }
        }
        if (!matchedStoreById || !matchedStlById || !matchedFtlById) {
            for (const auto &st : company.storages) {
                if (st.name == sh.registration || (!sh.name.isEmpty() && st.name == sh.name)) {
                    if (!matchedStoreById && st.type == QStringLiteral("SHIP_STORE")) {
                        if (st.weightCapacity > 0.0) sh.weightCapacity = st.weightCapacity;
                        if (st.volumeCapacity > 0.0) sh.volumeCapacity = st.volumeCapacity;
                        for (const auto &it : st.items)
                            sh.cargoItems.push_back({it.ticker, it.amount});
                    }
                    if (!matchedStlById && st.type == QStringLiteral("STL_FUEL_STORE")) {
                        if (st.weightCapacity > 0.0) sh.stlFuelCapacity = std::floor(st.weightCapacity / 0.06);
                        for (const auto &it : st.items) {
                            if (it.ticker == QStringLiteral("SF"))
                                sh.stlFuel += it.amount;
                        }
                    }
                    if (!matchedFtlById && st.type == QStringLiteral("FTL_FUEL_STORE")) {
                        if (st.weightCapacity > 0.0) sh.ftlFuelCapacity = std::floor(st.weightCapacity / 0.05);
                        for (const auto &it : st.items) {
                            if (it.ticker == QStringLiteral("FF"))
                                sh.ftlFuel += it.amount;
                        }
                    }
                }
            }
        }
        company.ships.push_back(sh);
    }
}

void FioClient::parseContractsJson(const QByteArray &bytes, CompanySnapshot &company) {
    const QJsonDocument doc = QJsonDocument::fromJson(bytes);
    if (!doc.isArray())
        return;
    company.contracts.clear();
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        ContractInfo c;
        c.contractLocalId = o.value(QStringLiteral("ContractLocalId")).toString();
        if (c.contractLocalId.isEmpty())
            c.contractLocalId = o.value(QStringLiteral("ContractId")).toString().left(8);
        c.name = o.value(QStringLiteral("Name")).toString();
        c.preamble = o.value(QStringLiteral("Preamble")).toString();
        c.party = o.value(QStringLiteral("Party")).toString();
        c.status = o.value(QStringLiteral("Status")).toString().toUpper();
        c.partnerName = o.value(QStringLiteral("PartnerName")).toString();
        c.partnerCode = o.value(QStringLiteral("PartnerCompanyCode")).toString();
        if (c.partnerCode.isEmpty())
            c.partnerCode = o.value(QStringLiteral("PartnerCode")).toString();
        c.dateMs = static_cast<qint64>(o.value(QStringLiteral("DateEpochMs")).toDouble(0.0));
        c.dueDateMs = static_cast<qint64>(o.value(QStringLiteral("DueDateEpochMs")).toDouble(0.0));

        QHash<QString, int> condIndexById;
        const QJsonArray condArr = o.value(QStringLiteral("Conditions")).toArray();
        for (const QJsonValue &cv : condArr) {
            const QJsonObject co = cv.toObject();
            const QString cid = co.value(QStringLiteral("ConditionId")).toString();
            if (!cid.isEmpty())
                condIndexById[cid] = co.value(QStringLiteral("ConditionIndex")).toInt();
        }
        for (const QJsonValue &cv : condArr) {
            const QJsonObject co = cv.toObject();
            ContractConditionInfo cond;
            cond.conditionIndex = co.value(QStringLiteral("ConditionIndex")).toInt();
            cond.conditionId = co.value(QStringLiteral("ConditionId")).toString();
            for (const QJsonValue &dv : co.value(QStringLiteral("Dependencies")).toArray()) {
                const QString depId = dv.toObject().value(QStringLiteral("Dependency")).toString();
                if (condIndexById.contains(depId))
                    cond.dependencyIndices.push_back(condIndexById.value(depId));
            }
            std::sort(cond.dependencyIndices.begin(), cond.dependencyIndices.end());
            cond.type = co.value(QStringLiteral("Type")).toString().toUpper();
            cond.party = co.value(QStringLiteral("Party")).toString().toUpper();
            cond.status = co.value(QStringLiteral("Status")).toString().toUpper();
            cond.materialTicker = co.value(QStringLiteral("MaterialTicker")).toString().toUpper();
            cond.materialAmount = co.value(QStringLiteral("MaterialAmount")).toInt(0);
            cond.pickedUpAmount = co.value(QStringLiteral("PickedUpAmount")).toInt(0);
            cond.amount = co.value(QStringLiteral("Amount")).toDouble(0.0);
            cond.currency = co.value(QStringLiteral("Currency")).toString().toUpper();
            cond.address = co.value(QStringLiteral("Address")).toString();
            cond.destination = co.value(QStringLiteral("Destination")).toString();
            cond.weight = co.value(QStringLiteral("Weight")).toDouble(0.0);
            cond.volume = co.value(QStringLiteral("Volume")).toDouble(0.0);
            cond.deadlineMs = static_cast<qint64>(co.value(QStringLiteral("DeadlineEpochMs")).toDouble(0.0));
            cond.deadlineDurationMs = static_cast<qint64>(co.value(QStringLiteral("DeadlineDurationMs")).toDouble(0.0));
            c.conditions.push_back(cond);
        }
        std::sort(c.conditions.begin(), c.conditions.end(),
                  [](const ContractConditionInfo &a, const ContractConditionInfo &b) {
                      return a.conditionIndex < b.conditionIndex;
                  });
        if (!c.contractLocalId.isEmpty())
            company.contracts.push_back(c);
    }
}

void FioClient::parseBalancesCsv(const QByteArray &bytes, CompanySnapshot &company) {
    const QString text = QString::fromUtf8(bytes);
    const QStringList lines = text.split('\n', Qt::SkipEmptyParts);
    if (lines.size() < 2)
        return;
    const QStringList hdr = splitCsvLine(lines.first());
    const int curIdx = hdr.indexOf(QStringLiteral("Currency"));
    const int amtIdx = hdr.indexOf(QStringLiteral("Amount"));
    if (curIdx < 0 || amtIdx < 0)
        return;
    company.balances.clear();
    for (int i = 1; i < lines.size(); ++i) {
        const QStringList cols = splitCsvLine(lines[i]);
        if (cols.size() > std::max(curIdx, amtIdx))
            company.balances[cols[curIdx]] = cols[amtIdx].toDouble();
    }
}

void FioClient::parseBurnRateCsv(const QByteArray &bytes, CompanySnapshot &company) {
    const QString text = QString::fromUtf8(bytes);
    const QStringList lines = text.split('\n', Qt::SkipEmptyParts);
    if (lines.size() < 2)
        return;
    const QStringList hdr = splitCsvLine(lines.first());
    auto col = [&](const QStringList &names) {
        for (const QString &n : names) {
            const int idx = hdr.indexOf(n);
            if (idx >= 0) return idx;
        }
        return -1;
    };
    const int iPid = col({QStringLiteral("PlanetNaturalId"), QStringLiteral("PlanetId")});
    const int iPname = col({QStringLiteral("PlanetName")});
    const int iTick = col({QStringLiteral("Ticker")});
    const int iBurn = col({QStringLiteral("DailyConsumption"), QStringLiteral("DailyBurn")});
    const int iStock = col({QStringLiteral("Amount"), QStringLiteral("Storage")});
    const int iDays = col({QStringLiteral("DaysLeft"), QStringLiteral("EssentialDaysLeft")});
    const int iEss = col({QStringLiteral("Essential")});
    if (iTick < 0 || iBurn < 0)
        return;

    company.burnRows.clear();
    for (int i = 1; i < lines.size(); ++i) {
        const QStringList cols = splitCsvLine(lines[i]);
        if (cols.size() <= std::max(iTick, iBurn))
            continue;
        BurnRateRow r;
        r.planetId = (iPid >= 0 && iPid < cols.size()) ? cols[iPid] : QString();
        r.planetName = (iPname >= 0 && iPname < cols.size()) ? cols[iPname] : r.planetId;
        r.ticker = cols[iTick];
        r.dailyConsumption = cols[iBurn].toDouble();
        r.stock = (iStock >= 0 && iStock < cols.size()) ? cols[iStock].toDouble() : 0.0;
        r.daysLeft = (iDays >= 0 && iDays < cols.size()) ? cols[iDays].toDouble() : 0.0;
        r.essential = (iEss >= 0 && iEss < cols.size()) ? (cols[iEss].compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0) : true;
        if (!r.ticker.isEmpty())
            company.burnRows.push_back(r);
    }
}

void FioClient::loadFromCache(GameData &gameData, CompanySnapshot &company, QVector<StarSystem> &systems,
                              QVector<PlanetInfo> &galaxyPlanets) {
    parseMaterialsJson(readFileBytes(cachePath(QStringLiteral("materials.json"))), gameData);
    m_cachedMaterialIds = gameData.tickerByMaterialId;
    parseBuildingsJson(readFileBytes(cachePath(QStringLiteral("buildings.json"))), gameData);
    parseWorkforceNeedsJson(readFileBytes(cachePath(QStringLiteral("workforceneeds.json"))), gameData);
    parseExchangeAllJson(readFileBytes(cachePath(QStringLiteral("exchange_all.json"))), gameData);
    systems = parseSystemsJson(readFileBytes(cachePath(QStringLiteral("systems.json"))));

    // Compact galaxy cache if present
    const QByteArray galBytes = readFileBytes(cachePath(QStringLiteral("galaxy_compact.json")));
    if (!galBytes.isEmpty()) {
        const QJsonDocument gdoc = QJsonDocument::fromJson(galBytes);
        if (gdoc.isArray()) {
            galaxyPlanets.clear();
            galaxyPlanets.reserve(gdoc.array().size());
            for (const QJsonValue &v : gdoc.array()) {
                const PlanetInfo p = compactJsonToPlanet(v.toObject());
                if (!p.naturalId.isEmpty()) {
                    galaxyPlanets.push_back(p);
                    gameData.planetsById[p.naturalId] = p;
                }
            }
        }
    }

    // Individual planet detail files override compact entries (have productionFees too)
    const QDir pdir(m_cacheDir + QStringLiteral("/planets"));
    for (const QFileInfo &fi : pdir.entryInfoList({QStringLiteral("*.json")}, QDir::Files)) {
        const QJsonDocument pdoc = QJsonDocument::fromJson(readFileBytes(fi.filePath()));
        if (pdoc.isObject()) {
            const PlanetInfo p = parsePlanetObject(pdoc.object(), gameData.tickerByMaterialId);
            if (!p.naturalId.isEmpty())
                gameData.planetsById[p.naturalId] = p;
        }
    }

    // Company files
    parseCompanyUserJson(readFileBytes(cachePath(QStringLiteral("company_user.json"))), company);
    parseSitesJson(readFileBytes(cachePath(QStringLiteral("company_sites.json"))), company);
    parseStorageJson(readFileBytes(cachePath(QStringLiteral("company_storage.json"))), company);
    parseProductionJson(readFileBytes(cachePath(QStringLiteral("company_production.json"))), company);
    parseShipsAndFlightsJson(readFileBytes(cachePath(QStringLiteral("company_ships.json"))),
                             readFileBytes(cachePath(QStringLiteral("company_flights.json"))), company);
    parseContractsJson(readFileBytes(cachePath(QStringLiteral("company_contracts.json"))), company);
    parseBalancesCsv(readFileBytes(cachePath(QStringLiteral("company_balances.csv"))), company);
    parseBurnRateCsv(readFileBytes(cachePath(QStringLiteral("company_burnrate.csv"))), company);
}

void FioClient::startRequest(const QString &endpoint, const QString &cacheFile, const QString &apiKey) {
    QNetworkRequest req(QUrl(kFioBaseUrl + endpoint));
    req.setRawHeader("User-Agent", "PrUnOps/0.1");
    if (!apiKey.isEmpty())
        req.setRawHeader("Authorization", apiKey.toUtf8());

    m_pendingCount++;
    emit syncStateChanged();

    auto *locker = new QEventLoopLocker();
    QNetworkReply *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, cacheFile, locker]() {
        const auto guard = std::unique_ptr<QEventLoopLocker>(locker);
        reply->deleteLater();
        if (reply->error() == QNetworkReply::NoError) {
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QByteArray body = reply->readAll();
            if (status == 204) {
                PlanStore::writeJsonAtomic(cachePath(cacheFile), cacheFile.endsWith(QStringLiteral(".json")) ? QByteArray("[]") : QByteArray());
            } else if (!body.trimmed().isEmpty()) {
                PlanStore::writeJsonAtomic(cachePath(cacheFile), body);
            }
        } else {
            m_lastError = reply->errorString();
        }
        requestFinished();
    });
}

void FioClient::requestFinished() {
    m_pendingCount = std::max(0, m_pendingCount - 1);
    if (m_pendingCount == 0) {
        m_statusMessage = m_lastError.isEmpty()
                              ? QStringLiteral("Synced %1").arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm")))
                              : QStringLiteral("Sync completed with warnings");
        emit cacheUpdated();
    }
    emit syncStateChanged();
}

void FioClient::syncAll(const AppSettings &settings, const QStringList &extraPlanetIds) {
    if (m_pendingCount > 0)
        return;
    m_lastError.clear();
    m_statusMessage = QStringLiteral("Syncing FIO...");
    emit syncStateChanged();

    // Public game definitions & market prices
    startRequest(QStringLiteral("/material/allmaterials"), QStringLiteral("materials.json"));
    startRequest(QStringLiteral("/building/allbuildings"), QStringLiteral("buildings.json"));
    startRequest(QStringLiteral("/global/workforceneeds"), QStringLiteral("workforceneeds.json"));
    startRequest(QStringLiteral("/exchange/all"), QStringLiteral("exchange_all.json"));
    startRequest(QStringLiteral("/systemstars"), QStringLiteral("systems.json"));

    QSet<QString> planetIds;
    if (!settings.homePlanet.isEmpty())
        planetIds.insert(settings.homePlanet);
    for (const QString &pid : extraPlanetIds) {
        if (!pid.isEmpty())
            planetIds.insert(pid);
    }
    for (const QString &pid : planetIds) {
        startRequest(QStringLiteral("/planet/") + QString::fromUtf8(QUrl::toPercentEncoding(pid)),
                     QStringLiteral("planets/") + pid + QStringLiteral(".json"));
    }

    // Authenticated company telemetry
    if (!settings.fioUsername.isEmpty() && !settings.fioApiKey.isEmpty()) {
        const QString u = QString::fromUtf8(QUrl::toPercentEncoding(settings.fioUsername));
        startRequest(QStringLiteral("/user/") + u, QStringLiteral("company_user.json"), settings.fioApiKey);
        startRequest(QStringLiteral("/sites/") + u, QStringLiteral("company_sites.json"), settings.fioApiKey);
        startRequest(QStringLiteral("/storage/") + u, QStringLiteral("company_storage.json"), settings.fioApiKey);
        startRequest(QStringLiteral("/production/") + u, QStringLiteral("company_production.json"), settings.fioApiKey);
        startRequest(QStringLiteral("/ship/ships/") + u, QStringLiteral("company_ships.json"), settings.fioApiKey);
        startRequest(QStringLiteral("/ship/flights/") + u, QStringLiteral("company_flights.json"), settings.fioApiKey);
        startRequest(QStringLiteral("/contract/allcontracts/") + u, QStringLiteral("company_contracts.json"), settings.fioApiKey);

        QUrlQuery q;
        q.addQueryItem(QStringLiteral("apikey"), settings.fioApiKey);
        q.addQueryItem(QStringLiteral("username"), settings.fioUsername);
        startRequest(QStringLiteral("/csv/balances?") + q.toString(QUrl::FullyEncoded), QStringLiteral("company_balances.csv"));
        startRequest(QStringLiteral("/csv/burnrate?") + q.toString(QUrl::FullyEncoded), QStringLiteral("company_burnrate.csv"));
    }
}

void FioClient::fetchPlanet(const QString &planetId) {
    if (planetId.trimmed().isEmpty())
        return;
    const QString pid = planetId.trimmed();
    QNetworkRequest req(QUrl(kFioBaseUrl + QStringLiteral("/planet/") + QString::fromUtf8(QUrl::toPercentEncoding(pid))));
    req.setRawHeader("User-Agent", "PrUnOps/0.1");
    QNetworkReply *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, pid]() {
        reply->deleteLater();
        if (reply->error() == QNetworkReply::NoError) {
            const QByteArray body = reply->readAll();
            if (!body.trimmed().isEmpty()) {
                PlanStore::writeJsonAtomic(cachePath(QStringLiteral("planets/") + pid + QStringLiteral(".json")), body);
                emit planetFetched(pid, body);
            }
        }
    });
}

void FioClient::syncGalaxyIndex() {
    if (m_galaxySyncing)
        return;
    m_galaxySyncing = true;
    m_statusMessage = QStringLiteral("Downloading galaxy index (4,576 planets)...");
    emit syncStateChanged();

    QNetworkRequest req(QUrl(kFioBaseUrl + QStringLiteral("/planet/allplanets/full")));
    req.setRawHeader("User-Agent", "PrUnOps/0.1");
    auto *locker = new QEventLoopLocker();
    QNetworkReply *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, locker]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            m_lastError = reply->errorString();
            m_galaxySyncing = false;
            m_statusMessage = QStringLiteral("Galaxy sync failed");
            delete locker;
            emit syncStateChanged();
            return;
        }
        const QByteArray raw = reply->readAll();
        const QHash<QString, QString> matMap = m_cachedMaterialIds;
        const QString dest = cachePath(QStringLiteral("galaxy_compact.json"));

        auto *watcher = new QFutureWatcher<QVector<PlanetInfo>>(this);
        connect(watcher, &QFutureWatcher<QVector<PlanetInfo>>::finished, this, [this, watcher, locker]() {
            const auto planets = watcher->result();
            watcher->deleteLater();
            delete locker;
            m_galaxySyncing = false;
            m_statusMessage = QStringLiteral("Galaxy index ready (%1 planets)").arg(planets.size());
            emit galaxyIndexReady(planets);
            emit syncStateChanged();
        });

        watcher->setFuture(QtConcurrent::run([raw, matMap, dest]() -> QVector<PlanetInfo> {
            QVector<PlanetInfo> out;
            const QJsonDocument doc = QJsonDocument::fromJson(raw);
            if (!doc.isArray())
                return out;
            const QJsonArray arr = doc.array();
            out.reserve(arr.size());
            QJsonArray compact;
            for (const QJsonValue &v : arr) {
                const PlanetInfo p = parsePlanetObject(v.toObject(), matMap);
                if (!p.naturalId.isEmpty()) {
                    out.push_back(p);
                    compact.append(compactPlanetToJson(p));
                }
            }
            PlanStore::writeJsonAtomic(dest, QJsonDocument(compact).toJson(QJsonDocument::Compact));
            return out;
        }));
    });
}

} // namespace prun
