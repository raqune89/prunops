#include "updatechecker.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QUrl>

#ifdef __linux__
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>
#endif

#ifndef PRUNOPS_VERSION
#define PRUNOPS_VERSION "0.3.0"
#endif

namespace prun {

namespace {

#ifdef PRUNOPS_DEV_BUILD
constexpr const char *kLatestReleaseApi = "https://api.github.com/repos/raqune89/prunops-dev/releases?per_page=10";
constexpr const char *kZipAssetName = "prunops-dev-windows-x64.zip";
constexpr bool kAllowPrerelease = true;
#ifdef _WIN32
constexpr const char *kSetupAssetName = "prunops-dev-windows-x64-setup.exe";
#elif defined(__linux__)
constexpr const char *kSetupAssetName = "prunops-dev-linux-x86_64";
#else
constexpr const char *kSetupAssetName = "prunops-dev-windows-x64-setup.exe";
#endif

QString resolveDevGitHubToken() {
    const QString env1 = qEnvironmentVariable("PRUNOPS_DEV_GITHUB_TOKEN").trimmed();
    if (!env1.isEmpty())
        return env1;
    const QString env2 = qEnvironmentVariable("GITHUB_TOKEN").trimmed();
    if (!env2.isEmpty())
        return env2;

    // Try GitHub CLI token if available
    {
        QProcess gh;
        gh.start(QStringLiteral("gh"), {QStringLiteral("auth"), QStringLiteral("token")});
        if (gh.waitForFinished(1500) && gh.exitCode() == 0) {
            const QString tok = QString::fromUtf8(gh.readAllStandardOutput()).trimmed();
            if (!tok.isEmpty())
                return tok;
        }
    }

    // Try non-interactive git credential helper for private raqune89/prunops-dev
    {
        QProcess cred;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("GIT_TERMINAL_PROMPT"), QStringLiteral("0"));
        cred.setProcessEnvironment(env);
        cred.start(QStringLiteral("git"), {QStringLiteral("credential"), QStringLiteral("fill")});
        if (cred.waitForStarted(1000)) {
            cred.write("protocol=https\nhost=github.com\n\n");
            cred.closeWriteChannel();
            if (cred.waitForFinished(1500) && cred.exitCode() == 0) {
                const QString out = QString::fromUtf8(cred.readAllStandardOutput());
                for (const QString &line : out.split('\n')) {
                    if (line.startsWith(QStringLiteral("password="))) {
                        const QString tok = line.mid(9).trimmed();
                        if (!tok.isEmpty())
                            return tok;
                    }
                }
            }
        }
    }
    return {};
}
#else
constexpr const char *kLatestReleaseApi = "https://api.github.com/repos/raqune89/prunops/releases/latest";
constexpr const char *kZipAssetName = "prunops-windows-x64.zip";
constexpr bool kAllowPrerelease = false;
#ifdef _WIN32
constexpr const char *kSetupAssetName = "prunops-windows-x64-setup.exe";
#elif defined(__linux__)
constexpr const char *kSetupAssetName = "prunops-linux-x86_64";
#else
constexpr const char *kSetupAssetName = "prunops-windows-x64-setup.exe";
#endif
#endif
constexpr const char *kChecksumsAssetName = "SHA256SUMS.txt";

QVector<int> parseSemverParts(const QString &raw) {
    const QString norm = UpdateChecker::normalizeVersion(raw);
    const QString core = norm.section('-', 0, 0);
    const QStringList tokens = core.split('.', Qt::SkipEmptyParts);
    QVector<int> parts;
    for (int i = 0; i < 3; ++i) {
        bool ok = false;
        const int v = i < tokens.size() ? tokens[i].toInt(&ok) : 0;
        parts.push_back(ok ? v : 0);
    }
    return parts;
}

QNetworkRequest makeGitHubRequest(const QUrl &url, bool apiJson) {
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setTransferTimeout(apiJson ? 15000 : 120000);
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("prunops/%1 (+https://github.com/raqune89/prunops)").arg(QStringLiteral(PRUNOPS_VERSION)));
    if (apiJson)
        req.setRawHeader("Accept", "application/vnd.github+json");
#ifdef PRUNOPS_DEV_BUILD
    static const QString devToken = resolveDevGitHubToken();
    if (!devToken.isEmpty() && apiJson)
        req.setRawHeader("Authorization", QByteArray("Bearer ") + devToken.toUtf8());
#endif
    return req;
}

} // namespace

