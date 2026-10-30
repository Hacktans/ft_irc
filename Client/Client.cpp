#include "Client.hpp"

Client::Client(int fd)
{
    this->fd = fd;
    this->realName = "Default";
    this->nickName = "Default";
    this->userName = "Default";
    this->isRegistered = false;
    this->isValidPass = false;
}

Client::~Client()
{
}

Client::Client(const Client &other)
{
    this->fd = other.fd;
    this->realName = other.realName;
    this->nickName = other.nickName;
    this->userName = other.userName;
    this->inputBuffer = other.inputBuffer;
    this->outputBuffer = other.outputBuffer;
    this->isRegistered = other.isRegistered;
    this->isValidPass = other.isValidPass;
}

Client& Client::operator=(const Client& other)
{
    if (this != &other)
    {
        this->fd = other.fd;
        this->realName = other.realName;
        this->nickName = other.nickName;
        this->userName = other.userName;
        this->inputBuffer = other.inputBuffer;
        this->outputBuffer = other.outputBuffer;
        this->isRegistered = other.isRegistered;
        this->isValidPass = other.isValidPass;
    }
    return (*this);
}

void Client::addToInputBuffer(const std::string& str)
{
    this->inputBuffer += str;
}

std::string Client::getInputBuffer() const
{
    return (this->inputBuffer);
}

void Client::clearInputBuffer()
{
    this->inputBuffer = "";
}

void Client::addToOutputBuffer(const std::string& str)
{
    this->outputBuffer += str;
}

std::string Client::getOutputBuffer() const
{
    return (this->outputBuffer);
}

void Client::clearOutputBuffer()
{
    this->outputBuffer = "";
}

void Client::setIsValidPass(bool status)
{
    this->isValidPass = status;
}

bool Client::getIsValidPass() const
{
    return (this->isValidPass);
}

void Client::setNickname(const std::string& nickname)
{
    this->nickName = nickname;
}

std::string Client::getNickname() const
{
    return (this->nickName);
}

void Client::setRealname(const std::string& realname)
{
    this->realName = realname;
}

std::string Client::getRealname() const
{
    return (this->realName);
}

bool Client::getIsRegistered() const
{
    return (this->isRegistered);
}

void Client::setRegistered(bool status)
{
    this->isRegistered = status;
}

std::string Client::getUsername() const
{
    return (this->userName);
}

void Client::setUsername(const std::string& username)
{
    this->userName = username;
}

int Client::getFd() const
{
    return (this->fd);
}
