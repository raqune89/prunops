#include "planstore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

namespace prun {

namespace {

QString defaultDataDirectory() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    return base.isEmpty() ? (QDir::homePath() + QStringLiteral("/.local/share/prunops")) : base;
}

QJsonDocument readJsonFile(const QString &path, bool *ok = nullptr) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (ok) *ok = false;
        return {};
    }
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (ok) *ok = (err.error == QJsonParseError::NoError);
    return doc;
}

} // namespace

PlanStore::PlanStore(const QString &dataDir, const QString &envImportPath)
    : m_dataDir(dataDir.isEmpty() ? defaultDataDirectory() : dataDir)
    , m_envImportPath(envImportPath) {
    QDir().mkpath(m_dataDir);
}

bool PlanStore::writeJsonAtomic(const QString &path, const QByteArray &bytes) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    if (file.write(bytes) != bytes.size()) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}

QHash<QString, QString> PlanStore::parseDotEnv(const QString &path) {
    QHash<QString, QString> env;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return env;
    while (!f.atEnd()) {
        const QString line = QString::fromUtf8(f.readLine()).trimmed();
        if (line.isEmpty() || line.startsWith('#'))
            continue;
        const qsizetype eq = line.indexOf('=');
        if (eq <= 0)
            continue;
        const QString key = line.left(eq).trimmed();
        QString val = line.mid(eq + 1).trimmed();
        if (val.size() >= 2 && ((val.startsWith('"') && val.endsWith('"')) || (val.startsWith('\'') && val.endsWith('\''))))
            val = val.mid(1, val.size() - 2);
        env[key] = val;
    }
    return env;
}

AppSettings PlanStore::loadSettings() const {
    AppSettings s;
    const QString path = m_dataDir + QStringLiteral("/settings.json");
    bool ok = false;
    const QJsonDocument doc = readJsonFile(path, &ok);
    if (ok && doc.isObject()) {
        const QJsonObject o = doc.object();
        s.fioUsername = o.value(QStringLiteral("fioUsername")).toString();
        s.fioApiKey = o.value(QStringLiteral("fioApiKey")).toString();
        s.companyCode = o.value(QStringLiteral("companyCode")).toString(s.companyCode);
        s.homePlanet = o.value(QStringLiteral("homePlanet")).toString(s.homePlanet);
        s.exchange = o.value(QStringLiteral("exchange")).toString(s.exchange);
        s.buyMode = o.value(QStringLiteral("buyMode")).toString(s.buyMode);
        s.sellMode = o.value(QStringLiteral("sellMode")).toString(s.sellMode);
        s.shipWeightCap = o.value(QStringLiteral("shipWeightCap")).toDouble(s.shipWeightCap);
        s.shipVolumeCap = o.value(QStringLiteral("shipVolumeCap")).toDouble(s.shipVolumeCap);
        s.roundTripSf = o.value(QStringLiteral("roundTripSf")).toDouble(s.roundTripSf);
        s.roundTripFf = o.value(QStringLiteral("roundTripFf")).toDouble(s.roundTripFf);
        s.uiZoom = std::clamp(o.value(QStringLiteral("uiZoom")).toDouble(1.0), 0.75, 1.50);
        s.onboardingSeen = o.contains(QStringLiteral("onboardingSeen"))
                               ? o.value(QStringLiteral("onboardingSeen")).toBool(false)
                               : !s.fioUsername.isEmpty();
        s.checkUpdatesOnLaunch = o.value(QStringLiteral("checkUpdatesOnLaunch")).toBool(true);
        s.skippedUpdateVersion = o.value(QStringLiteral("skippedUpdateVersion")).toString();
        s.lastSeenVersion = o.value(QStringLiteral("lastSeenVersion")).toString();
        const QJsonObject aliases = o.value(QStringLiteral("shipAliases")).toObject();
        for (auto it = aliases.begin(); it != aliases.end(); ++it) {
            const QString val = it.value().toString().trimmed();
            if (!val.isEmpty())
                s.shipAliases[it.key().toUpper()] = val;
        }
        return s;
    }

    // Optional explicit .env import (used in tests or when caller explicitly supplies a path).
    if (!m_envImportPath.isEmpty()) {
        const auto env = parseDotEnv(m_envImportPath);
        if (!env.isEmpty()) {
            s.fioUsername = env.value(QStringLiteral("FIO_USERNAME"));
            s.fioApiKey = env.value(QStringLiteral("FIO_API_KEY"));
            s.companyCode = env.value(QStringLiteral("COMPANY_CODE"), s.companyCode);
            s.homePlanet = env.value(QStringLiteral("HOME_PLANET"), s.homePlanet);
            s.exchange = env.value(QStringLiteral("EXCHANGE"), s.exchange);
            saveSettings(s);
        }
    }
    return s;
}