UpdateChecker::UpdateChecker(QObject *parent)
    : QObject(parent),
      m_currentVersion(normalizeVersion(QStringLiteral(PRUNOPS_VERSION))) {}

QString UpdateChecker::normalizeVersion(const QString &raw) {
    QString s = raw.trimmed();
    if (s.startsWith('v') || s.startsWith('V'))
        s = s.mid(1);
    return s.trimmed();
}

bool UpdateChecker::isNewerVersion(const QString &candidate, const QString &current) {
    const QString cNorm = normalizeVersion(candidate);
    const QString curNorm = normalizeVersion(current);
    if (cNorm.isEmpty() || curNorm.isEmpty())
        return false;
    const auto a = parseSemverParts(cNorm);
    const auto b = parseSemverParts(curNorm);
    for (int i = 0; i < 3; ++i) {
        if (a[i] != b[i])
            return a[i] > b[i];
    }

    // SemVer 2.0 pre-release comparison (e.g. 0.3.0 > 0.3.0-dev.10 > 0.3.0-dev.2)
    const QString preA = cNorm.contains('-') ? cNorm.section('-', 1) : QString();
    const QString preB = curNorm.contains('-') ? curNorm.section('-', 1) : QString();
    if (preA == preB)
        return false;
    if (preA.isEmpty())
        return true;  // stable > prerelease
    if (preB.isEmpty())
        return false; // prerelease < stable

    const QStringList idA = preA.split('.', Qt::SkipEmptyParts);
    const QStringList idB = preB.split('.', Qt::SkipEmptyParts);
    const int n = std::min(idA.size(), idB.size());
    for (int i = 0; i < n; ++i) {
        if (idA[i] == idB[i])
            continue;
        bool numA = false, numB = false;
        const int vA = idA[i].toInt(&numA);
        const int vB = idB[i].toInt(&numB);
        if (numA && numB)
            return vA > vB;
        if (numA != numB)
            return numB; // numeric < non-numeric per SemVer 2.0
        return QString::compare(idA[i], idB[i], Qt::CaseSensitive) > 0;
    }
    return idA.size() > idB.size();
}

