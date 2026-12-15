#include "MainWindow.h"

#include "../SharedMemoryChat/SharedMemoryChat.h"
#include "../SocketChat/SocketChat.h"
#include "ChatWorker.h"

#include <QAbstractSpinBox>
#include <QCloseEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QThread>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      sidebarFrame(nullptr),
      socketModeButton(nullptr),
      shmModeButton(nullptr),
      userNameInput(nullptr),
      networkConfigGroup(nullptr),
      serverIpInput(nullptr),
      serverPortSpinBox(nullptr),
      connectButton(nullptr),
      sidebarStatusLabel(nullptr),
      sidebarCounterLabel(nullptr),
      channelTitleLabel(nullptr),
      channelMetaLabel(nullptr),
      clearChatButton(nullptr),
      errorBannerFrame(nullptr),
      errorBannerLabel(nullptr),
      dismissErrorButton(nullptr),
      chatScrollArea(nullptr),
      chatContainerWidget(nullptr),
      chatMessagesLayout(nullptr),
      emptyStateWidget(nullptr),
      emptyStateTitle(nullptr),
      emptyStateSubtitle(nullptr),
      composerFrame(nullptr),
      messageInput(nullptr),
      sendButton(nullptr),
      newMessagesButton(nullptr),
      workerThread(nullptr),
      chatWorker(nullptr),
      currentMode(ChatMode::Socket),
      connectionState(ConnectionState::Disconnected),
      sentMessageCount(0),
      receivedMessageCount(0),
      autoScrollEnabled(true),
      updatingScrollBarProgrammatically(false),
      unreadWhileScrolledUp(0) {

    setupUi();
    applyLightMonochromeStyle();
    updateUiState();
    updateCountersLabel();
}

MainWindow::~MainWindow() {
    stopConnection(false);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    stopConnection(false);
    QMainWindow::closeEvent(event);
}

