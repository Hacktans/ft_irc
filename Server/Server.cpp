#include "Server.hpp"

bool Server::sigReceived = false;

void Server::signalHandler(int signum)
{
    (void)signum;
    Server::sigReceived = true;
}

Server::Server(std::string portNum, const std::string password)
{
    int p = static_cast<int>(std::strtol(portNum.c_str(), NULL, 10));
    this->port = p;
    this->password = password;
    this->serverFd = -1;
    this->shouldRun = true;
    Server::sigReceived = false;
}

Server::~Server()
{
    for (std::map<std::string, Channel*>::iterator it = this->channels.begin(); it != this->channels.end(); ++it)
    {
        delete it->second;
    }
    this->channels.clear();
    for (std::map<int, Client*>::iterator it = this->clients.begin(); it != this->clients.end(); ++it)
    {
        close(it->first);
        delete it->second;
    }
    this->clients.clear();
    if (this->serverFd != -1)
    {
        close(this->serverFd);
        this->serverFd = -1;
    }
    this->pollFds.clear();
}

Server::Server(const Server& other)
{
    (void)other;
}

Server& Server::operator=(const Server& other)
{
    (void)other;
    return (*this);
}

void Server::stop()
{
    this->shouldRun = false;
}

void Server::sendReply(int fd, const std::string& message)
{
    std::map<int, Client*>::iterator it = this->clients.find(fd);
    if (it != this->clients.end() && !message.empty())
        it->second->addToOutputBuffer(message);
}

void Server::handleClientWrite(int fd)
{
    std::map<int, Client*>::iterator it = this->clients.find(fd);
    if (it == this->clients.end())
        return;
    std::string out = it->second->getOutputBuffer();
    if (out.empty())
        return;
    int sent = send(fd, out.c_str(), out.length(), 0);
    if (sent < 0)
    {
        disconnectClient(fd);
        return;
    }
    it->second->clearOutputBuffer();
    if (static_cast<size_t>(sent) < out.length())
        it->second->addToOutputBuffer(out.substr(sent));
}

void Server::acceptNewClient()
{
    int clientFd = accept(this->serverFd, NULL, NULL);
    if (clientFd == -1)
        return;
    if (fcntl(clientFd, F_SETFL, O_NONBLOCK) == -1)
    {
        close(clientFd);
        return;
    }
    struct pollfd pfd;
    pfd.fd = clientFd;
    pfd.revents = 0;
    pfd.events = POLLIN;
    this->pollFds.push_back(pfd);
    this->clients[clientFd] = new Client(clientFd);
    std::cout << "New client connected! FD: " << clientFd << std::endl;
}

void Server::disconnectClient(int fd)
{
    std::cout << "Client disconnected: " << fd << std::endl;
    std::map<int, Client*>::iterator it = this->clients.find(fd);
    if (it != this->clients.end())
    {
        Client *client = it->second;
        if (client->getIsRegistered())
        {
            std::string quitMsg = RPL_QUIT(client->getNickname(), client->getUsername(), "Client disconnected");
            for (std::map<std::string, Channel*>::iterator ch = this->channels.begin(); ch != this->channels.end(); ++ch)
            {
                if (ch->second->isMember(client))
                    ch->second->broadcast(quitMsg, client);
            }
        }
        // İstemciyi üye/operatör/davetli olduğu tüm kanallardan çıkar ve boş kalan kanalları sil
        std::map<std::string, Channel*>::iterator chIt = this->channels.begin();
        while (chIt != this->channels.end())
        {
            Channel *channel = chIt->second;
            channel->removeMember(client);
            channel->removeOperator(client);
            channel->removeInvited(client);
            if (channel->getMemberNum() == 0)
            {
                delete channel;
                std::map<std::string, Channel*>::iterator toErase = chIt;
                ++chIt;
                this->channels.erase(toErase);
            }
            else
            {
                ++chIt;
            }
        }
        delete client;
        this->clients.erase(it);
    }
    for (std::vector<struct pollfd>::iterator p = this->pollFds.begin();
         p != this->pollFds.end(); ++p)
    {
        if (p->fd == fd)
        {
            this->pollFds.erase(p);
            break;
        }
    }
    close(fd);
}

