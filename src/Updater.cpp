/**
 * <summary>The updater: see Updater.h.</summary>
 */
#include "Updater.h"

#include "DockStore.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTemporaryDir>

using namespace Wobbledock;

namespace {

/** <summary>How long after start the first check waits, so it does not slow the dock appearing or run before the network is up.</summary> */
constexpr int kFirstCheckMs = 90 * 1000;
/** <summary>How often the check runs after that.</summary> */
constexpr int kDailyMs = 24 * 60 * 60 * 1000;
/** <summary>The most GitHub's answer about a release may be. Real ones are a few kilobytes.</summary> */
constexpr qint64 kMaxFeedBytes = 1024 * 1024;
/** <summary>The most a checksum file may be.</summary> */
constexpr qint64 kMaxSumsBytes = 64 * 1024;
/** <summary>The most a release file may be. Real ones are a few megabytes.</summary> */
constexpr qint64 kMaxFileBytes = 200 * 1024 * 1024;
/** <summary>The most a release zip's files may come to once unpacked.</summary> */
constexpr qint64 kMaxUnpackedBytes = 500LL * 1024 * 1024;

/** <summary>The desktop's notification service.</summary> */
const QString kNotifyService = QStringLiteral("org.freedesktop.Notifications");
/** <summary>The object path the notification service answers on, fixed by the freedesktop notification specification.</summary> */
const QString kNotifyPath = QStringLiteral("/org/freedesktop/Notifications");

/**
 * <summary>Whether a test address pair may be used in place of GitHub.</summary>
 * <param name="feed">The feed address given.</param>
 * <param name="trust">The trusted address given.</param>
 * <returns>True only for a trusted address on 127.0.0.1 or localhost, over HTTP or HTTPS, with the feed on the same scheme, host and port. A server anywhere else can never stand in for GitHub, whatever the environment says.</returns>
 */
bool acceptableTest(const QString &feed, const QString &trust)
{
    const QUrl t(trust);
    const QUrl f(feed);
    if (!t.isValid() || !f.isValid() || (t.scheme() != QStringLiteral("http") && t.scheme() != QStringLiteral("https"))) {
        return false;
    }
    if (t.host() != QStringLiteral("127.0.0.1") && t.host() != QStringLiteral("localhost")) {
        return false;
    }
    return f.scheme() == t.scheme() && f.host() == t.host() && f.port(-1) == t.port(-1);
}

/**
 * <summary>The script the .deb is installed with, run as root by pkexec.</summary>
 * <remarks>
 * Its first argument is the sum the .deb must have, its second the
 * downloaded .deb. It copies the .deb into a folder only root can write,
 * checks the sum again on that copy, and installs the copy. So a program
 * running as the user cannot swap the file between the check and the
 * install, however long the password prompt stays open. Exit 3 means the
 * sum did not match. Debconf is told not to ask, and dpkg keeps a changed
 * configuration file rather than stopping to ask, since nobody can answer.
 * </remarks>
 */
const char *kDebScript =
    "set -eu\n"
    "t=$(mktemp -d)\n"
    "trap 'rm -rf \"$t\"' EXIT\n"
    "cp -- \"$2\" \"$t/update.deb\"\n"
    "printf '%s  %s\\n' \"$1\" \"$t/update.deb\" | sha256sum -c --status - || exit 3\n"
    "DEBIAN_FRONTEND=noninteractive apt-get install -y --no-remove "
    "-o Dpkg::Options::=--force-confdef -o Dpkg::Options::=--force-confold \"$t/update.deb\" </dev/null\n";

/**
 * <summary>The user's data folder as install.sh works it out, with links resolved.</summary>
 * <returns>XDG_DATA_HOME, or ~/.local/share when that is unset or empty.</returns>
 */
QString dataHome()
{
    QString d = qEnvironmentVariable("XDG_DATA_HOME");
    if (d.isEmpty()) {
        d = QDir::homePath() + QStringLiteral("/.local/share");
    }
    const QString real = QFileInfo(d).canonicalFilePath();
    return real.isEmpty() ? d : real;
}

/**
 * <summary>The last few lines a program wrote, for a message.</summary>
 * <param name="output">Everything it wrote.</param>
 * <returns>Up to three lines, joined by spaces, at most 300 characters.</returns>
 */
QString tail(const QByteArray &output)
{
    QStringList lines = QString::fromUtf8(output).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    while (lines.size() > 3) {
        lines.removeFirst();
    }
    return lines.join(QLatin1Char(' ')).trimmed().left(300);
}

} // namespace