void MainWindow::setupUi() {
    setWindowTitle(QStringLiteral("OS Chat"));
    resize(900, 610);
    setMinimumSize(740, 490);

    auto* centralWidget = new QWidget(this);
    centralWidget->setObjectName(QStringLiteral("rootWidget"));

    auto* mainSplitLayout = new QHBoxLayout(centralWidget);
    mainSplitLayout->setContentsMargins(0, 0, 0, 0);
    mainSplitLayout->setSpacing(0);


    

    sidebarFrame = new QFrame(centralWidget);
    sidebarFrame->setObjectName(QStringLiteral("sidebarFrame"));
    sidebarFrame->setFixedWidth(252);

    auto* sidebarLayout = new QVBoxLayout(sidebarFrame);
    sidebarLayout->setContentsMargins(18, 20, 18, 16);
    sidebarLayout->setSpacing(14);

    
    auto* brandRow = new QHBoxLayout();
    brandRow->setContentsMargins(0, 0, 0, 4);
    auto* appTitleLabel = new QLabel(QStringLiteral("OS Chat"), sidebarFrame);
    appTitleLabel->setObjectName(QStringLiteral("brandTitle"));
    auto* tagLabel = new QLabel(QStringLiteral("IPC"), sidebarFrame);
    tagLabel->setObjectName(QStringLiteral("versionTag"));
    brandRow->addWidget(appTitleLabel);
    brandRow->addStretch();
    brandRow->addWidget(tagLabel);
    sidebarLayout->addLayout(brandRow);

    
    auto* transportHeader = new QLabel(QStringLiteral("TRANSPORT"), sidebarFrame);
    transportHeader->setObjectName(QStringLiteral("sectionLabel"));
    sidebarLayout->addWidget(transportHeader);

    auto* modeGroupLayout = new QVBoxLayout();
    modeGroupLayout->setSpacing(6);

    socketModeButton = new QPushButton(QStringLiteral("Socket Chat\nTCP / Network"), sidebarFrame);
    socketModeButton->setObjectName(QStringLiteral("modeButton"));
    socketModeButton->setCheckable(true);
    socketModeButton->setChecked(true);
    socketModeButton->setCursor(Qt::PointingHandCursor);

    shmModeButton = new QPushButton(QStringLiteral("Shared Memory\nLocal IPC / Semaphores"), sidebarFrame);
    shmModeButton->setObjectName(QStringLiteral("modeButton"));
    shmModeButton->setCheckable(true);
    shmModeButton->setCursor(Qt::PointingHandCursor);

    modeGroupLayout->addWidget(socketModeButton);
    modeGroupLayout->addWidget(shmModeButton);
    sidebarLayout->addLayout(modeGroupLayout);

    auto* dividerTop = new QFrame(sidebarFrame);
    dividerTop->setObjectName(QStringLiteral("hairline"));
    dividerTop->setFixedHeight(1);
    sidebarLayout->addWidget(dividerTop);

    // Section: Connection settings
    auto* configHeader = new QLabel(QStringLiteral("CONNECTION"), sidebarFrame);
    configHeader->setObjectName(QStringLiteral("sectionLabel"));
    sidebarLayout->addWidget(configHeader);

    auto* userBlock = new QVBoxLayout();
    userBlock->setSpacing(5);
    auto* userLabel = new QLabel(QStringLiteral("Username"), sidebarFrame);
    userLabel->setObjectName(QStringLiteral("inputLabel"));
    userNameInput = new QLineEdit(QStringLiteral("User1"), sidebarFrame);
    userNameInput->setPlaceholderText(QStringLiteral("Enter your name"));
    userNameInput->setMaxLength(32);
    userNameInput->setFixedHeight(34);
    userBlock->addWidget(userLabel);
    userBlock->addWidget(userNameInput);
    sidebarLayout->addLayout(userBlock);

    networkConfigGroup = new QWidget(sidebarFrame);
    auto* netRow = new QHBoxLayout(networkConfigGroup);
    netRow->setContentsMargins(0, 0, 0, 0);
    netRow->setSpacing(8);

    auto* ipBlock = new QVBoxLayout();
    ipBlock->setSpacing(5);
    auto* ipLabel = new QLabel(QStringLiteral("Host IP"), networkConfigGroup);
    ipLabel->setObjectName(QStringLiteral("inputLabel"));
    serverIpInput = new QLineEdit(QStringLiteral("127.0.0.1"), networkConfigGroup);
    serverIpInput->setPlaceholderText(QStringLiteral("127.0.0.1"));
    serverIpInput->setFixedHeight(34);
    ipBlock->addWidget(ipLabel);
    ipBlock->addWidget(serverIpInput);

    auto* portBlock = new QVBoxLayout();
    portBlock->setSpacing(5);
    auto* portLabel = new QLabel(QStringLiteral("Port"), networkConfigGroup);
    portLabel->setObjectName(QStringLiteral("inputLabel"));
    serverPortSpinBox = new QSpinBox(networkConfigGroup);
    serverPortSpinBox->setRange(1, 65535);
    serverPortSpinBox->setValue(8080);
    serverPortSpinBox->setButtonSymbols(QAbstractSpinBox::NoButtons);
    serverPortSpinBox->setAlignment(Qt::AlignCenter);
    serverPortSpinBox->setFixedSize(66, 34);
    portBlock->addWidget(portLabel);
    portBlock->addWidget(serverPortSpinBox);

    netRow->addLayout(ipBlock, 1);
    netRow->addLayout(portBlock, 0);
    sidebarLayout->addWidget(networkConfigGroup);

    // Sleek Connect / Disconnect Button
    connectButton = new QPushButton(QStringLiteral("Connect"), sidebarFrame);
    connectButton->setObjectName(QStringLiteral("connectActionButton"));
    connectButton->setCursor(Qt::PointingHandCursor);
    connectButton->setFixedHeight(36);
    sidebarLayout->addWidget(connectButton);

    sidebarLayout->addStretch();

    
    auto* dividerBottom = new QFrame(sidebarFrame);
    dividerBottom->setObjectName(QStringLiteral("hairline"));
    dividerBottom->setFixedHeight(1);
    sidebarLayout->addWidget(dividerBottom);

    auto* footerLayout = new QVBoxLayout();
    footerLayout->setSpacing(4);

    sidebarStatusLabel = new QLabel(QStringLiteral("○  Offline"), sidebarFrame);
    sidebarStatusLabel->setObjectName(QStringLiteral("statusText"));

    sidebarCounterLabel = new QLabel(QStringLiteral("0 sent  ·  0 received"), sidebarFrame);
    sidebarCounterLabel->setObjectName(QStringLiteral("counterText"));

    footerLayout->addWidget(sidebarStatusLabel);
    footerLayout->addWidget(sidebarCounterLabel);
    sidebarLayout->addLayout(footerLayout);

    mainSplitLayout->addWidget(sidebarFrame);


    
    
    auto* rightPane = new QWidget(centralWidget);
    rightPane->setObjectName(QStringLiteral("chatPane"));
    auto* rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    
    auto* topBar = new QFrame(rightPane);
    topBar->setObjectName(QStringLiteral("topBar"));
    topBar->setFixedHeight(54);
    auto* topBarLayout = new QHBoxLayout(topBar);
    topBarLayout->setContentsMargins(22, 0, 18, 0);
    topBarLayout->setSpacing(12);

    channelTitleLabel = new QLabel(QStringLiteral("Socket Chat"), topBar);
    channelTitleLabel->setObjectName(QStringLiteral("channelTitle"));

    channelMetaLabel = new QLabel(QStringLiteral("127.0.0.1:8080"), topBar);
    channelMetaLabel->setObjectName(QStringLiteral("channelMeta"));

    clearChatButton = new QPushButton(QStringLiteral("Clear"), topBar);
    clearChatButton->setObjectName(QStringLiteral("quietButton"));
    clearChatButton->setCursor(Qt::PointingHandCursor);

    topBarLayout->addWidget(channelTitleLabel);
    topBarLayout->addWidget(channelMetaLabel);
    topBarLayout->addStretch();
    topBarLayout->addWidget(clearChatButton);
    rightLayout->addWidget(topBar);

    // Inline error strip
    errorBannerFrame = new QFrame(rightPane);
    errorBannerFrame->setObjectName(QStringLiteral("errorBanner"));
    errorBannerFrame->setVisible(false);
    auto* errorLayout = new QHBoxLayout(errorBannerFrame);
    errorLayout->setContentsMargins(22, 9, 16, 9);
    errorLayout->setSpacing(10);

    errorBannerLabel = new QLabel(errorBannerFrame);
    errorBannerLabel->setWordWrap(true);
    errorBannerLabel->setObjectName(QStringLiteral("errorBannerText"));

    dismissErrorButton = new QPushButton(QStringLiteral("✕"), errorBannerFrame);
    dismissErrorButton->setObjectName(QStringLiteral("quietButton"));
    dismissErrorButton->setFixedSize(24, 24);
    dismissErrorButton->setCursor(Qt::PointingHandCursor);

    errorLayout->addWidget(errorBannerLabel, 1);
    errorLayout->addWidget(dismissErrorButton, 0);
    rightLayout->addWidget(errorBannerFrame);

    // Scrollable message area
    chatScrollArea = new QScrollArea(rightPane);
    chatScrollArea->setObjectName(QStringLiteral("chatScrollArea"));
    chatScrollArea->setWidgetResizable(true);
    chatScrollArea->setFrameShape(QFrame::NoFrame);

    chatContainerWidget = new QWidget(chatScrollArea);
    chatContainerWidget->setObjectName(QStringLiteral("chatContainer"));
    chatMessagesLayout = new QVBoxLayout(chatContainerWidget);
    chatMessagesLayout->setContentsMargins(20, 18, 20, 18);
    chatMessagesLayout->setSpacing(6);

    emptyStateWidget = new QWidget(chatContainerWidget);
    auto* emptyLayout = new QVBoxLayout(emptyStateWidget);
    emptyLayout->setContentsMargins(24, 24, 24, 24);
    emptyLayout->setSpacing(5);

    emptyStateTitle = new QLabel(QStringLiteral("No messages yet"), emptyStateWidget);
    emptyStateTitle->setObjectName(QStringLiteral("emptyTitle"));
    emptyStateTitle->setAlignment(Qt::AlignCenter);

    emptyStateSubtitle = new QLabel(
        QStringLiteral("Enter a username and click Connect. Open a second window to chat live."),
        emptyStateWidget
    );
    emptyStateSubtitle->setObjectName(QStringLiteral("emptySubtitle"));
    emptyStateSubtitle->setAlignment(Qt::AlignCenter);
    emptyStateSubtitle->setWordWrap(true);

    emptyLayout->addWidget(emptyStateTitle);
    emptyLayout->addWidget(emptyStateSubtitle);

    chatMessagesLayout->addStretch();
    chatMessagesLayout->addWidget(emptyStateWidget);
    chatMessagesLayout->addStretch();

    chatScrollArea->setWidget(chatContainerWidget);
    rightLayout->addWidget(chatScrollArea, 1);

    
    auto* jumpBarRow = new QHBoxLayout();
    jumpBarRow->setContentsMargins(20, 4, 20, 6);
    newMessagesButton = new QPushButton(QStringLiteral("↓  New message"), rightPane);
    newMessagesButton->setObjectName(QStringLiteral("jumpToBottomButton"));
    newMessagesButton->setCursor(Qt::PointingHandCursor);
    newMessagesButton->setVisible(false);
    jumpBarRow->addStretch();
    jumpBarRow->addWidget(newMessagesButton);
    jumpBarRow->addStretch();
    rightLayout->addLayout(jumpBarRow);

    
    auto* composerWrapper = new QFrame(rightPane);
    composerWrapper->setObjectName(QStringLiteral("composerWrapper"));
    auto* wrapperLayout = new QHBoxLayout(composerWrapper);
    wrapperLayout->setContentsMargins(20, 14, 20, 16);

    composerFrame = new QFrame(composerWrapper);
    composerFrame->setObjectName(QStringLiteral("composerFrame"));
    auto* composerLayout = new QHBoxLayout(composerFrame);
    composerLayout->setContentsMargins(12, 6, 6, 6);
    composerLayout->setSpacing(8);

    messageInput = new QLineEdit(composerFrame);
    messageInput->setObjectName(QStringLiteral("messageInput"));
    messageInput->setPlaceholderText(QStringLiteral("Connect to start messaging..."));

    sendButton = new QPushButton(QStringLiteral("Send"), composerFrame);
    sendButton->setObjectName(QStringLiteral("sendButton"));
    sendButton->setCursor(Qt::PointingHandCursor);
    sendButton->setFixedSize(76, 32);

    composerLayout->addWidget(messageInput, 1);
    composerLayout->addWidget(sendButton, 0);

    wrapperLayout->addWidget(composerFrame);
    rightLayout->addWidget(composerWrapper);

    mainSplitLayout->addWidget(rightPane, 1);
    setCentralWidget(centralWidget);

    
    connect(socketModeButton, &QPushButton::clicked, this, &MainWindow::onSelectSocketMode);
    connect(shmModeButton, &QPushButton::clicked, this, &MainWindow::onSelectSharedMemoryMode);
    connect(connectButton, &QPushButton::clicked, this, &MainWindow::onConnectButtonClicked);
    connect(sendButton, &QPushButton::clicked, this, &MainWindow::onSendMessageClicked);
    connect(messageInput, &QLineEdit::returnPressed, this, &MainWindow::onSendMessageClicked);
    connect(clearChatButton, &QPushButton::clicked, this, &MainWindow::onClearChatClicked);
    connect(dismissErrorButton, &QPushButton::clicked, this, &MainWindow::clearErrorBanner);
    connect(serverIpInput, &QLineEdit::textChanged, this, [this]() { updateChannelMetaLabel(); });
    connect(serverPortSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() { updateChannelMetaLabel(); });
    connect(newMessagesButton, &QPushButton::clicked, this, [this]() { scrollToBottom(true); });

    if (QScrollBar* vBar = chatScrollArea->verticalScrollBar()) {
        connect(vBar, &QScrollBar::valueChanged, this, [this](int) {
            if (updatingScrollBarProgrammatically) {
                return;
            }
            autoScrollEnabled = isScrolledNearBottom();
            if (autoScrollEnabled && unreadWhileScrolledUp > 0) {
                unreadWhileScrolledUp = 0;
                updateNewMessagesIndicator();
            }
        });

        connect(vBar, &QScrollBar::rangeChanged, this, [this](int, int maxVal) {
            if (autoScrollEnabled) {
                updatingScrollBarProgrammatically = true;
                if (QScrollBar* bar = chatScrollArea->verticalScrollBar()) {
                    bar->setValue(maxVal);
                }
                updatingScrollBarProgrammatically = false;
            }
        });
    }
}