QVariantMap UpdateChecker::parseLatestReleaseJson(const QByteArray &jsonBytes, const QString &currentVersion,
                                                  bool allowPrerelease) {
    QVariantMap out;
    out.insert(QStringLiteral("valid"), false);
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);

    QJsonObject o;
    if (doc.isObject()) {
        const QJsonObject cand = doc.object();
        if (cand.value(QStringLiteral("draft")).toBool(false))
            return out;
        if (!allowPrerelease && cand.value(QStringLiteral("prerelease")).toBool(false))
            return out;
        o = cand;
    } else if (doc.isArray()) {
        for (const QJsonValue &v : doc.array()) {
            const QJsonObject cand = v.toObject();
            if (cand.value(QStringLiteral("draft")).toBool(false))
                continue;
            if (!allowPrerelease && cand.value(QStringLiteral("prerelease")).toBool(false))
                continue;
            o = cand;
            break;
        }
        if (o.isEmpty())
            return out;
    } else {
        return out;
    }

    const QString tag = o.value(QStringLiteral("tag_name")).toString();
    const QString ver = normalizeVersion(tag);
    if (ver.isEmpty())
        return out;

    const QString cur = normalizeVersion(currentVersion);
    QString setupUrl, setupApiUrl, zipUrl, checksumsUrl, checksumsApiUrl;
    qint64 setupSize = 0;
    for (const QJsonValue &av : o.value(QStringLiteral("assets")).toArray()) {
        const QJsonObject ao = av.toObject();
        const QString name = ao.value(QStringLiteral("name")).toString();
        const QString dl = ao.value(QStringLiteral("browser_download_url")).toString();
        const QString api = ao.value(QStringLiteral("url")).toString();
        if (name.compare(QLatin1String(kSetupAssetName), Qt::CaseInsensitive) == 0) {
            setupUrl = dl;
            setupApiUrl = api;
            setupSize = static_cast<qint64>(ao.value(QStringLiteral("size")).toDouble(0.0));
        } else if (name.compare(QLatin1String(kZipAssetName), Qt::CaseInsensitive) == 0) {
            zipUrl = dl;
        } else if (name.compare(QLatin1String(kChecksumsAssetName), Qt::CaseInsensitive) == 0) {
            checksumsUrl = dl;
            checksumsApiUrl = api;
        }
    }

    out.insert(QStringLiteral("valid"), true);
    out.insert(QStringLiteral("version"), ver);
    out.insert(QStringLiteral("currentVersion"), cur);
    out.insert(QStringLiteral("hasUpdate"), isNewerVersion(ver, cur));
    out.insert(QStringLiteral("releaseUrl"), o.value(QStringLiteral("html_url")).toString());
    out.insert(QStringLiteral("notes"), o.value(QStringLiteral("body")).toString().trimmed());
    out.insert(QStringLiteral("setupUrl"), setupUrl);
    out.insert(QStringLiteral("setupApiUrl"), setupApiUrl);
    out.insert(QStringLiteral("setupSize"), setupSize);
    out.insert(QStringLiteral("zipUrl"), zipUrl);
    out.insert(QStringLiteral("checksumsUrl"), checksumsUrl);
    out.insert(QStringLiteral("checksumsApiUrl"), checksumsApiUrl);
    return out;
}

QString UpdateChecker::extractExpectedSha256(const QByteArray &checksumsBytes, const QString &fileName) {
    const QString text = QString::fromUtf8(checksumsBytes);
    const QStringList lines = text.split('\n', Qt::SkipEmptyParts);
    static const QRegularExpression re(QStringLiteral("^([0-9a-fA-F]{64})\\s+\\*?(.+)$"));
    for (const QString &rawLine : lines) {
        const QRegularExpressionMatch m = re.match(rawLine.trimmed());
        if (!m.hasMatch())
            continue;
        const QString hash = m.captured(1).toLower();
        const QString name = m.captured(2).trimmed();
        if (name.compare(fileName, Qt::CaseInsensitive) == 0)
            return hash;
    }
    return {};
}

QString UpdateChecker::sha256FileHex(const QString &filePath) {
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    QCryptographicHash hasher(QCryptographicHash::Sha256);
    if (!hasher.addData(&f))
        return {};
    return QString::fromLatin1(hasher.result().toHex()).toLower();
}

QString UpdateChecker::extractChangelogSince(const QString &changelogMarkdown,
                                             const QString &previousVersion,
                                             const QString &currentVersion) {
    const QString prev = normalizeVersion(previousVersion);
    const QString cur = normalizeVersion(currentVersion);
    const QStringList lines = changelogMarkdown.split('\n');
    static const QRegularExpression headingRe(QStringLiteral("^## \\[([^\\]]+)\\]"));

    QStringList out;
    bool capturing = false;
    bool capturedAny = false;
    for (const QString &line : lines) {
        const QRegularExpressionMatch m = headingRe.match(line.trimmed());
        if (m.hasMatch()) {
            const QString secVer = normalizeVersion(m.captured(1));
            if (prev.isEmpty()) {
                // Only capture the single latest/current release section
                if (capturedAny)
                    break;
                if (cur.isEmpty() || secVer == cur) {
                    capturing = true;
                    capturedAny = true;
                } else {
                    capturing = false;
                }
            } else {
                // Capture every section strictly newer than previousVersion
                if (isNewerVersion(secVer, prev)) {
                    capturing = true;
                    capturedAny = true;
                } else {
                    break;
                }
            }
        }
        if (capturing)
            out << line;
    }
    return out.join('\n').trimmed();
}

