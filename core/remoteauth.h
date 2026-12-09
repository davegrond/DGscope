#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>

// Bearer token and pairing code for the phone API.
//
// The token is 32 random bytes, kept in QSettings under "server/token" and
// never shown after it is made. A phone pairs with a six-digit code that the
// server page shows: the code is valid for two minutes and for one use, and
// answers with the token. MCP on loopback needs no token.
class RemoteAuth : public QObject {
    Q_OBJECT
public:
    static constexpr int kPairingMs = 2 * 60 * 1000;
    // A code dies after this many wrong guesses, so six digits cannot be
    // brute-forced inside its two-minute life.
    static constexpr int kMaxPairAttempts = 5;

    explicit RemoteAuth(QObject *parent = nullptr);

    QString token() const;      // creates the token on first use
    QString regenerate();       // new token; older phones must pair again
    bool checkToken(const QString &token) const;

    // With pairing on, a phone needs the six-digit code once. With it off the
    // server hands the token to any device on the network it listens on; that
    // suits a scope on the user's own network.
    bool pairingRequired() const { return m_pairingRequired; }
    void setPairingRequired(bool required);

    QString startPairing();     // new six-digit code, valid kPairingMs
    bool pair(const QString &code); // true: code matched and is now used up
    int pairingSecondsLeft() const;
    QString pairingCode() const;    // empty when no code is active
    bool pairingLocked() const { return m_locked; }
    int pairingAttemptsLeft() const;

private:
    static bool sameSecret(const QString &a, const QString &b);
    void load() const;

    mutable QString m_token;
    bool m_pairingRequired = true;
    QString m_code;
    QElapsedTimer m_codeAge;
    int m_attempts = 0;
    bool m_locked = false;
};