bool PlanStore::saveSettings(const AppSettings &s) const {
    if (m_readOnly)
        return true;
    QJsonObject o;
    o[QStringLiteral("fioUsername")] = s.fioUsername;
    o[QStringLiteral("fioApiKey")] = s.fioApiKey;
    o[QStringLiteral("companyCode")] = s.companyCode;
    o[QStringLiteral("homePlanet")] = s.homePlanet;
    o[QStringLiteral("exchange")] = s.exchange;
    o[QStringLiteral("buyMode")] = s.buyMode;
    o[QStringLiteral("sellMode")] = s.sellMode;
    o[QStringLiteral("shipWeightCap")] = s.shipWeightCap;
    o[QStringLiteral("shipVolumeCap")] = s.shipVolumeCap;
    o[QStringLiteral("roundTripSf")] = s.roundTripSf;
    o[QStringLiteral("roundTripFf")] = s.roundTripFf;
    o[QStringLiteral("uiZoom")] = s.uiZoom;
    o[QStringLiteral("onboardingSeen")] = s.onboardingSeen;
    o[QStringLiteral("checkUpdatesOnLaunch")] = s.checkUpdatesOnLaunch;
    if (!s.skippedUpdateVersion.isEmpty())
        o[QStringLiteral("skippedUpdateVersion")] = s.skippedUpdateVersion;
    if (!s.lastSeenVersion.isEmpty())
        o[QStringLiteral("lastSeenVersion")] = s.lastSeenVersion;
    if (!s.shipAliases.isEmpty()) {
        QJsonObject aliases;
        for (auto it = s.shipAliases.cbegin(); it != s.shipAliases.cend(); ++it) {
            if (!it.value().trimmed().isEmpty())
                aliases[it.key()] = it.value().trimmed();
        }
        o[QStringLiteral("shipAliases")] = aliases;
    }
    return writeJsonAtomic(m_dataDir + QStringLiteral("/settings.json"), QJsonDocument(o).toJson(QJsonDocument::Indented));
}

QVector<BasePlan> PlanStore::defaultPlans() {
    // Clean-slate install: users import live bases from FIO, create custom plans,
    // or explore the optional in-memory Demo Mode walkthrough.
    return {};
}