void MainWindow::applyLightMonochromeStyle() {
    setStyleSheet(
        "QMainWindow, QWidget#rootWidget { background-color: #FFFFFF; color: #111111; font-family: 'Segoe UI', sans-serif; }"
        "QFrame#sidebarFrame { background-color: #F7F7F8; border-right: 1px solid #E5E5E5; }"
        "QWidget#chatPane, QScrollArea#chatScrollArea, QWidget#chatContainer { background-color: #FFFFFF; }"
        "QFrame#topBar { background-color: #FFFFFF; border-bottom: 1px solid #EAEAEA; }"
        "QFrame#composerWrapper { background-color: #FFFFFF; border-top: 1px solid #EAEAEA; }"
        "QFrame#composerFrame { background-color: #FAFAFA; border: 1px solid #D4D4D4; border-radius: 8px; }"
        "QFrame#hairline { background-color: #E5E5E5; border: none; }"

        "QLabel#brandTitle { color: #0A0A0A; font-size: 16px; font-weight: 700; letter-spacing: -0.3px; }"
        "QLabel#versionTag { color: #666666; font-family: 'Consolas', monospace; font-size: 10px; font-weight: 600;"
        "  border: 1px solid #D4D4D4; border-radius: 4px; padding: 2px 6px; background-color: #FFFFFF; }"
        "QLabel#sectionLabel { color: #737373; font-size: 10px; font-weight: 700; letter-spacing: 0.9px; margin-top: 2px; }"
        "QLabel#inputLabel { color: #404040; font-size: 11px; font-weight: 600; }"
        "QLabel#channelTitle { color: #0A0A0A; font-size: 14px; font-weight: 700; }"
        "QLabel#channelMeta { color: #737373; font-family: 'Consolas', monospace; font-size: 11px; }"
        "QLabel#statusText { color: #111111; font-size: 12px; font-weight: 600; }"
        "QLabel#counterText { color: #737373; font-family: 'Consolas', monospace; font-size: 11px; }"
        "QLabel#emptyTitle { color: #171717; font-size: 14px; font-weight: 600; }"
        "QLabel#emptySubtitle { color: #737373; font-size: 12px; }"

        "QPushButton#modeButton {"
        "  text-align: left; padding: 9px 12px; border-radius: 7px; font-size: 12px; font-weight: 600;"
        "  background-color: transparent; color: #262626; border: 1px solid transparent;"
        "}"
        "QPushButton#modeButton:hover { background-color: #ECECEE; }"
        "QPushButton#modeButton:checked { background-color: #111111; color: #FFFFFF; border: 1px solid #111111; }"
        "QPushButton#modeButton:disabled { color: #A3A3A3; }"
        "QPushButton#modeButton:checked:disabled { background-color: #3A3A3A; color: #F0F0F0; border-color: #3A3A3A; }"

        "QLineEdit, QSpinBox {"
        "  background-color: #FFFFFF; color: #111111; border: 1px solid #D4D4D4;"
        "  border-radius: 6px; padding: 6px 9px; font-size: 12px;"
        "}"
        "QLineEdit:focus, QSpinBox:focus { border: 1.5px solid #111111; }"
        "QLineEdit:disabled, QSpinBox:disabled { background-color: #EFEFF1; color: #8A8A8A; border-color: #E2E2E5; }"

        "QLineEdit#messageInput { background: transparent; border: none; padding: 4px 2px; font-size: 13px; color: #111111; }"
        "QLineEdit#messageInput:disabled { color: #9A9A9A; }"

        "QPushButton#sendButton {"
        "  background-color: #111111; color: #FFFFFF; border: none; border-radius: 6px;"
        "  font-size: 12px; font-weight: 600;"
        "}"
        "QPushButton#sendButton:hover { background-color: #262626; }"
        "QPushButton#sendButton:disabled { background-color: #E5E5E5; color: #A3A3A3; }"

        "QPushButton#quietButton {"
        "  background: transparent; color: #525252; border: 1px solid transparent;"
        "  border-radius: 5px; padding: 4px 10px; font-size: 11px; font-weight: 600;"
        "}"
        "QPushButton#quietButton:hover { background-color: #F0F0F2; color: #111111; }"

        "QPushButton#jumpToBottomButton {"
        "  background-color: #111111; color: #FFFFFF; border: 1px solid #111111;"
        "  border-radius: 13px; padding: 5px 14px; font-size: 11px; font-weight: 600;"
        "}"
        "QPushButton#jumpToBottomButton:hover { background-color: #292929; }"

        "QFrame#errorBanner { background-color: #F4F4F5; border-bottom: 1px solid #E4E4E7; border-left: 3px solid #111111; }"
        "QLabel#errorBannerText { color: #111111; font-size: 12px; font-weight: 600; }"

        "QScrollBar:vertical { background: transparent; width: 7px; margin: 4px 2px 4px 0; }"
        "QScrollBar::handle:vertical { background: #D4D4D4; border-radius: 3px; min-height: 28px; }"
        "QScrollBar::handle:vertical:hover { background: #A3A3A3; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
    );
}

