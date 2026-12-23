#pragma once

#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantMap>

namespace prun {

class UpdateChecker : public QObject {
    Q_OBJECT

public:
    explicit UpdateChecker(QObject *parent = nullptr);

    // Pure testable helpers
    static QString normalizeVersion(const QString &raw);
    static bool isNewerVersion(const QString &candidate, const QString &current);
    static QVariantMap parseLatestReleaseJson(const QByteArray &jsonBytes, const QString &currentVersion,
                                              bool allowPrerelease = false);
    static QString extractExpectedSha256(const QByteArray &checksumsBytes, const QString &fileName);
    static QString sha256FileHex(const QString &filePath);
    static QString extractChangelogSince(const QString &changelogMarkdown,
                                         const QString &previousVersion,
                                         const QString &currentVersion);
    static bool isWindowsInstalledBuild();
    static bool isLinuxSelfUpdateSupported();
    static bool atomicReplaceExecutable(const QString &stagedPath, const QString &targetPath,
                                        QString *errorOut = nullptr);

    QVariantMap state() const;
    QString latestVersion() const { return m_latestVersion; }
    QString releaseUrl() const { return m_releaseUrl; }
    bool updateAvailable() const { return m_available; }

    void checkLatest(const QString &currentVersion, bool userInitiated);
    void startDownloadAndInstall();
    void cancelDownload();

signals:
    void stateChanged();
    void checkFinished(bool hasUpdate, const QString &latestVersion, bool userInitiated);
    void readyToRestartForInstall();

private:
    void setError(const QString &err);
    void beginInstallerDownload(const QString &expectedSha256);
    QNetworkReply *startAssetGet(const QString &browserUrl, const QString &apiUrl);
    void attachChecksumReply(QNetworkReply *reply, int redirectDepth = 0);
    void attachDownloadReply(QNetworkReply *reply, int redirectDepth = 0);

    QNetworkAccessManager m_nam;
    QPointer<QNetworkReply> m_checkReply;
    QPointer<QNetworkReply> m_checksumReply;
    QPointer<QNetworkReply> m_downloadReply;
    QFile m_downloadFile;

    QString m_currentVersion;
    QString m_latestVersion;
    QString m_releaseUrl;
    QString m_notes;
    QString m_setupUrl;
    QString m_setupApiUrl;
    qint64 m_setupSize = 0;
    QString m_zipUrl;
    QString m_checksumsUrl;
    QString m_checksumsApiUrl;
    QString m_expectedSha256;
    QString m_downloadPath;

    bool m_checking = false;
    bool m_available = false;
    bool m_downloading = false;
    bool m_userInitiated = false;
    int m_progressPct = 0;
    QString m_statusText;
    QString m_error;
};

} // namespace prun