Updater::Updater(DockStore *store, const QString &programPath, const QString &version, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_programPath(programPath)
    , m_version(version)
    , m_kind(UpdateRules::installKind(programPath, dataHome()))
    , m_feed(QString::fromLatin1(UpdateRules::kFeedUrl))
    , m_trust(QString::fromLatin1(UpdateRules::kTrustedPrefix))
    , m_net(new QNetworkAccessManager(this))
{
    const QString feed = qEnvironmentVariable("WOBBLEDOCK_UPDATE_FEED");
    const QString trust = qEnvironmentVariable("WOBBLEDOCK_UPDATE_TRUST");
    if (!feed.isEmpty() && !trust.isEmpty()) {
        if (acceptableTest(feed, trust)) {
            m_feed = QUrl(feed);
            m_trust = trust;
            qInfo("wobbledock: updates are looked for at a test address");
        } else {
            qWarning("wobbledock: the test update addresses must both be on 127.0.0.1 or localhost; ignored");
        }
    }
    // Every redirect is checked (fetch()): GitHub sends each download on to
    // its file servers over HTTPS, and nowhere else is followed.
    m_net->setRedirectPolicy(QNetworkRequest::UserVerifiedRedirectPolicy);
    m_net->setTransferTimeout(60 * 1000);

    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        check(false);
        m_timer.start(kDailyMs);
    });
    connect(m_store, &DockStore::checkForUpdatesChanged, this, [this] {
        if (m_store->checkForUpdates()) {
            // Switched on: look soon, rather than a day from now.
            m_timer.start(5000);
        } else {
            m_timer.stop();
        }
    });

    QDBusConnection::sessionBus().connect(kNotifyService, kNotifyPath, kNotifyService, QStringLiteral("ActionInvoked"), this,
                                          SLOT(notificationAction(uint, QString)));
    if (QCoreApplication::instance()) {
        QCoreApplication::instance()->installEventFilter(this);
    }
}

Updater::~Updater() = default;

void Updater::start()
{
    if (m_store->checkForUpdates()) {
        m_timer.start(kFirstCheckMs);
    }
}

Wobbledock::UpdateRules::BuildKind Updater::buildKind()
{
#ifdef WOBBLEDOCK_BUILD_KIND_x11
    return UpdateRules::BuildKind::X11;
#else
    return UpdateRules::BuildKind::Plasma;
#endif
}

bool Updater::busy() const
{
    return m_state == QStringLiteral("checking") || m_state == QStringLiteral("downloading") || m_state == QStringLiteral("installing");
}

QString Updater::wantedFile() const
{
    // Only files of this build's own kind (PLAN.md section 25.11 item 3): a
    // Plasma build cannot run from the X11 kind's files, nor the other way.
    return UpdateRules::installFile(m_kind, m_release.version, QSysInfo::currentCpuArchitecture(), buildKind());
}

bool Updater::canInstall() const
{
    if (busy() || !m_release.isValid() || !UpdateRules::shouldOffer(m_version, m_release.version.toString(), QString())) {
        return false;
    }
    const QString file = wantedFile();
    if (file.isEmpty() || !m_release.files.contains(file) || !m_release.files.contains(UpdateRules::sumsName(buildKind()))) {
        return false;
    }
    if (m_kind == UpdateRules::InstallKind::UserZip) {
        return !QStandardPaths::findExecutable(QStringLiteral("unzip")).isEmpty() && !QStandardPaths::findExecutable(QStringLiteral("bash")).isEmpty();
    }
    return !QStandardPaths::findExecutable(QStringLiteral("pkexec")).isEmpty() && !QStandardPaths::findExecutable(QStringLiteral("apt-get")).isEmpty();
}

