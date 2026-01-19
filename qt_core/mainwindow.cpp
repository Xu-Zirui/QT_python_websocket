#include "mainwindow.h"
#include <QUrl> // Required for QWebSocket

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , centralWidget(new QWidget(this))
    , mainLayout(new QVBoxLayout(centralWidget))
    , launchButton(new QPushButton("Launch Electron UI", centralWidget))
    , electronContainerWidget(new QWidget(centralWidget))
    , tcpServer(nullptr)
    , clientSocket(nullptr)
    , electronProcess(nullptr)
    , m_pySocket(nullptr)
{
    setCentralWidget(centralWidget);
    setWindowTitle("Qt Core with Electron UI");

    setupUI();
    setupServer(); // For Electron window embedding
    setupWebSocket(); // For Python communication
}

MainWindow::~MainWindow()
{
    qDebug() << "DEBUG: MainWindow destructor called. Starting shutdown sequence.";

    // 1. Manually and immediately destroy the embedded window container FIRST.
    if (embeddedContainer) {
        embeddedContainer->setVisible(false);
        embeddedContainer->setParent(nullptr);
        mainLayout->removeWidget(embeddedContainer);
        delete embeddedContainer;
        embeddedContainer = nullptr;
    }

    // 2. NOW, terminate the external process.
    if (electronProcess && electronProcess->state() == QProcess::Running) {
        electronProcess->terminate();
        electronProcess->waitForFinished(3000);
        if (electronProcess && electronProcess->state() == QProcess::Running) {
            electronProcess->kill();
        }
    }

    // 3. Clean up WebSocket connection
    if (m_pySocket) {
        m_pySocket->close();
    }
}

void MainWindow::setupUI()
{
    launchButton->setFixedSize(200, 50);
    mainLayout->addWidget(launchButton, 0, Qt::AlignCenter);

    electronContainerWidget->setStyleSheet("background-color: lightgray; border: 1px solid black;");
    electronContainerWidget->setMinimumSize(800, 600);
    mainLayout->addWidget(electronContainerWidget);

    connect(launchButton, &QPushButton::clicked, this, &MainWindow::on_launchElectron_clicked);
}

void MainWindow::setupServer()
{
    tcpServer = new QTcpServer(this);
    connect(tcpServer, &QTcpServer::newConnection, this, &MainWindow::onNewConnection);

    if (!tcpServer->listen(QHostAddress::LocalHost, 12345)) {
        qWarning() << "Qt Server could not start:" << tcpServer->errorString();
    } else {
        qDebug() << "Qt Server listening on" << tcpServer->serverAddress() << ":" << tcpServer->serverPort();
    }
}

void MainWindow::on_launchElectron_clicked()
{
    if (electronProcess && electronProcess->state() == QProcess::Running) {
        qDebug() << "Electron process already running.";
        return;
    }

    electronProcess = new QProcess(this);
    connect(electronProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &MainWindow::onProcessFinished);
    connect(electronProcess, &QProcess::errorOccurred, this, &MainWindow::onProcessErrorOccurred);

    QString program = "node";
    QStringList arguments;
    arguments << "node_modules/electron/cli.js" << ".";

    QString electronAppPath = "electron_ai_ui";
    electronProcess->setWorkingDirectory(electronAppPath);

    qDebug() << "Attempting to launch Electron process in" << electronAppPath
             << "with command:" << program << arguments.join(" ");
    electronProcess->start(program, arguments);
}

void MainWindow::onNewConnection()
{
    if (clientSocket) {
        qDebug() << "Existing client connected. Disconnecting old one.";
        clientSocket->disconnectFromHost();
        clientSocket->deleteLater();
    }

    clientSocket = tcpServer->nextPendingConnection();
    connect(clientSocket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
    connect(clientSocket, &QTcpSocket::disconnected, this, &MainWindow::onSocketDisconnected);
    qDebug() << "Electron UI connected!";
}

void MainWindow::onReadyRead()
{
    QByteArray data = clientSocket->readAll();
    qDebug() << "Received data from Electron:" << data;
    parseAndHandleMessage(data);
}

void MainWindow::onSocketDisconnected()
{
    qDebug() << "Electron UI disconnected.";
    clientSocket->deleteLater();
    clientSocket = nullptr;
}

void MainWindow::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    qDebug() << "DEBUG: onProcessFinished called. The direct child process has exited.";
    qDebug() << "Electron process finished with exit code:" << exitCode
             << "and status:" << (exitStatus == QProcess::NormalExit ? "NormalExit" : "CrashExit");
    if (electronProcess) {
        electronProcess = nullptr;
    }
}

