#include "ChatWorker.h"
#include <QThread>
#include <string>

ChatWorker::ChatWorker(std::shared_ptr<IChatSystem> chatSystem, QObject* parent)
    : QObject(parent),
      chatSystem(std::move(chatSystem)),
      running(false) {}

ChatWorker::~ChatWorker() {
    requestStop();
}

void ChatWorker::requestStop() {
    running.store(false);
    if (chatSystem) {
        chatSystem->disconnect();
    }
}

void ChatWorker::startSession() {
    if (!chatSystem) {
        emit connectFailed(QStringLiteral("No chat backend configured."));
        emit sessionEnded();
        return;
    }

    if (!chatSystem->connect()) {
        std::string backendError = chatSystem->getLastError();
        if (backendError.empty()) {
            backendError = "Failed to establish connection.";
        }
        emit connectFailed(QString::fromStdString(backendError));
        emit sessionEnded();
        return;
    }

    running.store(true);
    emit connectedSucceeded();

    
    while (running.load()) {
        std::string incoming = chatSystem->receiveMessage();

        if (!running.load()) {
            break;
        }

        if (incoming.empty()) {
            if (!chatSystem->isConnected()) {
                emit connectionLost(QStringLiteral("Connection closed by remote host"));
                break;
            }
            
            QThread::msleep(40);
            continue;
        }

        emit messageReceived(QString::fromStdString(incoming));
    }

    emit sessionEnded();
}
