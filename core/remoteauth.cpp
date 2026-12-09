#include "remoteauth.h"

#include <QByteArray>
#include <QRandomGenerator>
#include <QSettings>

namespace {

QString makeToken()
{
    QByteArray bytes(32, Qt::Uninitialized);
    QRandomGenerator *random = QRandomGenerator::system();
    for (int i = 0; i < bytes.size(); ++i)
        bytes[i] = char(random->bounded(256));
    return QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding
                                             | QByteArray::OmitTrailingEquals));
}

QString makeCode()
{
    const int number = int(QRandomGenerator::system()->bounded(1000000));
    return QStringLiteral("%1").arg(number, 6, 10, QLatin1Char('0'));
}

} // namespace

RemoteAuth::RemoteAuth(QObject *parent)
    : QObject(parent)
{
    m_pairingRequired = QSettings().value(QStringLiteral("server/pairing"), true).toBool();
    load();
}

void RemoteAuth::setPairingRequired(bool required)
{
    if (m_pairingRequired == required)
        return;
    m_pairingRequired = required;
    QSettings().setValue(QStringLiteral("server/pairing"), required);
}

void RemoteAuth::load() const
{
    m_token = QSettings().value(QStringLiteral("server/token")).toString();
    if (m_token.size() < 32) {
        m_token = makeToken();
        QSettings().setValue(QStringLiteral("server/token"), m_token);
    }
}

QString RemoteAuth::token() const
{
    if (m_token.isEmpty())
        load();
    return m_token;
}

QString RemoteAuth::regenerate()
{
    m_token = makeToken();
    QSettings().setValue(QStringLiteral("server/token"), m_token);
    return m_token;
}

bool RemoteAuth::sameSecret(const QString &a, const QString &b)
{
    const QByteArray left = a.toUtf8();
    const QByteArray right = b.toUtf8();
    // Compare every byte of the longer string so the time does not depend on
    // where the first difference is.
    int diff = left.size() ^ right.size();
    const int count = qMax(left.size(), right.size());
    for (int i = 0; i < count; ++i) {
        const char l = i < left.size() ? left.at(i) : 0;
        const char r = i < right.size() ? right.at(i) : 0;
        diff |= (l ^ r);
    }
    return diff == 0;
}

bool RemoteAuth::checkToken(const QString &token) const
{
    if (token.isEmpty())
        return false;
    return sameSecret(token, this->token());
}

QString RemoteAuth::startPairing()
{
    m_code = makeCode();
    m_codeAge.start();
    m_attempts = 0;
    m_locked = false;
    return m_code;
}

int RemoteAuth::pairingAttemptsLeft() const
{
    if (pairingSecondsLeft() <= 0)
        return 0;
    return qMax(0, kMaxPairAttempts - m_attempts);
}

int RemoteAuth::pairingSecondsLeft() const
{
    if (m_code.isEmpty() || !m_codeAge.isValid())
        return 0;
    const qint64 left = kPairingMs - m_codeAge.elapsed();
    return left <= 0 ? 0 : int(left / 1000) + 1;
}

QString RemoteAuth::pairingCode() const
{
    return pairingSecondsLeft() > 0 ? m_code : QString();
}

bool RemoteAuth::pair(const QString &code)
{
    const QString wanted = pairingCode();
    if (wanted.isEmpty())
        return false;
    if (!sameSecret(code.trimmed(), wanted)) {
        ++m_attempts;
        if (m_attempts >= kMaxPairAttempts) {
            m_code.clear(); // too many guesses: the code is dead
            m_locked = true;
        }
        return false;
    }
    m_code.clear(); // one use
    m_locked = false;
    return true;
}
