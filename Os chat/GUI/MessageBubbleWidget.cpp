#include "MessageBubbleWidget.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QSizePolicy>
#include <QVBoxLayout>

MessageBubbleWidget::MessageBubbleWidget(
    Role role,
    const QString& senderName,
    const QString& messageText,
    const QString& timestamp,
    QWidget* parent)
    : QWidget(parent) {

    auto* outerLayout = new QHBoxLayout(this);
    outerLayout->setContentsMargins(4, 3, 4, 3);
    outerLayout->setSpacing(0);

    if (role == Role::System) {
        outerLayout->addStretch();

        auto* textLabel = new QLabel(QStringLiteral("%1   ·   %2").arg(messageText, timestamp), this);
        textLabel->setAlignment(Qt::AlignCenter);
        textLabel->setWordWrap(true);
        textLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        textLabel->setStyleSheet(
            "color: #7A7A7A; font-size: 11px; padding: 6px 12px; background: transparent;"
        );

        outerLayout->addWidget(textLabel);
        outerLayout->addStretch();
        return;
    }

    auto* bubble = new QFrame(this);
    bubble->setObjectName(role == Role::Outgoing ? QStringLiteral("outgoingBubble") : QStringLiteral("incomingBubble"));
    bubble->setMaximumWidth(480);
    bubble->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);

    if (role == Role::Outgoing) {
        bubble->setStyleSheet(
            "QFrame#outgoingBubble {"
            "  background-color: #111111;"
            "  border: 1px solid #111111;"
            "  border-top-left-radius: 10px;"
            "  border-top-right-radius: 10px;"
            "  border-bottom-left-radius: 10px;"
            "  border-bottom-right-radius: 3px;"
            "}"
        );
    } else {
        bubble->setStyleSheet(
            "QFrame#incomingBubble {"
            "  background-color: #F4F4F5;"
            "  border: 1px solid #E4E4E7;"
            "  border-top-left-radius: 10px;"
            "  border-top-right-radius: 10px;"
            "  border-bottom-right-radius: 10px;"
            "  border-bottom-left-radius: 3px;"
            "}"
        );
    }

    auto* bubbleLayout = new QVBoxLayout(bubble);
    bubbleLayout->setContentsMargins(13, 9, 13, 9);
    bubbleLayout->setSpacing(4);

    auto* headerLayout = new QHBoxLayout();
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(14);

    auto* senderLabel = new QLabel(senderName, bubble);
    auto* timeLabel = new QLabel(timestamp, bubble);

    if (role == Role::Outgoing) {
        senderLabel->setStyleSheet("color: #D4D4D4; font-size: 11px; font-weight: 600; background: transparent;");
        timeLabel->setStyleSheet("color: #8A8A8A; font-family: 'Consolas', monospace; font-size: 10px; background: transparent;");
    } else {
        senderLabel->setStyleSheet("color: #111111; font-size: 11px; font-weight: 600; background: transparent;");
        timeLabel->setStyleSheet("color: #7A7A7A; font-family: 'Consolas', monospace; font-size: 10px; background: transparent;");
    }

    headerLayout->addWidget(senderLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(timeLabel);

    auto* bodyLabel = new QLabel(messageText, bubble);
    bodyLabel->setWordWrap(true);
    bodyLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    bodyLabel->setStyleSheet(
        role == Role::Outgoing
            ? "color: #FFFFFF; font-size: 13px; background: transparent;"
            : "color: #171717; font-size: 13px; background: transparent;"
    );

    bubbleLayout->addLayout(headerLayout);
    bubbleLayout->addWidget(bodyLabel);

    if (role == Role::Outgoing) {
        outerLayout->addStretch();
        outerLayout->addWidget(bubble);
    } else {
        outerLayout->addWidget(bubble);
        outerLayout->addStretch();
    }
}
