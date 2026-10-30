#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <iostream>
#include <string>

class Client
{
private:
    std::string realName;
    std::string nickName;
    std::string userName;
    std::string inputBuffer;
    std::string outputBuffer;
    int         fd;
    bool        isRegistered;
    bool        isValidPass;
public:
    Client(int fd);
    ~Client();
    Client(const Client& other);
    Client& operator=(const Client& other);

    int getFd() const;
    std::string getNickname() const;
    void setNickname(const std::string& nickname);
    std::string getUsername() const;
    void setUsername(const std::string& username);
    std::string getRealname() const;
    void setRealname(const std::string& realname);

    bool getIsRegistered() const;
    void setRegistered(bool status);

    bool getIsValidPass() const;
    void setIsValidPass(bool status);

    void addToInputBuffer(const std::string& str);
    std::string getInputBuffer() const;
    void clearInputBuffer();

    void addToOutputBuffer(const std::string& str);
    std::string getOutputBuffer() const;
    void clearOutputBuffer();
};

#endif
