#ifndef SERVER_HPP
#define SERVER_HPP

#include "NumericReply.hpp"
#include <string>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <cerrno>
#include <csignal>
#include <sstream>
#include <sys/socket.h>
#include <vector>
#include <map>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <netinet/in.h>
#include "../Client/Client.hpp"
#include "../Channel/Channel.hpp"

class Server
{
private:
    int                               port;         // Sunucu portu
    std::string                       password;     // Giriş şifresi
    int                               serverFd;     // Ana dinleyici soket fd'si
    bool                              shouldRun;    // Sunucu döngüsü kontrolü
    static bool                       sigReceived;  // Sinyal kontrol bayrağı

    std::vector<struct pollfd>        pollFds;      // poll() için fd dizisi
    std::map<int, Client*>            clients;      // fd -> Client eşleşmesi
    std::map<std::string, Channel*>   channels;     // KanalAdı -> Channel eşleşmesi

    // İçsel (Private) Yardımcı Fonksiyonlar
    void initServer();
    void acceptNewClient();
    void handleClientWrite(int fd);
    void handleClientData(int fd);
    void disconnectClient(int fd);
    void sendReply(int fd, const std::string& message);
    bool isValidNickname(const std::string& nick) const;

    void processCommand(Client* client, const std::string& command);

    void pass(Client *client, std::vector<std::string>& params);
    void nick(Client *client, std::vector<std::string>& params);
    void user(Client *client, std::vector<std::string>& params);
    void join(Client *client, std::vector<std::string>& params);
    void part(Client *client, std::vector<std::string>& params);
    void kick(Client *client, std::vector<std::string>& params);
    void invite(Client *client, std::vector<std::string>& params);
    void mode(Client *client, std::vector<std::string>& params);
    void topic(Client *client, std::vector<std::string>& params);
    void privmsg(Client *client, std::vector<std::string>& params);
    void notice(Client *client, std::vector<std::string>& params);
    void quit(Client *client, std::vector<std::string>& params);

    void channelMsg(Client *client, std::vector<std::string>& params, bool isNotice);
    void chooseCommand(std::string cmd, Client *client, std::vector<std::string>& params);
    Client* findUser(std::string& nick);

    void inviteMode(Channel* channel, bool add);
    void passMode(Channel *channel, std::string& params, bool add);
    void userLimitMode(Channel *channel, std::string& params, bool add);
    void topicMode(Channel *channel, bool add);
    void operatorMode(Channel *channel, std::string& param, bool add);
    std::vector<std::string> splitComma(const std::string& s);

    Server(const Server& other);
    Server& operator=(const Server& other);
public:
    Server(std::string portNum, const std::string password);
    ~Server();

    void run();
    void stop();
    static void signalHandler(int signum);
};

#endif
