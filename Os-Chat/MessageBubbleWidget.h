#ifndef MESSAGEBUBBLEWIDGET_H
#define MESSAGEBUBBLEWIDGET_H

#include <QString>
#include <QWidget>

class MessageBubbleWidget : public QWidget {
    Q_OBJECT

public:
    enum class Role {
        Outgoing,
        Incoming,
        System
    };

    MessageBubbleWidget(
        Role role,
        const QString& senderName,
        const QString& messageText,
        const QString& timestamp,
        QWidget* parent = nullptr
    );
};

#endif