bool UpdateChecker::isWindowsInstalledBuild() {
#ifdef _WIN32
    // Installed layout: <installDir>\runtime\prunops-app.exe + <installDir>\unins000.exe
    const QDir appDir(QCoreApplication::applicationDirPath());
    QDir rootDir = appDir;
    if (appDir.dirName().compare(QStringLiteral("runtime"), Qt::CaseInsensitive) == 0)
        rootDir.cdUp();
    return QFileInfo::exists(rootDir.filePath(QStringLiteral("unins000.exe")));
#else
    return false;
#endif
}

bool UpdateChecker::isLinuxSelfUpdateSupported() {
#ifdef __linux__
    const QString exe = QCoreApplication::applicationFilePath();
    if (exe.isEmpty())
        return false;
    const QString dirPath = QFileInfo(exe).absolutePath();
    return ::access(QFile::encodeName(dirPath).constData(), W_OK | X_OK) == 0;
#else
    return false;
#endif
}

bool UpdateChecker::atomicReplaceExecutable(const QString &stagedPath, const QString &targetPath,
                                            QString *errorOut) {
#ifdef __linux__
    const QByteArray staged = QFile::encodeName(stagedPath);
    const QByteArray target = QFile::encodeName(targetPath);
    if (::chmod(staged.constData(), 0755) != 0) {
        if (errorOut)
            *errorOut = QStringLiteral("chmod failed: %1").arg(QString::fromLocal8Bit(std::strerror(errno)));
        return false;
    }
    if (::rename(staged.constData(), target.constData()) != 0) {
        if (errorOut)
            *errorOut = QStringLiteral("rename failed: %1").arg(QString::fromLocal8Bit(std::strerror(errno)));
        return false;
    }
    return true;
#else
    Q_UNUSED(stagedPath);
    Q_UNUSED(targetPath);
    if (errorOut)
        *errorOut = QStringLiteral("Atomic self-replace is Linux-only.");
    return false;
#endif
}

QNetworkReply *UpdateChecker::startAssetGet(const QString &browserUrl, const QString &apiUrl) {
#ifdef PRUNOPS_DEV_BUILD
    static const QString devToken = resolveDevGitHubToken();
    if (!devToken.isEmpty() && !apiUrl.isEmpty()) {
        QNetworkRequest req{QUrl(apiUrl)};
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        req.setTransferTimeout(120000);
        req.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("prunops/%1 (+https://github.com/raqune89/prunops-dev)").arg(QStringLiteral(PRUNOPS_VERSION)));
        req.setRawHeader("Accept", "application/octet-stream");
        req.setRawHeader("Authorization", QByteArray("Bearer ") + devToken.toUtf8());
        return m_nam.get(req);
    }
#else
    Q_UNUSED(apiUrl);
#endif
    return m_nam.get(makeGitHubRequest(QUrl(browserUrl), false));
}

QVariantMap UpdateChecker::state() const {
#ifdef _WIN32
    const bool canAutoInstall = !m_setupUrl.isEmpty() && !m_checksumsUrl.isEmpty();
#elif defined(__linux__)
    const bool canAutoInstall = isLinuxSelfUpdateSupported() && !m_setupUrl.isEmpty() && !m_checksumsUrl.isEmpty();
#else
    const bool canAutoInstall = false;
#endif
    return QVariantMap{
        {QStringLiteral("checking"), m_checking},
        {QStringLiteral("available"), m_available},
        {QStringLiteral("version"), m_latestVersion},
        {QStringLiteral("currentVersion"), m_currentVersion},
        {QStringLiteral("releaseUrl"), m_releaseUrl},
        {QStringLiteral("notes"), m_notes},
        {QStringLiteral("setupUrl"), m_setupUrl},
        {QStringLiteral("setupSizeMb"), m_setupSize > 0 ? (static_cast<double>(m_setupSize) / (1024.0 * 1024.0)) : 0.0},
        {QStringLiteral("canAutoInstall"), canAutoInstall},
        {QStringLiteral("isInstalledWindows"), isWindowsInstalledBuild()},
        {QStringLiteral("downloading"), m_downloading},
        {QStringLiteral("progressPct"), m_progressPct},
        {QStringLiteral("statusText"), m_statusText},
        {QStringLiteral("error"), m_error}
    };
}