QVector<BasePlan> PlanStore::loadPlans() const {
    const QString path = m_dataDir + QStringLiteral("/plans.json");
    bool ok = false;
    const QJsonDocument doc = readJsonFile(path, &ok);
    if (!ok || !doc.isArray())
        return {};

    QVector<BasePlan> out;
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        BasePlan p;
        p.id = o.value(QStringLiteral("id")).toString();
        p.name = o.value(QStringLiteral("name")).toString();
        p.planetId = o.value(QStringLiteral("planetId")).toString();
        p.activeInEmpire = o.value(QStringLiteral("activeInEmpire")).toBool(true);
        p.syncLiveRecipes = o.contains(QStringLiteral("syncLiveRecipes"))
                                ? o.value(QStringLiteral("syncLiveRecipes")).toBool(false)
                                : p.activeInEmpire;
        p.areaLimit = o.value(QStringLiteral("areaLimit")).toInt(500);
        p.cogcProgram = o.value(QStringLiteral("cogcProgram")).toString(QStringLiteral("AUTO"));
        p.corpBonusPct = o.value(QStringLiteral("corpBonusPct")).toDouble(0.0);
        p.notes = o.value(QStringLiteral("notes")).toString();

        const QJsonObject exp = o.value(QStringLiteral("experts")).toObject();
        for (auto it = exp.begin(); it != exp.end(); ++it)
            p.experts[it.key()] = it.value().toInt();

        const QJsonArray luxArr = o.value(QStringLiteral("luxuries")).toArray();
        for (int t = 0; t < WorkforceCount && t < luxArr.size(); ++t) {
            const QJsonArray pair = luxArr[t].toArray();
            if (pair.size() >= 2) {
                p.luxuries[t][0] = pair[0].toBool(true);
                p.luxuries[t][1] = pair[1].toBool(true);
            }
        }

        const QJsonObject blds = o.value(QStringLiteral("buildings")).toObject();
        for (auto it = blds.begin(); it != blds.end(); ++it) {
            if (it.value().toInt() > 0)
                p.buildings[it.key()] = it.value().toInt();
        }

        for (const QJsonValue &rv : o.value(QStringLiteral("recipes")).toArray()) {
            const QJsonObject ro = rv.toObject();
            RecipeAllocation a;
            a.buildingTicker = ro.value(QStringLiteral("buildingTicker")).toString();
            a.recipeId = ro.value(QStringLiteral("recipeId")).toString();
            a.share = ro.value(QStringLiteral("share")).toDouble(1.0);
            if (!a.buildingTicker.isEmpty() && !a.recipeId.isEmpty())
                p.recipes.push_back(a);
        }
        if (!p.id.isEmpty())
            out.push_back(p);
    }
    return out;
}