void MainWindow::updateUiState() {
    const bool isDisconnected = (connectionState == ConnectionState::Disconnected);
    const bool isConnected = (connectionState == ConnectionState::Connected);
    const bool isSocketMode = (currentMode == ChatMode::Socket);

    socketModeButton->setChecked(isSocketMode);
    shmModeButton->setChecked(!isSocketMode);
    socketModeButton->setEnabled(isDisconnected);
    shmModeButton->setEnabled(isDisconnected);

    userNameInput->setEnabled(isDisconnected);
    networkConfigGroup->setVisible(isSocketMode);
    serverIpInput->setEnabled(isDisconnected && isSocketMode);
    serverPortSpinBox->setEnabled(isDisconnected && isSocketMode);

    messageInput->setEnabled(isConnected);
    sendButton->setEnabled(isConnected);
    messageInput->setPlaceholderText(
        isConnected
            ? QStringLiteral("Write a message...")
            : QStringLiteral("Connect to start messaging...")
    );

    channelTitleLabel->setText(isSocketMode ? QStringLiteral("Socket Chat") : QStringLiteral("Shared Memory"));
    updateChannelMetaLabel();

    if (connectionState == ConnectionState::Disconnected) {
        connectButton->setEnabled(true);
        connectButton->setText(QStringLiteral("Connect"));
        connectButton->setStyleSheet(
            "QPushButton {"
            "  background-color: #111111; color: #FFFFFF; border: 1px solid #111111;"
            "  border-radius: 6px; font-size: 12px; font-weight: 600; letter-spacing: 0.2px;"
            "}"
            "QPushButton:hover { background-color: #292929; border-color: #292929; }"
            "QPushButton:pressed { background-color: #000000; }"
        );
        sidebarStatusLabel->setText(QStringLiteral("○  Offline"));
    } else if (connectionState == ConnectionState::Connecting) {
        connectButton->setEnabled(false);
        connectButton->setText(QStringLiteral("Connecting..."));
        connectButton->setStyleSheet(
            "QPushButton {"
            "  background-color: #E5E5E5; color: #525252; border: 1px solid #D4D4D4;"
            "  border-radius: 6px; font-size: 12px; font-weight: 600;"
            "}"
        );
        sidebarStatusLabel->setText(QStringLiteral("◐  Connecting..."));
    } else {
        connectButton->setEnabled(true);
        connectButton->setText(QStringLiteral("Disconnect"));
        connectButton->setStyleSheet(
            "QPushButton {"
            "  background-color: #FFFFFF; color: #111111; border: 1px solid #CCCCCC;"
            "  border-radius: 6px; font-size: 12px; font-weight: 600; letter-spacing: 0.2px;"
            "}"
            "QPushButton:hover { background-color: #F0F0F2; border-color: #111111; }"
            "QPushButton:pressed { background-color: #E5E5E7; }"
        );
        sidebarStatusLabel->setText(QStringLiteral("●  Connected"));
    }
}