void UpdateChecker::setError(const QString &err) {
    m_checking = false;
    m_downloading = false;
    m_error = err;
    m_statusText.clear();
    emit stateChanged();
}

void UpdateChecker::checkLatest(const QString &currentVersion, bool userInitiated) {
    if (m_checking || m_downloading)
        return;

    m_currentVersion = normalizeVersion(currentVersion.isEmpty() ? QStringLiteral(PRUNOPS_VERSION) : currentVersion);
    m_userInitiated = userInitiated;
    m_checking = true;
    m_error.clear();
    m_statusText = QStringLiteral("Checking GitHub for newer releases...");
    emit stateChanged();

    m_checkReply = m_nam.get(makeGitHubRequest(QUrl(QString::fromLatin1(kLatestReleaseApi)), true));
    connect(m_checkReply, &QNetworkReply::finished, this, [this]() {
        QPointer<QNetworkReply> reply = m_checkReply;
        m_checkReply = nullptr;
        if (!reply)
            return;
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            m_checking = false;
            m_statusText.clear();
            if (m_userInitiated)
                m_error = QStringLiteral("Could not check GitHub releases: %1").arg(reply->errorString());
            emit stateChanged();
            emit checkFinished(false, {}, m_userInitiated);
            return;
        }

        const QVariantMap parsed = parseLatestReleaseJson(reply->readAll(), m_currentVersion, kAllowPrerelease);
        m_checking = false;
        if (!parsed.value(QStringLiteral("valid")).toBool()) {
            m_statusText.clear();
            if (m_userInitiated)
                m_error = QStringLiteral("No published release metadata found on GitHub.");
            emit stateChanged();
            emit checkFinished(false, {}, m_userInitiated);
            return;
        }

        m_latestVersion = parsed.value(QStringLiteral("version")).toString();
        m_releaseUrl = parsed.value(QStringLiteral("releaseUrl")).toString();
        m_notes = parsed.value(QStringLiteral("notes")).toString();
        m_setupUrl = parsed.value(QStringLiteral("setupUrl")).toString();
        m_setupApiUrl = parsed.value(QStringLiteral("setupApiUrl")).toString();
        m_setupSize = parsed.value(QStringLiteral("setupSize")).toLongLong();
        m_zipUrl = parsed.value(QStringLiteral("zipUrl")).toString();
        m_checksumsUrl = parsed.value(QStringLiteral("checksumsUrl")).toString();
        m_checksumsApiUrl = parsed.value(QStringLiteral("checksumsApiUrl")).toString();
        m_available = parsed.value(QStringLiteral("hasUpdate")).toBool();
        m_error.clear();
        m_statusText = m_available
                           ? QStringLiteral("Version %1 is available (current: %2).").arg(m_latestVersion, m_currentVersion)
                           : QStringLiteral("PrUn Ops v%1 is up to date!").arg(m_currentVersion);
        emit stateChanged();
        emit checkFinished(m_available, m_latestVersion, m_userInitiated);
    });
}

void UpdateChecker::startDownloadAndInstall() {
    if (!m_available || m_downloading)
        return;

#if !defined(_WIN32) && !defined(__linux__)
    if (!m_releaseUrl.isEmpty())
        QDesktopServices::openUrl(QUrl(m_releaseUrl));
    return;
#else
#ifdef __linux__
    if (!isLinuxSelfUpdateSupported()) {
        if (!m_releaseUrl.isEmpty())
            QDesktopServices::openUrl(QUrl(m_releaseUrl));
        return;
    }
#endif
    if (m_setupUrl.isEmpty() || m_checksumsUrl.isEmpty()) {
        if (!m_releaseUrl.isEmpty())
            QDesktopServices::openUrl(QUrl(m_releaseUrl));
        return;
    }

    m_downloading = true;
    m_progressPct = 0;
    m_error.clear();
    m_statusText = QStringLiteral("Fetching SHA256SUMS.txt...");
    emit stateChanged();

    m_checksumReply = startAssetGet(m_checksumsUrl, m_checksumsApiUrl);
    attachChecksumReply(m_checksumReply, 0);
#endif
}