void Updater::settle(const QString &state, const QString &message)
{
    m_state = state;
    m_message = message;
    Q_EMIT changed();
}

void Updater::checkNow()
{
    if (!busy()) {
        check(true);
    }
}

void Updater::check(bool manual)
{
    if (busy()) {
        return;
    }
    settle(QStringLiteral("checking"), tr("Looking for a new version…"));
    fetch(m_feed, kMaxFeedBytes, [this, manual](const QByteArray &body, const QString &error) {
        if (!error.isEmpty()) {
            settle(QStringLiteral("idle"), tr("Could not look for a new version: %1").arg(error));
            return;
        }
        checked(body, manual);
    });
}

void Updater::checked(const QByteArray &body, bool manual)
{
    const UpdateRules::Release release = UpdateRules::parseRelease(body, m_trust);
    if (!release.isValid()) {
        settle(QStringLiteral("idle"), tr("Could not look for a new version: GitHub's answer could not be read."));
        return;
    }
    m_release = release;
    const QString latest = release.version.toString();
    const QString skipped = manual ? QString() : m_store->skippedUpdate();
    if (!UpdateRules::shouldOffer(m_version, latest, skipped)) {
        if (UpdateRules::shouldOffer(m_version, latest, QString())) {
            settle(QStringLiteral("upToDate"), tr("Version %1 is out; you chose not to be offered it. Check now shows it again.").arg(latest));
        } else {
            settle(QStringLiteral("upToDate"), tr("Wobbledock is up to date. The latest release is %1.").arg(latest));
        }
        return;
    }
    // canInstall() says no while a check is under way, so the state must
    // leave "checking" before it is asked.
    m_state = QStringLiteral("available");
    QString how;
    if (canInstall()) {
        how = m_kind == UpdateRules::InstallKind::Package ? tr("Update now asks for your password, then installs it and restarts the dock.")
                                                          : tr("Update now installs it and restarts the dock.");
    } else if (m_kind == UpdateRules::InstallKind::Other) {
        how = tr("This copy was not installed from a release, so it is not updated here. Get the new version from the release page.");
    } else {
        how = tr("It cannot be installed from here. Get it from the release page.");
    }
    settle(QStringLiteral("available"), tr("Version %1 is out. You have %2. %3").arg(latest, m_version, how));
    if (!manual) {
        announce();
    }
}

void Updater::announce()
{
    const QString latest = m_release.version.toString();
    if (m_announced == latest) {
        return;
    }
    m_announced = latest;
    QStringList actions;
    if (canInstall()) {
        actions << QStringLiteral("install") << tr("Update now");
    }
    actions << QStringLiteral("notes") << tr("Release notes") << QStringLiteral("skip") << tr("Not this version");
    QDBusMessage call = QDBusMessage::createMethodCall(kNotifyService, kNotifyPath, kNotifyService, QStringLiteral("Notify"));
    call << QStringLiteral("Wobbledock") << m_notification << QStringLiteral("wobbledock") << tr("Wobbledock %1 is out").arg(latest)
         << tr("You have %1.").arg(m_version) << actions
         << QVariantMap{{QStringLiteral("desktop-entry"), QStringLiteral("wobbledock")}} << int(0);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<uint> reply = *w;
        if (reply.isValid()) {
            m_notification = reply.value();
        }
        w->deleteLater();
    });
}