void MainWindow::updateChannelMetaLabel() {
    const bool isSocketMode = (currentMode == ChatMode::Socket);
    channelMetaLabel->setText(
        isSocketMode
            ? QStringLiteral("%1:%2").arg(serverIpInput->text().trimmed()).arg(serverPortSpinBox->value())
            : QStringLiteral("localhost / shm")
    );
}

void MainWindow::updateCountersLabel() {
    sidebarCounterLabel->setText(
        QStringLiteral("%1 sent  ·  %2 received").arg(sentMessageCount).arg(receivedMessageCount)
    );
}

void MainWindow::showErrorBanner(const QString& errorText) {
    errorBannerLabel->setText(errorText);
    errorBannerFrame->setVisible(true);
}

void MainWindow::clearErrorBanner() {
    errorBannerLabel->clear();
    errorBannerFrame->setVisible(false);
}

void MainWindow::onSelectSocketMode() {
    if (connectionState != ConnectionState::Disconnected) {
        return;
    }
    currentMode = ChatMode::Socket;
    clearErrorBanner();
    updateUiState();
}

void MainWindow::onSelectSharedMemoryMode() {
    if (connectionState != ConnectionState::Disconnected) {
        return;
    }
    currentMode = ChatMode::SharedMemory;
    clearErrorBanner();
    updateUiState();
}

