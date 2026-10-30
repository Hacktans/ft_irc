#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <climits>
#include <algorithm>
#include <sstream>
#include "../Client/Client.hpp"

class Channel
{
private:
    std::string           name;        // Kanal adı (örn: #42istanbul)
    std::string           topic;       // Kanal başlığı
    std::string           password;    // Kanal şifresi (+k modu için)

    std::vector<Client*>  members;     // Kanaldaki kullanıcılar
    std::vector<Client*>  operators;   // Kanal operatörleri (@)
    std::vector<Client*>  invited;     // Davet listesi (+i modu için)

    unsigned int          userLimit;   // Maksimum kullanıcı sınırı (+l modu için)
    std::map<char, bool>  modes;
public:
    Channel(const std::string& name, const std::string &pass);
    Channel(const Channel& src);
    Channel& operator=(const Channel& src);
    ~Channel();

    // Getters & Setters
    std::string getName() const;
    std::string getTopic() const;
    void setTopic(const std::string& topic);
    std::string getPass() const;
    void setPass(std::string pass);
    void setUserLimit(unsigned int l);
    unsigned int getUserLimit() const;
    unsigned int getMemberNum() const;
    bool isInvited(Client *client) const;
    void sendChannelInfo(Client *client);
    std::string getNamesList() const;

    // Üye Yönetimi
    void addMember(Client* client);
    void removeMember(Client* client);
    bool isMember(Client* client) const;
    void printmembers() const;

    // Operatör Yönetimi
    void addOperator(Client* client);
    void removeOperator(Client* client);
    bool isOperator(Client* client) const;

    // Mod Yönetimi
    void setMode(char mode, bool value);
    bool getMode(char mode) const;

    // Davet Yönetimi
    void addInvited(Client *client);
    void removeInvited(Client *client);
    void broadcast(const std::string& message, Client* sender);
};

#endif
