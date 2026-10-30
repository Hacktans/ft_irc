#include "Client/Client.hpp"
#include "Channel/Channel.hpp"
#include "Server/Server.hpp"
#include "Parse/Parse.hpp"
#include <csignal>

int main(int ac, char **av)
{
    if (ac != 3 || !Parse::isValidPort(av) || std::string(av[2]).empty())
    {
        std::cerr << "Wrong argument format\nUsage: ./ircserv <port> <password>" << std::endl;
        return 1;
    }
    try
    {
        std::signal(SIGINT, Server::signalHandler);
        std::signal(SIGQUIT, Server::signalHandler);
        std::signal(SIGPIPE, SIG_IGN);

        Server server(av[1], av[2]);
        server.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
