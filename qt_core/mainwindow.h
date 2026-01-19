#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QTcpServer>
#include <QTcpSocket>
#include <QProcess>
#include <QWindow>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDebug>
#include <QtWebSockets/QWebSocket> // Include WebSocket header

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Slots for Electron process and window embedding (unchanged)
    void on_launchElectron_clicked();
    void onNewConnection();
    void onReadyRead();
    void onSocketDisconnected();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessErrorOccurred(QProcess::ProcessError error);

    // Slots for Python communication (WebSocket)
    void onPySocketConnected();
    void onPySocketDisconnected();
    void onPySocketTextMessageReceived(const QString &message);

private:
    // UI Elements (unchanged)
    QWidget *centralWidget;
    QVBoxLayout *mainLayout;
    QPushButton *launchButton;
    QWidget *electronContainerWidget;
    QWidget *embeddedContainer = nullptr;

    // Networking for Electron window handle (unchanged)
    QTcpServer *tcpServer;
    QTcpSocket *clientSocket; 

    // Process management (unchanged)
    QProcess *electronProcess;

    // Networking for Python communication (WebSocket)
    QWebSocket *m_pySocket;

    void setupUI();
    void setupServer(); // For Electron window handle
    void setupWebSocket(); // New setup method for Python comms
    void handleChatMessage(const QJsonObject &payload);
    void parseAndHandleMessage(const QByteArray &data); // For Electron window handle
};

#endif // MAINWINDOW_H
