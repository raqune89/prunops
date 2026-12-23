#pragma once

#include "models.h"

#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QVector>

namespace prun {

struct StarSystem {
    QString systemId;
    QString naturalId;
    QString name;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    QString sectorId;
    QStringList connections;
};

// Asynchronous FIO REST & CSV client with local disk caching.
// All network work stays off the GUI thread; disk writes are atomic.
class FioClient : public QObject {
    Q_OBJECT

public:
    explicit FioClient(const QString &cacheDir, QObject *parent = nullptr);

    void loadFromCache(GameData &gameData, CompanySnapshot &company, QVector<StarSystem> &systems,
                       QVector<PlanetInfo> &galaxyPlanets);

    bool isSyncing() const { return m_pendingCount > 0; }
    bool isSyncingGalaxy() const { return m_galaxySyncing; }
    QString statusMessage() const { return m_statusMessage; }
    QString lastError() const { return m_lastError; }

    void syncAll(const AppSettings &settings, const QStringList &extraPlanetIds = {});
    void fetchPlanet(const QString &planetId);
    void syncGalaxyIndex();

    // Pure parsers (also called by unit tests)
    static void parseMaterialsJson(const QByteArray &bytes, GameData &data);
    static void parseBuildingsJson(const QByteArray &bytes, GameData &data);
    static void parseWorkforceNeedsJson(const QByteArray &bytes, GameData &data);
    static void parseExchangeAllJson(const QByteArray &bytes, GameData &data);
    static PlanetInfo parsePlanetObject(const QJsonObject &obj, const QHash<QString, QString> &tickerByMaterialId);
    static QVector<StarSystem> parseSystemsJson(const QByteArray &bytes);
    static void parseCompanyUserJson(const QByteArray &bytes, CompanySnapshot &company);
    static void parseSitesJson(const QByteArray &bytes, CompanySnapshot &company);
    static void parseStorageJson(const QByteArray &bytes, CompanySnapshot &company);
    static void parseProductionJson(const QByteArray &bytes, CompanySnapshot &company);
    static void parseShipsAndFlightsJson(const QByteArray &shipsBytes, const QByteArray &flightsBytes, CompanySnapshot &company);
    static void parseContractsJson(const QByteArray &bytes, CompanySnapshot &company);
    static void parseBalancesCsv(const QByteArray &bytes, CompanySnapshot &company);
    static void parseBurnRateCsv(const QByteArray &bytes, CompanySnapshot &company);

signals:
    void syncStateChanged();
    void cacheUpdated();
    void planetFetched(const QString &planetId, const QByteArray &rawJson);
    void galaxyIndexReady(const QVector<prun::PlanetInfo> &planets);

private:
    void startRequest(const QString &endpoint, const QString &cacheFile, const QString &apiKey = {});
    void requestFinished();
    QString cachePath(const QString &filename) const;

    QString m_cacheDir;
    QNetworkAccessManager m_nam;
    int m_pendingCount = 0;
    bool m_galaxySyncing = false;
    QString m_statusMessage;
    QString m_lastError;
    QHash<QString, QString> m_cachedMaterialIds;
};

} // namespace prun