void Updater::notificationAction(uint id, const QString &key)
{
    // Only the notification service's own signals arrive here: the
    // connection names it as the sender, and the bus matches that name to
    // its owner, so another program cannot send one that is delivered.
    if (id == 0 || id != m_notification || busy()) {
        return;
    }
    if (key == QStringLiteral("install")) {
        // Offered when the notification was shown; if it can no longer be
        // done here, the release page is the next best thing.
        if (canInstall()) {
            install();
        } else {
            openReleasePage();
        }
    } else if (key == QStringLiteral("notes")) {
        openReleasePage();
    } else if (key == QStringLiteral("skip")) {
        skipThisVersion();
    }
}

void Updater::openReleasePage()
{
    if (m_release.isValid()) {
        QDesktopServices::openUrl(m_release.page);
    }
}

void Updater::skipThisVersion()
{
    if (!m_release.isValid() || busy()) {
        return;
    }
    const QString latest = m_release.version.toString();
    m_store->setSkippedUpdate(latest);
    settle(QStringLiteral("upToDate"), tr("Version %1 is out; you chose not to be offered it. Check now shows it again.").arg(latest));
}

bool Updater::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::Quit || watched != QCoreApplication::instance() || m_quitting || m_state != QStringLiteral("installing")) {
        return QObject::eventFilter(watched, event);
    }
    m_quitWhenDone = true;
    settle(m_state, tr("Wobbledock will quit as soon as the install has finished."));
    event->ignore();
    return true;
}

void Updater::fetch(const QUrl &url, qint64 maxBytes, std::function<void(const QByteArray &, const QString &)> done)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Wobbledock/%1").arg(m_version));
    request.setRawHeader("Accept", url == m_feed ? "application/vnd.github+json" : "application/octet-stream");
    QNetworkReply *reply = m_net->get(request);
    const QString trust = m_trust;
    connect(reply, &QNetworkReply::redirected, reply, [reply, trust](const QUrl &to) {
        if (UpdateRules::redirectAllowed(to, trust)) {
            Q_EMIT reply->redirectAllowed();
        } else {
            reply->setProperty("badRedirect", true);
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::downloadProgress, reply, [reply, maxBytes](qint64 received, qint64 total) {
        if (received > maxBytes || total > maxBytes) {
            reply->setProperty("tooLarge", true);
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::finished, this, [reply, done] {
        reply->deleteLater();
        if (reply->property("tooLarge").toBool()) {
            done(QByteArray(), tr("the file was larger than expected."));
            return;
        }
        if (reply->property("badRedirect").toBool()) {
            done(QByteArray(), tr("GitHub sent the download somewhere it is not allowed to come from."));
            return;
        }
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError || status != 200) {
            if (status == 403 || status == 429) {
                done(QByteArray(), tr("GitHub asked for a pause. It will be tried again later."));
            } else if (status != 0) {
                done(QByteArray(), tr("GitHub answered %1.").arg(status));
            } else {
                done(QByteArray(), tr("GitHub could not be reached."));
            }
            return;
        }
        done(reply->readAll(), QString());
    });
}

void Updater::run(const QString &program, const QStringList &args, int timeoutMs, std::function<void(int, const QByteArray &)> done)
{
    auto *process = new QProcess(this);
    process->setProcessChannelMode(QProcess::MergedChannels);
    auto *timer = new QTimer(process);
    timer->setSingleShot(true);
    // Whichever of finishing, failing to start and running out of time comes
    // first answers; the flag keeps the others from answering again.
    auto settled = std::make_shared<bool>(false);
    auto finish = [process, done, settled](int code) {
        if (*settled) {
            return;
        }
        *settled = true;
        const QByteArray output = process->readAll();
        process->deleteLater();
        done(code, output);
    };
    connect(process, &QProcess::finished, this, [finish](int code, QProcess::ExitStatus status) {
        finish(status == QProcess::NormalExit ? code : -1);
    });
    connect(process, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            finish(-1);
        }
    });
    connect(timer, &QTimer::timeout, this, [process, finish] {
        process->kill();
        finish(-1);
    });
    if (timeoutMs > 0) {
        timer->start(timeoutMs);
    }
    process->start(program, args);
}