void UpdateChecker::attachChecksumReply(QNetworkReply *reply, int redirectDepth) {
    if (!reply)
        return;
    connect(reply, &QNetworkReply::finished, this, [this, reply, redirectDepth]() {
        m_checksumReply = nullptr;
        const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (httpStatus >= 300 && httpStatus < 400 && redirectDepth < 3) {
            const QUrl redir = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
            reply->deleteLater();
            if (redir.isValid()) {
                QNetworkRequest r2(redir);
                r2.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
                r2.setTransferTimeout(30000);
                m_checksumReply = m_nam.get(r2);
                attachChecksumReply(m_checksumReply, redirectDepth + 1);
                return;
            }
        }
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            setError(QStringLiteral("Failed to download SHA256SUMS.txt: %1").arg(reply->errorString()));
            return;
        }

        const QString expected = extractExpectedSha256(reply->readAll(), QString::fromLatin1(kSetupAssetName));
        if (expected.isEmpty()) {
            setError(QStringLiteral("Could not find SHA-256 checksum for %1 in SHA256SUMS.txt — update aborted.")
                         .arg(QString::fromLatin1(kSetupAssetName)));
            return;
        }
        beginInstallerDownload(expected);
    });
}

void UpdateChecker::beginInstallerDownload(const QString &expectedSha256) {
    m_expectedSha256 = expectedSha256;
    const QString safeVer = m_latestVersion.isEmpty() ? QStringLiteral("latest") : m_latestVersion;
#ifdef __linux__
    const QString targetExe = QCoreApplication::applicationFilePath();
    m_downloadPath = QFileInfo(targetExe).absolutePath()
                     + QStringLiteral("/.prunops-update-%1.tmp").arg(safeVer);
#else
    m_downloadPath = QDir::temp().filePath(QStringLiteral("prunops-setup-%1.exe").arg(safeVer));
#endif

    if (m_downloadFile.isOpen())
        m_downloadFile.close();
    QFile::remove(m_downloadPath);
    m_downloadFile.setFileName(m_downloadPath);
    if (!m_downloadFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setError(QStringLiteral("Could not create temporary update file at %1.").arg(m_downloadPath));
        return;
    }

    m_statusText = QStringLiteral("Downloading PrUn Ops v%1...").arg(m_latestVersion);
    emit stateChanged();

    m_downloadReply = startAssetGet(m_setupUrl, m_setupApiUrl);
    attachDownloadReply(m_downloadReply, 0);
}