bool PlanStore::savePlans(const QVector<BasePlan> &plans) const {
    if (m_readOnly)
        return true;
    QJsonArray arr;
    for (const auto &p : plans) {
        QJsonObject o;
        o[QStringLiteral("id")] = p.id;
        o[QStringLiteral("name")] = p.name;
        o[QStringLiteral("planetId")] = p.planetId;
        o[QStringLiteral("activeInEmpire")] = p.activeInEmpire;
        o[QStringLiteral("syncLiveRecipes")] = p.syncLiveRecipes;
        o[QStringLiteral("areaLimit")] = p.areaLimit;
        o[QStringLiteral("cogcProgram")] = p.cogcProgram;
        o[QStringLiteral("corpBonusPct")] = p.corpBonusPct;
        o[QStringLiteral("notes")] = p.notes;

        QJsonObject exp;
        for (auto it = p.experts.cbegin(); it != p.experts.cend(); ++it)
            exp[it.key()] = it.value();
        o[QStringLiteral("experts")] = exp;

        QJsonArray luxArr;
        for (int t = 0; t < WorkforceCount; ++t)
            luxArr.append(QJsonArray{p.luxuries[t][0], p.luxuries[t][1]});
        o[QStringLiteral("luxuries")] = luxArr;

        QJsonObject blds;
        for (auto it = p.buildings.cbegin(); it != p.buildings.cend(); ++it) {
            if (it.value() > 0)
                blds[it.key()] = it.value();
        }
        o[QStringLiteral("buildings")] = blds;

        QJsonArray recs;
        for (const auto &r : p.recipes) {
            recs.append(QJsonObject{
                {QStringLiteral("buildingTicker"), r.buildingTicker},
                {QStringLiteral("recipeId"), r.recipeId},
                {QStringLiteral("share"), r.share}
            });
        }
        o[QStringLiteral("recipes")] = recs;
        arr.append(o);
    }
    return writeJsonAtomic(m_dataDir + QStringLiteral("/plans.json"), QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

QVector<GoalItem> PlanStore::defaultGoals() {
    // Goals are only created when the user explicitly adds them or clicks AUTO-ASSESS.
    return {};
}

QVector<GoalItem> PlanStore::loadGoals() const {
    const QString path = m_dataDir + QStringLiteral("/goals.json");
    bool ok = false;
    const QJsonDocument doc = readJsonFile(path, &ok);
    if (!ok || !doc.isArray())
        return defaultGoals();
    QVector<GoalItem> out;
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        GoalItem g;
        g.id = o.value(QStringLiteral("id")).toString();
        g.phase = o.value(QStringLiteral("phase")).toString();
        g.title = o.value(QStringLiteral("title")).toString();
        g.type = o.value(QStringLiteral("type")).toString();
        g.target = o.value(QStringLiteral("target")).toDouble();
        g.current = o.value(QStringLiteral("current")).toDouble();
        g.autoLink = o.value(QStringLiteral("autoLink")).toBool();
        g.status = o.value(QStringLiteral("status")).toString(QStringLiteral("Not Started"));
        g.notes = o.value(QStringLiteral("notes")).toString();
        g.checkKey = o.value(QStringLiteral("checkKey")).toString();
        g.archived = o.value(QStringLiteral("archived")).toBool(false);
        g.completedDate = o.value(QStringLiteral("completedDate")).toString();
        if (!g.title.isEmpty())
            out.push_back(g);
    }
    return out;
}

bool PlanStore::saveGoals(const QVector<GoalItem> &goals) const {
    if (m_readOnly)
        return true;
    QJsonArray arr;
    for (const auto &g : goals) {
        arr.append(QJsonObject{
            {QStringLiteral("id"), g.id},
            {QStringLiteral("phase"), g.phase},
            {QStringLiteral("title"), g.title},
            {QStringLiteral("type"), g.type},
            {QStringLiteral("target"), g.target},
            {QStringLiteral("current"), g.current},
            {QStringLiteral("autoLink"), g.autoLink},
            {QStringLiteral("status"), g.status},
            {QStringLiteral("notes"), g.notes},
            {QStringLiteral("checkKey"), g.checkKey},
            {QStringLiteral("archived"), g.archived},
            {QStringLiteral("completedDate"), g.completedDate}
        });
    }
    return writeJsonAtomic(m_dataDir + QStringLiteral("/goals.json"), QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

QVector<DailyMetric> PlanStore::defaultMetrics() {
    return {};
}

QVector<DailyMetric> PlanStore::loadMetrics() const {
    const QString path = m_dataDir + QStringLiteral("/metrics.json");
    bool ok = false;
    const QJsonDocument doc = readJsonFile(path, &ok);
    if (!ok || !doc.isArray())
        return {};
    QVector<DailyMetric> out;
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        DailyMetric m;
        m.date = o.value(QStringLiteral("date")).toString();
        m.spendableAic = o.value(QStringLiteral("spendableAic")).toDouble();
        m.liquidationValue = o.value(QStringLiteral("liquidationValue")).toDouble();
        m.dailyCashflow = o.value(QStringLiteral("dailyCashflow")).toDouble();
        m.areaUsed = o.value(QStringLiteral("areaUsed")).toInt();
        m.pioneers = o.value(QStringLiteral("pioneers")).toInt();
        m.satisfactionPct = o.value(QStringLiteral("satisfactionPct")).toDouble(100.0);
        m.activeCogc = o.value(QStringLiteral("activeCogc")).toString();
        m.notes = o.value(QStringLiteral("notes")).toString();
        if (!m.date.isEmpty())
            out.push_back(m);
    }
    return out;
}

bool PlanStore::saveMetrics(const QVector<DailyMetric> &metrics) const {
    if (m_readOnly)
        return true;
    QJsonArray arr;
    for (const auto &m : metrics) {
        arr.append(QJsonObject{
            {QStringLiteral("date"), m.date},
            {QStringLiteral("spendableAic"), m.spendableAic},
            {QStringLiteral("liquidationValue"), m.liquidationValue},
            {QStringLiteral("dailyCashflow"), m.dailyCashflow},
            {QStringLiteral("areaUsed"), m.areaUsed},
            {QStringLiteral("pioneers"), m.pioneers},
            {QStringLiteral("satisfactionPct"), m.satisfactionPct},
            {QStringLiteral("activeCogc"), m.activeCogc},
            {QStringLiteral("notes"), m.notes}
        });
    }
    return writeJsonAtomic(m_dataDir + QStringLiteral("/metrics.json"), QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

QVector<HaulItem> PlanStore::defaultHaul() {
    return {};
}

QVector<HaulItem> PlanStore::loadHaul() const {
    const QString path = m_dataDir + QStringLiteral("/haul.json");
    bool ok = false;
    const QJsonDocument doc = readJsonFile(path, &ok);
    if (!ok || !doc.isArray())
        return {};
    QVector<HaulItem> out;
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        HaulItem h;
        h.ticker = o.value(QStringLiteral("ticker")).toString();
        h.qty = o.value(QStringLiteral("qty")).toDouble();
        if (!h.ticker.isEmpty())
            out.push_back(h);
    }
    return out;
}

bool PlanStore::saveHaul(const QVector<HaulItem> &haul) const {
    if (m_readOnly)
        return true;
    QJsonArray arr;
    for (const auto &h : haul) {
        arr.append(QJsonObject{
            {QStringLiteral("ticker"), h.ticker},
            {QStringLiteral("qty"), h.qty}
        });
    }
    return writeJsonAtomic(m_dataDir + QStringLiteral("/haul.json"), QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

QVector<ShoppingItem> PlanStore::loadShopping() const {
    const QString path = m_dataDir + QStringLiteral("/shopping.json");
    bool ok = false;
    const QJsonDocument doc = readJsonFile(path, &ok);
    if (!ok || !doc.isArray())
        return {};
    QVector<ShoppingItem> out;
    for (const QJsonValue &v : doc.array()) {
        const QJsonObject o = v.toObject();
        ShoppingItem s;
        s.ticker = o.value(QStringLiteral("ticker")).toString();
        s.qty = o.value(QStringLiteral("qty")).toDouble();
        s.source = o.value(QStringLiteral("source")).toString(QStringLiteral("MANUAL"));
        s.priority = o.value(QStringLiteral("priority")).toInt(2);
        if (!s.ticker.isEmpty() && s.qty > 0.0)
            out.push_back(s);
    }
    return out;
}

bool PlanStore::saveShopping(const QVector<ShoppingItem> &items) const {
    if (m_readOnly)
        return true;
    QJsonArray arr;
    for (const auto &s : items) {
        if (s.ticker.isEmpty() || s.qty <= 0.0)
            continue;
        arr.append(QJsonObject{
            {QStringLiteral("ticker"), s.ticker},
            {QStringLiteral("qty"), s.qty},
            {QStringLiteral("source"), s.source},
            {QStringLiteral("priority"), s.priority}
        });
    }
    return writeJsonAtomic(m_dataDir + QStringLiteral("/shopping.json"), QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

QVector<FlightPlan> PlanStore::loadFlights() const {
    const QString path = m_dataDir + QStringLiteral("/flights.json");
    bool ok = false;
    const QJsonDocument doc = readJsonFile(path, &ok);
    if (!ok || !doc.isArray())
        return {};
    QVector<FlightPlan> out;
    for (const QJsonValue &fv : doc.array()) {
        const QJsonObject fo = fv.toObject();
        FlightPlan fp;
        fp.id = fo.value(QStringLiteral("id")).toString();
        fp.name = fo.value(QStringLiteral("name")).toString(QStringLiteral("Flight Plan"));
        fp.shipId = fo.value(QStringLiteral("shipId")).toString();
        fp.shipPreset = fo.value(QStringLiteral("shipPreset")).toString(QStringLiteral("STARTER"));
        fp.useLiveShipState = fo.value(QStringLiteral("useLiveShipState")).toBool(true);
        fp.customWeightCap = fo.value(QStringLiteral("customWeightCap")).toDouble(500.0);
        fp.customVolumeCap = fo.value(QStringLiteral("customVolumeCap")).toDouble(500.0);
        fp.customStlCap = fo.value(QStringLiteral("customStlCap")).toDouble(1500.0);
        fp.customFtlCap = fo.value(QStringLiteral("customFtlCap")).toDouble(300.0);
        fp.customShipVolume = fo.value(QStringLiteral("customShipVolume")).toDouble(963.0);
        fp.customOem = fo.value(QStringLiteral("customOem")).toDouble(827.8);
        fp.customStlFlow = fo.value(QStringLiteral("customStlFlow")).toDouble(0.015);
        fp.startSf = fo.value(QStringLiteral("startSf")).toDouble(1500.0);
        fp.startFf = fo.value(QStringLiteral("startFf")).toDouble(300.0);
        for (const QJsonValue &sv : fo.value(QStringLiteral("stops")).toArray()) {
            const QJsonObject so = sv.toObject();
            FlightStop st;
            st.id = so.value(QStringLiteral("id")).toString();
            st.locationId = so.value(QStringLiteral("locationId")).toString();
            st.label = so.value(QStringLiteral("label")).toString();
            st.systemId = so.value(QStringLiteral("systemId")).toString();
            st.systemNaturalId = so.value(QStringLiteral("systemNaturalId")).toString();
            st.isStation = so.value(QStringLiteral("isStation")).toBool(false);
            st.exchangeCode = so.value(QStringLiteral("exchangeCode")).toString();
            st.overrideSf = so.value(QStringLiteral("overrideSf")).toDouble(-1.0);
            st.overrideFf = so.value(QStringLiteral("overrideFf")).toDouble(-1.0);
            for (const QJsonValue &av : so.value(QStringLiteral("actions")).toArray()) {
                const QJsonObject ao = av.toObject();
                FlightAction act;
                act.id = ao.value(QStringLiteral("id")).toString();
                act.type = static_cast<FlightActionType>(ao.value(QStringLiteral("type")).toInt(0));
                act.ticker = ao.value(QStringLiteral("ticker")).toString();
                act.qty = ao.value(QStringLiteral("qty")).toDouble(0.0);
                act.customWeight = ao.value(QStringLiteral("customWeight")).toDouble(0.0);
                act.customVolume = ao.value(QStringLiteral("customVolume")).toDouble(0.0);
                act.note = ao.value(QStringLiteral("note")).toString();
                if (!act.ticker.isEmpty())
                    st.actions.push_back(act);
            }
            fp.stops.push_back(st);
        }
        if (!fp.id.isEmpty())
            out.push_back(fp);
    }
    return out;
}

bool PlanStore::saveFlights(const QVector<FlightPlan> &flights) const {
    if (m_readOnly)
        return true;
    QJsonArray arr;
    for (const auto &fp : flights) {
        QJsonArray stopsArr;
        for (const auto &st : fp.stops) {
            QJsonArray actsArr;
            for (const auto &act : st.actions) {
                actsArr.append(QJsonObject{
                    {QStringLiteral("id"), act.id},
                    {QStringLiteral("type"), static_cast<int>(act.type)},
                    {QStringLiteral("ticker"), act.ticker},
                    {QStringLiteral("qty"), act.qty},
                    {QStringLiteral("customWeight"), act.customWeight},
                    {QStringLiteral("customVolume"), act.customVolume},
                    {QStringLiteral("note"), act.note}
                });
            }
            stopsArr.append(QJsonObject{
                {QStringLiteral("id"), st.id},
                {QStringLiteral("locationId"), st.locationId},
                {QStringLiteral("label"), st.label},
                {QStringLiteral("systemId"), st.systemId},
                {QStringLiteral("systemNaturalId"), st.systemNaturalId},
                {QStringLiteral("isStation"), st.isStation},
                {QStringLiteral("exchangeCode"), st.exchangeCode},
                {QStringLiteral("overrideSf"), st.overrideSf},
                {QStringLiteral("overrideFf"), st.overrideFf},
                {QStringLiteral("actions"), actsArr}
            });
        }
        arr.append(QJsonObject{
            {QStringLiteral("id"), fp.id},
            {QStringLiteral("name"), fp.name},
            {QStringLiteral("shipId"), fp.shipId},
            {QStringLiteral("shipPreset"), fp.shipPreset},
            {QStringLiteral("useLiveShipState"), fp.useLiveShipState},
            {QStringLiteral("customWeightCap"), fp.customWeightCap},
            {QStringLiteral("customVolumeCap"), fp.customVolumeCap},
            {QStringLiteral("customStlCap"), fp.customStlCap},
            {QStringLiteral("customFtlCap"), fp.customFtlCap},
            {QStringLiteral("customShipVolume"), fp.customShipVolume},
            {QStringLiteral("customOem"), fp.customOem},
            {QStringLiteral("customStlFlow"), fp.customStlFlow},
            {QStringLiteral("startSf"), fp.startSf},
            {QStringLiteral("startFf"), fp.startFf},
            {QStringLiteral("stops"), stopsArr}
        });
    }
    return writeJsonAtomic(m_dataDir + QStringLiteral("/flights.json"), QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

} // namespace prun