void MainWindow::onProcessErrorOccurred(QProcess::ProcessError error)
{
    qWarning() << "Error launching Electron process:" << electronProcess->errorString()
               << "Error code:" << error;
}

void MainWindow::parseAndHandleMessage(const QByteArray &data)
{
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        qWarning() << "Received invalid JSON from Electron:" << data;
        return;
    }

    QJsonObject obj = doc.object();
    QString type = obj["type"].toString();

    if (type == "window_handle") {
        QString handleStr = obj["payload"].toObject()["handle"].toString();
        bool ok;
        quintptr windowId = handleStr.toULongLong(&ok);

        if (!ok || windowId == 0) {
            qWarning() << "Received invalid or zero window ID:" << handleStr;
            return;
        }

        qDebug() << "Received valid window ID:" << windowId;
        QWindow *electronWindow = QWindow::fromWinId(windowId);

        if (!electronWindow) {
            qWarning() << "Failed to create QWindow from ID. Maybe the window is already closed?";
            return;
        }

        qDebug() << "Successfully created QWindow from ID.";
        if (electronContainerWidget) {
             embeddedContainer = QWidget::createWindowContainer(electronWindow, this);
             mainLayout->replaceWidget(electronContainerWidget, embeddedContainer);
             delete electronContainerWidget;
             electronContainerWidget = nullptr;
             qDebug() << "Electron window embedded successfully!";
        } else {
             qWarning() << "Container widget no longer exists. Cannot embed window.";
        }
    } else {
        qDebug() << "Received unexpected message type from Electron:" << type;
    }
}

// --- Python Communication Implementation (WebSocket) ---

void MainWindow::setupWebSocket() {
    m_pySocket = new QWebSocket();
    connect(m_pySocket, &QWebSocket::connected, this, &MainWindow::onPySocketConnected);
    connect(m_pySocket, &QWebSocket::disconnected, this, &MainWindow::onPySocketDisconnected);
    connect(m_pySocket, &QWebSocket::textMessageReceived, this, &MainWindow::onPySocketTextMessageReceived);

    QUrl url(QStringLiteral("ws://127.0.0.1:5000/ws/qt"));
    qDebug() << "Connecting to Python WebSocket at" << url;
    m_pySocket->open(url);
}

void MainWindow::onPySocketConnected() {
    qDebug() << "Successfully connected to Python WebSocket server.";
    // Optionally send a hello message
    // m_pySocket->sendTextMessage(QStringLiteral("{\"type\":\"status\", \"payload\":{\"text\":\"Qt client connected\"}}"));
}

void MainWindow::onPySocketDisconnected() {
    qDebug() << "Disconnected from Python WebSocket server.";
    // TODO: Consider implementing a reconnection timer
}

void MainWindow::onPySocketTextMessageReceived(const QString &message) {
    qDebug() << "Message from Python WebSocket:" << message;

    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (doc.isNull()) {
        qWarning() << "Received invalid JSON from Python:" << message;
        return;
    }

    QJsonObject obj = doc.object();
    QString type = obj["type"].toString();

    if (type == "chat_message") {
        handleChatMessage(obj["payload"].toObject());
    } else {
        qDebug() << "Received unknown message type from Python:" << type;
    }
}

void MainWindow::handleChatMessage(const QJsonObject &payload) {
    QString message = payload["text"].toString();
    qDebug() << "Chat message received:" << message;

    // Example of sending a reply back to Python via WebSocket
    if (m_pySocket->isValid()) {
        QJsonObject reply_payload;
        reply_payload["status"] = "processed";
        reply_payload["original_text"] = message;

        QJsonObject reply_message;
        reply_message["type"] = "qt_status_update";
        reply_message["payload"] = reply_payload;
        
        m_pySocket->sendTextMessage(QJsonDocument(reply_message).toJson(QJsonDocument::Compact));
    }
}