void UpdateChecker::attachDownloadReply(QNetworkReply *reply, int redirectDepth) {
    if (!reply)
        return;
    connect(reply, &QNetworkReply::readyRead, this, [this, reply]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status >= 300 && status < 400)
            return;
        if (m_downloadFile.isOpen())
            m_downloadFile.write(reply->readAll());
    });
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 rec, qint64 tot) {
        const qint64 denom = tot > 0 ? tot : m_setupSize;
        if (denom > 0)
            m_progressPct = std::clamp(static_cast<int>((rec * 100) / denom), 0, 100);
        const double recMb = static_cast<double>(rec) / (1024.0 * 1024.0);
        const double totMb = static_cast<double>(denom) / (1024.0 * 1024.0);
        m_statusText = denom > 0
                           ? QStringLiteral("Downloading v%1... %2% (%3 / %4 MB)")
                                 .arg(m_latestVersion)
                                 .arg(m_progressPct)
                                 .arg(recMb, 0, 'f', 1)
                                 .arg(totMb, 0, 'f', 1)
                           : QStringLiteral("Downloading v%1... %2 MB").arg(m_latestVersion).arg(recMb, 0, 'f', 1);
        emit stateChanged();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, redirectDepth]() {
        m_downloadReply = nullptr;
        const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (httpStatus >= 300 && httpStatus < 400 && redirectDepth < 3) {
            const QUrl redir = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
            reply->deleteLater();
            if (redir.isValid()) {
                // Follow signed S3 redirect WITHOUT Authorization header!
                QNetworkRequest r2(redir);
                r2.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
                r2.setTransferTimeout(120000);
                m_downloadReply = m_nam.get(r2);
                attachDownloadReply(m_downloadReply, redirectDepth + 1);
                return;
            }
        }
        reply->deleteLater();

        if (m_downloadFile.isOpen()) {
            m_downloadFile.write(reply->readAll());
            m_downloadFile.flush();
            m_downloadFile.close();
        }

        if (reply->error() != QNetworkReply::NoError) {
            QFile::remove(m_downloadPath);
            if (reply->error() == QNetworkReply::OperationCanceledError) {
                m_downloading = false;
                m_progressPct = 0;
                m_statusText = QStringLiteral("Update download cancelled.");
                emit stateChanged();
                return;
            }
            setError(QStringLiteral("Download failed: %1").arg(reply->errorString()));
            return;
        }

        m_progressPct = 100;
        m_statusText = QStringLiteral("Verifying SHA-256 checksum...");
        emit stateChanged();

        const QString actual = sha256FileHex(m_downloadPath);
        if (actual.isEmpty() || actual.compare(m_expectedSha256, Qt::CaseInsensitive) != 0) {
            QFile::remove(m_downloadPath);
            setError(QStringLiteral("SHA-256 checksum mismatch — download deleted and update aborted."));
            return;
        }

#ifdef __linux__
        const QString targetExe = QCoreApplication::applicationFilePath();
        QString replaceErr;
        if (!atomicReplaceExecutable(m_downloadPath, targetExe, &replaceErr)) {
            QFile::remove(m_downloadPath);
            setError(QStringLiteral("Failed to replace binary: %1").arg(replaceErr));
            return;
        }
        m_statusText = QStringLiteral("Verified! Restarting into PrUn Ops v%1...").arg(m_latestVersion);
        emit stateChanged();
        const QStringList relaunchArgs = QCoreApplication::arguments().mid(1);
        if (!QProcess::startDetached(targetExe, relaunchArgs)) {
            setError(QStringLiteral("Updated binary installed, but could not relaunch automatically. Please restart PrUn Ops."));
            return;
        }
#else
        m_statusText = QStringLiteral("Verified! Launching PrUn Ops v%1 installer...").arg(m_latestVersion);
        emit stateChanged();

        QStringList args;
        if (isWindowsInstalledBuild()) {
            // Silent in-place upgrade for already-installed apps: closes old app, swaps files, relaunches!
            args << QStringLiteral("/SILENT")
                 << QStringLiteral("/CLOSEAPPLICATIONS")
                 << QStringLiteral("/RESTARTAPPLICATIONS")
                 << QStringLiteral("/SP-");
        } else {
            // Portable zip user: open interactive wizard so they can pick install directory
            args << QStringLiteral("/CLOSEAPPLICATIONS");
        }

        if (!QProcess::startDetached(m_downloadPath, args)) {
            setError(QStringLiteral("Could not launch downloaded installer at %1.").arg(m_downloadPath));
            return;
        }
#endif

        m_downloading = false;
        emit stateChanged();
        emit readyToRestartForInstall();
    });
}

void UpdateChecker::cancelDownload() {
    if (m_checksumReply)
        m_checksumReply->abort();
    if (m_downloadReply)
        m_downloadReply->abort();
    if (m_downloadFile.isOpen()) {
        m_downloadFile.close();
        QFile::remove(m_downloadPath);
    }
    m_downloading = false;
    m_progressPct = 0;
    m_statusText = QStringLiteral("Update download cancelled.");
    emit stateChanged();
}

} // namespace prun
