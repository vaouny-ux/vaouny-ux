#ifndef CHATWORKER_H
#define CHATWORKER_H

#include "../Common/IChatSystem.h"

#include <QObject>
#include <QString>
#include <atomic>
#include <memory>


class ChatWorker : public QObject {
    Q_OBJECT

public:
    explicit ChatWorker(std::shared_ptr<IChatSystem> chatSystem, QObject* parent = nullptr);
    ~ChatWorker() override;

   
    void requestStop();

public slots:
    void startSession();

signals:
    void connectedSucceeded();
    void connectFailed(const QString& errorMessage);
    void messageReceived(const QString& rawMessage);
    void connectionLost(const QString& reason);
    void sessionEnded();

private:
    std::shared_ptr<IChatSystem> chatSystem;
    std::atomic<bool> running;
};

#endif 