void Server::processCommand(Client *client, const std::string &command)
{
    if (!client || command.empty())
        return;
    // Baştaki boşlukları temizle
    size_t idx = 0;
    while (idx < command.size() && (command[idx] == ' ' || command[idx] == '\t'))
        idx++;
    if (idx >= command.size())
        return;
    // Komut adını çek
    size_t cmdStart = idx;
    while (idx < command.size() && command[idx] != ' ' && command[idx] != '\t')
        idx++;
    std::string cmd = command.substr(cmdStart, idx - cmdStart);
    for (size_t i = 0; i < cmd.size(); ++i)
        cmd[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(cmd[i])));
    // Parametreleri ayrıştır
    std::vector<std::string> params;
    while (idx < command.size())
    {
        while (idx < command.size() && (command[idx] == ' ' || command[idx] == '\t'))
            idx++;
        if (idx >= command.size())
            break;
        if (command[idx] == ':')
        {
            params.push_back(command.substr(idx + 1));
            break;
        }
        size_t paramStart = idx;
        while (idx < command.size() && command[idx] != ' ' && command[idx] != '\t')
            idx++;
        params.push_back(command.substr(paramStart, idx - paramStart));
    }
    int clientFd = client->getFd();
    chooseCommand(cmd, client, params);
    // Eğer QUIT komutu ile istemci silindiyse artık client pointer'ına dokunma
    if (this->clients.find(clientFd) == this->clients.end())
        return;
    if (!client->getIsRegistered()
        && client->getIsValidPass()
        && client->getNickname() != "Default"
        && client->getUsername() != "Default")
    {
        client->setRegistered(true);
        sendReply(client->getFd(), RPL_WELCOME(client->getNickname()));
        std::cout << "Client is registered: " << client->getNickname() << std::endl;
    }
}

void Server::handleClientData(int fd)
{
    char buffer[1024];
    int rb = recv(fd, buffer, sizeof(buffer), 0);
    if (rb <= 0)
    {
        if (rb < 0)
            return;
        disconnectClient(fd);
    }
    else
    {
        std::string newStr(buffer, rb);
        clients[fd]->addToInputBuffer(newStr);
        std::string currentBuffer = clients[fd]->getInputBuffer();
        size_t pos;
        while ((pos = currentBuffer.find('\n')) != std::string::npos)
        {
            std::string command = currentBuffer.substr(0, pos);
            if (!command.empty() && command[command.length() - 1] == '\r')
                command.erase(command.length() - 1);
            currentBuffer.erase(0, pos + 1);
            clients[fd]->clearInputBuffer();
            clients[fd]->addToInputBuffer(currentBuffer);
            processCommand(clients[fd], command);
            // Eğer komut (örn: QUIT) istemciyi sildiyse fonksiyondan çık
            if (this->clients.find(fd) == this->clients.end())
                return;
        }
    }
}

void Server::run()
{
    initServer();
    while (this->shouldRun && !Server::sigReceived)
    {
        for (size_t i = 1; i < this->pollFds.size(); i++)
        {
            int cfd = this->pollFds[i].fd;
            if (this->clients.find(cfd) != this->clients.end()
                && !this->clients[cfd]->getOutputBuffer().empty())
                this->pollFds[i].events = POLLIN | POLLOUT;
            else
                this->pollFds[i].events = POLLIN;
        }
        int ret = poll(&this->pollFds[0], this->pollFds.size(), -1);
        if (ret == -1)
        {
            if (Server::sigReceived)
                break;
            throw std::runtime_error("poll error");
        }
        for (size_t i = 0; i < this->pollFds.size(); i++)   
        {
            int currentFd = this->pollFds[i].fd;
            int revents = this->pollFds[i].revents;
            if (revents & POLLIN)
            {
                if (currentFd == this->serverFd)
                {
                    acceptNewClient();
                    break;
                }
                handleClientData(currentFd);
                if (this->clients.find(currentFd) == this->clients.end())
                    break;
            }
            if (revents & POLLOUT)
            {
                if (this->clients.find(currentFd) != this->clients.end())
                {
                    handleClientWrite(currentFd);
                    if (this->clients.find(currentFd) == this->clients.end())
                        break;
                }
            }
            if (revents & (POLLERR | POLLHUP | POLLNVAL))
            {
                if (currentFd != this->serverFd && this->clients.find(currentFd) != this->clients.end())
                {
                    disconnectClient(currentFd);
                    break;
                }
            }
        }
    }
}

void Server::initServer()
{
    this->serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (this->serverFd == -1)
        throw std::runtime_error("socket error");
    int opt = 1;
    if (setsockopt(this->serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1)
        throw std::runtime_error("setsockopt error");
    if (fcntl(this->serverFd, F_SETFL, O_NONBLOCK) == -1)
        throw std::runtime_error("fcntl error");

    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(this->port);

    if (bind(this->serverFd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == -1)
        throw std::runtime_error("bind error");
    if (listen(this->serverFd, SOMAXCONN) == -1)
        throw std::runtime_error("listen error");

    struct pollfd pfd;
    pfd.fd = this->serverFd;
    pfd.revents = 0;
    pfd.events = POLLIN;
    this->pollFds.push_back(pfd);
}