void MainWindow::onConnectButtonClicked() {
    if (connectionState == ConnectionState::Disconnected) {
        startConnection();
    } else if (connectionState == ConnectionState::Connected) {
        stopConnection(true);
    }
}

std::shared_ptr<IChatSystem> MainWindow::createChatBackend(ChatMode mode) {
    if (mode == ChatMode::Socket) {
        auto backend = std::make_shared<SocketChat>();
        backend->setConnectionConfig(serverIpInput->text().trimmed().toStdString(), serverPortSpinBox->value());
        backend->setUserName(userNameInput->text().trimmed().toStdString());
        return backend;
    }

    auto backend = std::make_shared<SharedMemoryChat>();
    backend->setUserName(userNameInput->text().trimmed().toStdString());
    return backend;
}

QString MainWindow::currentModeLabel() const {
    return (currentMode == ChatMode::Socket)
        ? QStringLiteral("Socket Chat")
        : QStringLiteral("Shared Memory");
}

void MainWindow::startConnection() {
    clearErrorBanner();

    const QString userName = userNameInput->text().trimmed();
    if (userName.isEmpty()) {
        showErrorBanner(QStringLiteral("Enter a username before connecting."));
        userNameInput->setFocus();
        return;
    }

    if (currentMode == ChatMode::Socket) {
        const QString serverIp = serverIpInput->text().trimmed();
        if (serverIp.isEmpty()) {
            showErrorBanner(QStringLiteral("Enter a host IP address (e.g. 127.0.0.1)."));
            serverIpInput->setFocus();
            return;
        }
    }

    cleanupWorkerThread();

    activeChatSystem = createChatBackend(currentMode);
    connectionState = ConnectionState::Connecting;
    updateUiState();

    workerThread = new QThread(this);
    chatWorker = new ChatWorker(activeChatSystem);
    chatWorker->moveToThread(workerThread);

    connect(workerThread, &QThread::started, chatWorker, &ChatWorker::startSession);
    connect(chatWorker, &ChatWorker::connectedSucceeded, this, &MainWindow::onWorkerConnected);
    connect(chatWorker, &ChatWorker::connectFailed, this, &MainWindow::onWorkerConnectFailed);
    connect(chatWorker, &ChatWorker::messageReceived, this, &MainWindow::onWorkerMessageReceived);
    connect(chatWorker, &ChatWorker::connectionLost, this, &MainWindow::onWorkerConnectionLost);
    connect(chatWorker, &ChatWorker::sessionEnded, this, &MainWindow::onWorkerSessionEnded);
    connect(chatWorker, &ChatWorker::sessionEnded, workerThread, &QThread::quit);

    workerThread->start();
}

