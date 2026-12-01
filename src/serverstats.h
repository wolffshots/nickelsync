#ifndef SERVERSTATS_H
#define SERVERSTATS_H

#include <QPointer>
#include <QTimer>
#include <QWidget>

class QLabel;
class QNetworkReply;
class QVBoxLayout;

// ServerStats is the read-only view of the reading state that the sync server
// has for the open book: the position, the reading time and the raw location.
// It sends GET <api_endpoint>/v1/library/<ContentID>/state, the request that
// Nickel sends for the book. The endpoint is the api_endpoint that Nickel uses
// for its sync, so the view needs no credentials of its own. The request has no
// X-Kobo-DeviceId header, so Calibre-Web does not change any device state.
//
// The view shows a message at once. load() starts the request and returns.
// The answer or an error replaces the message later.
class ServerStats : public QWidget {
    Q_OBJECT

public:
    // bookId is the ContentID of the open book. spacing is the space between
    // the rows, in pixels.
    ServerStats(QString const &bookId, int spacing, QWidget *parent = nullptr);
    // needsNetwork is false if the view cannot load anything, for example for
    // a sideloaded book. The view then shows the reason.
    bool needsNetwork() const { return ready; }
    // waitForWifi starts load() when wirelessManager emits networkConnected().
    void waitForWifi(QObject *wirelessManager, int timeoutMs);

public Q_SLOTS:
    void load();

private Q_SLOTS:
    void onWifiFailed();
    void onReply();
    void onTimeout();

private:
    void showMessage(QString const &text, char const *state);
    void showStats(QByteArray const &body);
    void addRow(QString const &key, QString const &value);

    QString bookId;
    QString endpoint;
    bool ready = false;
    bool started = false;
    QVBoxLayout *rows;
    QLabel *message;
    QTimer timeout;
    QPointer<QNetworkReply> reply;
};

// PlaceCheck asks the server for the reading state of the open book with the
// same request as ServerStats. NickelSync uses it after a pull that showed no
// Nickel prompt. Nickel shows no prompt for a server position without a
// Location, for example a percentage from a KOReader sync. A push would then
// replace that position on the server with the Kobo position.
class PlaceCheck : public QObject {
    Q_OBJECT

public:
    // Usable: the server position has a Location, or the server has no
    // position. NoLocation: the server has a percentage but no Location.
    // Unknown: no answer, or an answer that is not a reading state.
    // NotChecked: the sync server is not Calibre-Web, or the book is not synced.
    enum Verdict { Usable, NoLocation, Unknown, NotChecked };

    explicit PlaceCheck(QObject *parent = nullptr) : QObject(parent) {}
    // start sends the request. It emits checked() once, also for NotChecked.
    void start(QString const &bookId, int timeoutMs);
    // verdict classifies the body of a 200 answer.
    static Verdict verdict(QByteArray const &body);

Q_SIGNALS:
    void checked(int verdict);

private Q_SLOTS:
    void onReply();
    void onTimeout();
    void onNotChecked();

private:
    void done(Verdict v);

    QTimer timeout;
    QPointer<QNetworkReply> reply;
    bool ended = false;
};

#endif