void Updater::install()
{
    if (!canInstall()) {
        return;
    }
    const QString base = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(base);
    m_work = std::make_unique<QTemporaryDir>(base + QStringLiteral("/update-XXXXXX"));
    if (!m_work->isValid()) {
        m_work.reset();
        fail(tr("No folder could be made for the download. Nothing was changed."));
        return;
    }
    downloadChecked([this](const QString &path) {
        if (m_kind == UpdateRules::InstallKind::UserZip) {
            installZip(path);
        } else {
            installDeb(path);
        }
    });
}

void Updater::downloadChecked(std::function<void(const QString &)> next)
{
    const QString file = wantedFile();
    settle(QStringLiteral("downloading"), tr("Downloading version %1…").arg(m_release.version.toString()));
    fetch(m_release.files.value(UpdateRules::sumsName(buildKind())), kMaxSumsBytes,
          [this, file, next](const QByteArray &sums, const QString &error) {
              if (!error.isEmpty()) {
                  fail(tr("The checksum file could not be downloaded: %1 Nothing was changed.").arg(error));
                  return;
              }
              const QByteArray expected = UpdateRules::parseSums(sums).value(file);
              if (expected.isEmpty()) {
                  fail(tr("The release has no checksum for %1. Nothing was changed.").arg(file));
                  return;
              }
              fetch(m_release.files.value(file), kMaxFileBytes, [this, file, expected, next](const QByteArray &body, const QString &error) {
                  if (!error.isEmpty()) {
                      fail(tr("%1 could not be downloaded: %2 Nothing was changed.").arg(file, error));
                      return;
                  }
                  const QByteArray got = QCryptographicHash::hash(body, QCryptographicHash::Sha256).toHex();
                  if (got != expected) {
                      fail(tr("%1 did not match its checksum, so it was not used. Nothing was changed.").arg(file));
                      return;
                  }
                  const QString path = m_work->filePath(file);
                  QFile out(path);
                  if (!out.open(QIODevice::WriteOnly) || out.write(body) != body.size() || !out.flush()) {
                      fail(tr("%1 could not be saved. Nothing was changed.").arg(file));
                      return;
                  }
                  out.close();
                  m_expectedSum = expected;
                  next(path);
              });
          });
}

void Updater::installZip(const QString &zipPath)
{
    settle(QStringLiteral("installing"), tr("Installing version %1…").arg(m_release.version.toString()));
    run(QStringLiteral("unzip"), {QStringLiteral("-Z1"), zipPath}, 30000, [this, zipPath](int code, const QByteArray &list) {
        const QStringList entries = QString::fromUtf8(list).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        if (code != 0 || !UpdateRules::zipEntriesSafe(entries)) {
            fail(tr("The release zip was not as expected, so it was not unpacked. Nothing was changed."));
            return;
        }
        run(QStringLiteral("unzip"), {QStringLiteral("-Z"), zipPath}, 30000, [this, zipPath](int code, const QByteArray &listing) {
            if (code != 0 || !UpdateRules::zipListingSafe(QString::fromUtf8(listing), kMaxUnpackedBytes)) {
                fail(tr("The release zip holds links or is too large once unpacked, so it was not unpacked. Nothing was changed."));
                return;
            }
            unpackZip(zipPath);
        });
    });
}