void MainWindow::stopConnection(bool addSystemNotice) {
    const bool wasConnected = (connectionState == ConnectionState::Connected);

    if (chatWorker) {
        chatWorker->requestStop();
    } else if (activeChatSystem) {
        activeChatSystem->disconnect();
    }

    cleanupWorkerThread();
    activeChatSystem.reset();

    connectionState = ConnectionState::Disconnected;
    updateUiState();

    if (addSystemNotice && wasConnected) {
        appendMessage(
            MessageBubbleWidget::Role::System,
            QString(),
            QStringLiteral("Disconnected from %1").arg(currentModeLabel())
        );
    }
}

void MainWindow::cleanupWorkerThread() {
    if (workerThread) {
        if (workerThread->isRunning()) {
            workerThread->quit();
            if (!workerThread->wait(2000)) {
                workerThread->terminate();
                workerThread->wait(500);
            }
        }
        delete chatWorker;
        chatWorker = nullptr;
        delete workerThread;
        workerThread = nullptr;
    }
}

void MainWindow::onWorkerConnected() {
    connectionState = ConnectionState::Connected;
    updateUiState();

    const QString userName = userNameInput->text().trimmed();
    QString notice;
    if (currentMode == ChatMode::Socket) {
        notice = QStringLiteral("Connected to %1:%2 as %3")
                     .arg(serverIpInput->text().trimmed())
                     .arg(serverPortSpinBox->value())
                     .arg(userName);
    } else {
        notice = QStringLiteral("Connected via Shared Memory as %1").arg(userName);
    }

    appendMessage(MessageBubbleWidget::Role::System, QString(), notice);
    messageInput->setFocus();
}

void MainWindow::onWorkerConnectFailed(const QString& errorMessage) {
    connectionState = ConnectionState::Disconnected;
    showErrorBanner(errorMessage);
    updateUiState();
}

void MainWindow::onWorkerMessageReceived(const QString& rawMessage) {
    const QString trimmed = rawMessage.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }

    if (trimmed.startsWith(QStringLiteral("[SYSTEM]"))) {
        QString systemText = trimmed.mid(8).trimmed();
        appendMessage(MessageBubbleWidget::Role::System, QString(), systemText);
        return;
    }

    ++receivedMessageCount;
    updateCountersLabel();

    const int separatorIndex = trimmed.indexOf(QStringLiteral(": "));
    if (separatorIndex > 0 && separatorIndex < 48) {
        const QString sender = trimmed.left(separatorIndex).trimmed();
        const QString body = trimmed.mid(separatorIndex + 2).trimmed();
        appendMessage(MessageBubbleWidget::Role::Incoming, sender, body);
    } else {
        appendMessage(MessageBubbleWidget::Role::Incoming, QStringLiteral("Peer"), trimmed);
    }
}

void MainWindow::onWorkerConnectionLost(const QString& reason) {
    if (connectionState == ConnectionState::Connected) {
        appendMessage(MessageBubbleWidget::Role::System, QString(), reason);
    }
}

void MainWindow::onWorkerSessionEnded() {
    cleanupWorkerThread();
    activeChatSystem.reset();
    if (connectionState != ConnectionState::Disconnected) {
        connectionState = ConnectionState::Disconnected;
        updateUiState();
    }
}

