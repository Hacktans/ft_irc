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
    std::string           name;     
    std::string           topic;      
    std::string           password;    

    std::vector<Client*>  members;    
    std::vector<Client*>  operators;   
    std::vector<Client*>  invited;    

    unsigned int          userLimit; 
    std::map<char, bool>  modes;
public:
    Channel(const std::string& name, const std::string &pass);
    Channel(const Channel& src);
    Channel& operator=(const Channel& src);
    ~Channel();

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

    void addMember(Client* client);
    void removeMember(Client* client);
    bool isMember(Client* client) const;
    void printmembers() const;

    void addOperator(Client* client);
    void removeOperator(Client* client);
    bool isOperator(Client* client) const;

    void setMode(char mode, bool value);
    bool getMode(char mode) const;

    void addInvited(Client *client);
    void removeInvited(Client *client);
    void broadcast(const std::string& message, Client* sender);
};

#endif