void Updater::unpackZip(const QString &zipPath)
{
    const QString unpacked = m_work->filePath(QStringLiteral("unpacked"));
    run(QStringLiteral("unzip"), {QStringLiteral("-q"), zipPath, QStringLiteral("-d"), unpacked}, 60000,
        [this, unpacked](int code, const QByteArray &output) {
            if (code != 0) {
                fail(tr("The release zip could not be unpacked (%1). Nothing was changed.").arg(tail(output)));
                return;
            }
            const QString program = unpacked + QStringLiteral("/bin/wobbledock");
            // Proves the new program starts on this machine, with the
            // libraries it has, and is the version promised, before the
            // running one is touched.
            run(program, {QStringLiteral("--version")}, 20000, [this, unpacked](int code, const QByteArray &output) {
                const QString wanted = m_release.version.toString();
                const QStringList words = QString::fromUtf8(output).split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
                if (code != 0 || !words.contains(wanted)) {
                    fail(tr("The new program would not start on this machine (%1). Nothing was changed.").arg(tail(output)));
                    return;
                }
                // The running program is kept beside the new one, so it
                // can be put back by hand if the new one misbehaves.
                // Copied under a passing name first, so a copy that fails
                // (a full disc) leaves any earlier wobbledock.previous as it was.
                const QString previous = QFileInfo(m_programPath).absolutePath() + QStringLiteral("/wobbledock.previous");
                const QString passing = previous + QStringLiteral(".new");
                QFile::remove(passing);
                if (!QFile::copy(m_programPath, passing)) {
                    QFile::remove(passing);
                    fail(tr("The present program could not be kept as wobbledock.previous, so nothing was installed. Nothing was changed."));
                    return;
                }
                QFile::remove(previous);
                if (!QFile::rename(passing, previous)) {
                    fail(tr("The present program could not be kept as wobbledock.previous, so nothing was installed. Nothing was changed."));
                    return;
                }
                run(QStringLiteral("bash"), {unpacked + QStringLiteral("/install.sh")}, 60000, [this](int code, const QByteArray &output) {
                    if (code != 0) {
                        fail(tr("The install script failed (%1). The program may be part installed; the one you had is kept as wobbledock.previous.")
                                 .arg(tail(output)));
                        return;
                    }
                    restart();
                });
            });
        });
}

void Updater::installDeb(const QString &debPath)
{
    settle(QStringLiteral("installing"), tr("Installing version %1. The desktop will ask for your password…").arg(m_release.version.toString()));
    // Run as root: copies the .deb where only root can write, checks its
    // sum again there and installs that copy (kDebScript). --no-remove: if
    // installing it would take any other package away, apt-get stops rather
    // than doing it. No time limit: the password prompt waits for the user,
    // and stopping pkexec would not stop an apt-get already under way.
    run(QStringLiteral("pkexec"),
        {QStringLiteral("/bin/sh"), QStringLiteral("-c"), QString::fromLatin1(kDebScript), QStringLiteral("sh"), QString::fromLatin1(m_expectedSum), debPath},
        0, [this](int code, const QByteArray &output) {
            if (code == 126 || code == 127) {
                fail(tr("The password was not given, so nothing was installed. Nothing was changed."));
                return;
            }
            if (code == 3) {
                fail(tr("The .deb changed after it was checked, so it was not installed. Nothing was changed."));
                return;
            }
            if (code != 0) {
                fail(tr("The package tool could not install it (%1). Your system's package manager says what state it is in.").arg(tail(output)));
                return;
            }
            restart();
        });
}

void Updater::restart()
{
    settle(QStringLiteral("installing"), tr("Version %1 is installed. Restarting…").arg(m_release.version.toString()));
    m_work.reset();
    // Its buttons would do nothing in the new program, which has its own.
    if (m_notification != 0) {
        QDBusConnection::sessionBus().call(QDBusMessage::createMethodCall(kNotifyService, kNotifyPath, kNotifyService,
                                                                          QStringLiteral("CloseNotification"))
                                               << m_notification,
                                           QDBus::NoBlock);
    }
    // The new program waits for this one to let go of the lock; this one
    // quits normally, so Plasma's panel is put back first.
    if (!QProcess::startDetached(m_programPath, {QStringLiteral("--wait-for-lock")})) {
        settle(QStringLiteral("failed"), tr("Version %1 is installed, but it could not be started. Quit Wobbledock and start it again.")
                                             .arg(m_release.version.toString()));
        return;
    }
    m_quitting = true;
    QCoreApplication::quit();
}

void Updater::fail(const QString &why)
{
    m_work.reset();
    settle(QStringLiteral("failed"), why);
    if (m_quitWhenDone) {
        m_quitting = true;
        QCoreApplication::quit();
    }
}
