#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "../Common/IChatSystem.h"
#include "MessageBubbleWidget.h"

#include <QMainWindow>
#include <QString>
#include <QVector>
#include <memory>

class ChatWorker;
class QCloseEvent;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QSpinBox;
class QThread;
class QVBoxLayout;


class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onSelectSocketMode();
    void onSelectSharedMemoryMode();
    void onConnectButtonClicked();
    void onSendMessageClicked();
    void onClearChatClicked();


    void onWorkerConnected();
    void onWorkerConnectFailed(const QString& errorMessage);
    void onWorkerMessageReceived(const QString& rawMessage);
    void onWorkerConnectionLost(const QString& reason);
    void onWorkerSessionEnded();

private:
    enum class ChatMode {
        Socket = 0,
        SharedMemory = 1
    };

    enum class ConnectionState {
        Disconnected,
        Connecting,
        Connected
    };

    struct StoredMessage {
        MessageBubbleWidget::Role role;
        QString sender;
        QString body;
        QString timestamp;
    };

    void setupUi();
    void applyLightMonochromeStyle();
    void updateUiState();
    void updateChannelMetaLabel();
    void updateCountersLabel();
    void showErrorBanner(const QString& errorText);
    void clearErrorBanner();

    void startConnection();
    void stopConnection(bool addSystemNotice);
    void cleanupWorkerThread();

    void appendMessage(MessageBubbleWidget::Role role, const QString& sender, const QString& body);
    void rebuildChatBubbles();
    void scrollToBottom(bool force);
    void updateNewMessagesIndicator();
    bool isScrolledNearBottom() const;

    std::shared_ptr<IChatSystem> createChatBackend(ChatMode mode);
    QString currentModeLabel() const;

    QFrame* sidebarFrame;
    QPushButton* socketModeButton;
    QPushButton* shmModeButton;

    QLineEdit* userNameInput;
    QWidget* networkConfigGroup;
    QLineEdit* serverIpInput;
    QSpinBox* serverPortSpinBox;
    QPushButton* connectButton;

    QLabel* sidebarStatusLabel;
    QLabel* sidebarCounterLabel;


    QLabel* channelTitleLabel;
    QLabel* channelMetaLabel;
    QPushButton* clearChatButton;

    QFrame* errorBannerFrame;
    QLabel* errorBannerLabel;
    QPushButton* dismissErrorButton;

    QScrollArea* chatScrollArea;
    QWidget* chatContainerWidget;
    QVBoxLayout* chatMessagesLayout;
    QWidget* emptyStateWidget;
    QLabel* emptyStateTitle;
    QLabel* emptyStateSubtitle;

    QFrame* composerFrame;
    QLineEdit* messageInput;
    QPushButton* sendButton;
    QPushButton* newMessagesButton;

    
    std::shared_ptr<IChatSystem> activeChatSystem;
    QThread* workerThread;
    ChatWorker* chatWorker;

    ChatMode currentMode;
    ConnectionState connectionState;
    int sentMessageCount;
    int receivedMessageCount;
    bool autoScrollEnabled;
    bool updatingScrollBarProgrammatically;
    int unreadWhileScrolledUp;
    QVector<StoredMessage> messageHistory;
};

#endif