void MainWindow::onSendMessageClicked() {
    if (connectionState != ConnectionState::Connected || !activeChatSystem) {
        return;
    }

    const QString text = messageInput->text().trimmed();
    if (text.isEmpty()) {
        return;
    }

    clearErrorBanner();

    const QString userName = userNameInput->text().trimmed();
    const std::string wirePayload = (userName + QStringLiteral(": ") + text).toStdString();

    if (!activeChatSystem->sendMessage(wirePayload)) {
        std::string backendError = activeChatSystem->getLastError();
        if (backendError.empty()) {
            backendError = "Failed to send message.";
        }
        showErrorBanner(QString::fromStdString(backendError));
        return;
    }

    ++sentMessageCount;
    updateCountersLabel();

    appendMessage(MessageBubbleWidget::Role::Outgoing, userName, text);
    messageInput->clear();
    messageInput->setFocus();
}

void MainWindow::onClearChatClicked() {
    messageHistory.clear();
    sentMessageCount = 0;
    receivedMessageCount = 0;
    unreadWhileScrolledUp = 0;
    autoScrollEnabled = true;
    updateNewMessagesIndicator();
    updateCountersLabel();
    rebuildChatBubbles();
}

void MainWindow::appendMessage(MessageBubbleWidget::Role role, const QString& sender, const QString& body) {
    
    const bool shouldFollowBottom = (role == MessageBubbleWidget::Role::Outgoing) || autoScrollEnabled || isScrolledNearBottom();
    if (role == MessageBubbleWidget::Role::Outgoing) {
        autoScrollEnabled = true;
        unreadWhileScrolledUp = 0;
        updateNewMessagesIndicator();
    }

    const QString timestamp = QTime::currentTime().toString(QStringLiteral("HH:mm"));
    messageHistory.append({role, sender, body, timestamp});

    
    if (emptyStateWidget && emptyStateWidget->isVisible()) {
        autoScrollEnabled = true;
        rebuildChatBubbles();
        return;
    }

    auto* bubble = new MessageBubbleWidget(role, sender, body, timestamp, chatContainerWidget);
    const int insertPos = chatMessagesLayout->count() > 0 ? chatMessagesLayout->count() - 1 : 0;
    chatMessagesLayout->insertWidget(insertPos, bubble);

    if (shouldFollowBottom) {
        autoScrollEnabled = true;
        scrollToBottom(true);
    } else if (role == MessageBubbleWidget::Role::Incoming) {
        ++unreadWhileScrolledUp;
        updateNewMessagesIndicator();
    }
}

void MainWindow::rebuildChatBubbles() {
    QLayoutItem* item = nullptr;
    while ((item = chatMessagesLayout->takeAt(0)) != nullptr) {
        if (QWidget* widget = item->widget()) {
            if (widget != emptyStateWidget) {
                widget->deleteLater();
            }
        }
        delete item;
    }

    if (messageHistory.isEmpty()) {
        emptyStateWidget->setVisible(true);
        chatMessagesLayout->addStretch();
        chatMessagesLayout->addWidget(emptyStateWidget);
        chatMessagesLayout->addStretch();
        return;
    }

    emptyStateWidget->setVisible(false);
    for (const StoredMessage& entry : messageHistory) {
        auto* bubble = new MessageBubbleWidget(
            entry.role,
            entry.sender,
            entry.body,
            entry.timestamp,
            chatContainerWidget
        );
        chatMessagesLayout->addWidget(bubble);
    }
    chatMessagesLayout->addStretch();
    scrollToBottom(false);
}

bool MainWindow::isScrolledNearBottom() const {
    if (const QScrollBar* bar = chatScrollArea->verticalScrollBar()) {
        return bar->maximum() <= 0 || (bar->maximum() - bar->value()) <= 32;
    }
    return true;
}

void MainWindow::updateNewMessagesIndicator() {
    if (!newMessagesButton) {
        return;
    }
    if (unreadWhileScrolledUp <= 0) {
        newMessagesButton->setVisible(false);
        return;
    }
    newMessagesButton->setText(
        unreadWhileScrolledUp == 1
            ? QStringLiteral("↓  1 new message")
            : QStringLiteral("↓  %1 new messages").arg(unreadWhileScrolledUp)
    );
    newMessagesButton->setVisible(true);
}

void MainWindow::scrollToBottom(bool force) {
    if (force) {
        autoScrollEnabled = true;
        unreadWhileScrolledUp = 0;
        updateNewMessagesIndicator();
    }
    if (!autoScrollEnabled) {
        return;
    }
    QTimer::singleShot(0, this, [this]() {
        if (!autoScrollEnabled) {
            return;
        }
        if (QScrollBar* bar = chatScrollArea->verticalScrollBar()) {
            updatingScrollBarProgrammatically = true;
            bar->setValue(bar->maximum());
            updatingScrollBarProgrammatically = false;
        }
    });
}
