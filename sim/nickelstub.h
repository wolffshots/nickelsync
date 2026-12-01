// Desktop stand-ins for the Nickel classes that src/nickelsync.cc touches.
//
// nickelsync.cc finds Nickel objects by class name (inherits(), qt_metacast())
// and by object name, and it connects Nickel signals by their string
// signatures. So each stand-in has the Nickel class name, and the same
// signals, slots and object names. The stand-ins draw plain Qt widgets that
// look roughly like the Kobo UI. They are not Nickel and do not match it pixel
// for pixel.
#ifndef NICKELSTUB_H
#define NICKELSTUB_H

#include <QFrame>
#include <QLabel>
#include <QList>
#include <QObject>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QWidget>

class QHBoxLayout;

struct Volume {
    int unused;
};

namespace SyncState {
enum SyncType { Full };
}

// SimOptions are the command line options of the sim (see main.cc).
struct SimOptions {
    enum Wifi { WifiOff, WifiOn, WifiFail };
    enum Server { ServerSame, ServerNewer, ServerNone };
    // The answer of the fake server to the server stats request (fakeserver.cc).
    // Store: the sync server is the Kobo store, so NickelSync sends nothing.
    // NoLocation: the server position is a percentage with no Location, as a
    // KOReader sync can leave it.
    enum Stats { StatsOk, StatsSlow, StatsError, StatsMissing, StatsTimeout, StatsStore, StatsNoLocation };
    Wifi wifi = WifiOff;
    Server server = ServerSame;
    Stats stats = StatsOk;
    QString bookId = QStringLiteral("5f0c8a2e-6b1d-4c7e-9a3f-2d8b1e7c4a90"); // the ContentID of the open book
    int connectMs = 2000;
    int pullMs = 1000;
    int syncMs = 3000;
    QStringList barIcons; // other mods with an icon in the reading menu bar
    bool suspendRetry = true; // PowerManager tries to suspend again after a veto
    QString title = QStringLiteral("The Lighthouse Keeper"); // the title of the open book
    QString author = QStringLiteral("Mara Quill");
    bool dark = false; // the open book uses dark mode
};
extern SimOptions simOptions;

// SimStats counts what the stand-ins saw, for the checks of the auto-sync
// scenarios.
struct SimStats {
    int pulls = 0;     // KepubBookReaderBase::onResume
    int pushes = 0;    // ReadingView::sendBookmark
    int syncs = 0;     // N3SyncManager::silentSync
    int toasts = 0;    // MainWindowController::toast
    int vetoes = 0;    // suspend attempts that a ScopedSuspendDisable vetoed
    bool suspended = false;
};
extern SimStats simStats;

// nickelstub_resolve returns the stand-in for a mangled Nickel symbol, or null.
void *nickelstub_resolve(const char *name);
// nickelstub_mainWindow returns the Kobo screen window. It creates it on the
// first call.
QWidget *nickelstub_mainWindow();
class ReadingView *nickelstub_readingView();
class N3PowerWorkflowManager *nickelstub_power();
// fakeserver_start starts the fake Calibre-Web and returns the api_endpoint
// for the Nickel config.
QString fakeserver_start();
bool nickelstub_airplaneMode();

// ---- sync and Wi-Fi ----------------------------------------------------

class N3SyncManager : public QObject {
    Q_OBJECT
public:
    void silentSync();
    bool syncing = false;
Q_SIGNALS:
    void syncStarted(SyncState::SyncType type);
    void finished();
    void downloadStarted(Volume volume);
    void bookmarkRequestSuccess(Volume volume);
};

class WirelessManager : public QObject {
    Q_OBJECT
public:
    bool connected = false;
Q_SIGNALS:
    void networkConnected();
    void networkFailedToConnect();
};

class WirelessWorkflowManager : public QObject {
    Q_OBJECT
public:
    void connectWirelessSilently();
    bool airplaneMode = true;
};

// ---- sleep ---------------------------------------------------------------

// N3PowerWorkflowManager::sleep() does what Nickel's handleSleep() does:
// it emits aboutToSleep(), shows the sleep screen, and asks PowerManager to
// suspend 1 s later.
class N3PowerWorkflowManager : public QObject {
    Q_OBJECT
public:
    void sleep();
    bool sleeping = false;
Q_SIGNALS:
    void aboutToSleep();
};

// PowerManager::suspend() suspends unless a ScopedSuspendDisable exists. After
// a veto it tries again each second if simOptions.suspendRetry is true.
// Whether Nickel tries again is not known.
class PowerManager : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void suspend();
};

// ScopedSuspendDisable vetoes each suspend while it exists, as in Nickel.
class ScopedSuspendDisable : public QObject {
    Q_OBJECT
public:
    ScopedSuspendDisable();
    ~ScopedSuspendDisable();
    static int count;
};

// ---- main window and toasts --------------------------------------------

class N3ToastView : public QFrame {
    Q_OBJECT
public:
    N3ToastView(QWidget *parent, QString const &main, QString const &sub);
};

class MainWindowController : public QObject {
    Q_OBJECT
public:
    void toast(QString const &main, QString const &sub, int ms);
private:
    void showNext();
    QList<QPair<QPair<QString, QString>, int>> queue;
    bool showing = false;
};

class ConfirmationDialog : public QFrame {
    Q_OBJECT
public:
    ConfirmationDialog(QWidget *parent, QString const &title, QString const &text);
};

// ---- reader --------------------------------------------------------------

class KepubBookReaderBase : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
public Q_SLOTS:
    void onResume();
};

class ReadingMenuView : public QWidget {
    Q_OBJECT
public:
    explicit ReadingMenuView(QWidget *parent);
protected:
    void mouseReleaseEvent(QMouseEvent *event) override;
};

class ReadingView : public QWidget {
    Q_OBJECT
public:
    explicit ReadingView(QWidget *parent);
    void showMenu();
    ReadingMenuView *menu = nullptr;
Q_SIGNALS:
    void saveBookmark();
    void sendBookmark(Volume volume);
    void readerDoneLoading();
    void readerWillClose();
protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
};

// ---- widgets that nickelsync.cc constructs in place ---------------------

class TouchLabel : public QLabel {
    Q_OBJECT
    // Nickel draws a tapped label inverted. The style sheet of Ui_N3Dialog
    // sets this property on the labels of a dialog.
    Q_PROPERTY(bool forceRepaintOnInvert MEMBER forceRepaintOnInvert)
public:
    explicit TouchLabel(QWidget *parent) : QLabel(parent) {}
    bool forceRepaintOnInvert = false;
Q_SIGNALS:
    void tapped(bool);
protected:
    void mouseReleaseEvent(QMouseEvent *event) override;
};

// N3ButtonLabel is the Nickel button. primaryButton=true gives the dark style,
// borderedButton=true an outline. Without either, Nickel draws italic text.
class N3ButtonLabel : public TouchLabel {
    Q_OBJECT
public:
    explicit N3ButtonLabel(QWidget *parent);
};

// N3Dialog is the full-screen Nickel page with a title bar and a close button.
// A page over another N3Dialog also gets a back button, as on the device.
class N3Dialog : public QFrame {
    Q_OBJECT
public:
    explicit N3Dialog(QWidget *content);
    QLabel *title;
    QLabel *back;
Q_SIGNALS:
    void closeTapped();
    void backTapped();
};

#endif
