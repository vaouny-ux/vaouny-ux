#ifndef ICHATSYSTEM_H
#define ICHATSYSTEM_H

#include <string>

class IChatSystem {
public:

    virtual bool connect() = 0;
    virtual bool sendMessage(const std::string& message) = 0;
    virtual std::string receiveMessage() = 0;
    virtual void disconnect() = 0;

    
    virtual void setUserName(const std::string& userName) {
        (void)userName;
    }

    virtual void setConnectionConfig(const std::string& serverIp, int serverPort) {
        (void)serverIp;
        (void)serverPort;
    }

    virtual std::string getLastError() const {
        return "";
    }

    virtual bool isConnected() const {
        return true;
    }

    virtual ~IChatSystem() = default;
};

#endif 
