#include "../Server/Server.hpp"

void Server::quit(Client *client, std::vector<std::string>& params)
{
	(void)params;
	disconnectClient(client->getFd());
}

void Server::chooseCommand(std::string cmd, Client *client, std::vector<std::string>& params)
{
	std::string fnc[12] = {
		"NICK", "USER", "PASS", "JOIN", "PART",
		"PRIVMSG", "NOTICE", "KICK", "INVITE", "TOPIC",
		"MODE", "QUIT"
	};
	int i = 0;
	while (i < 12)
	{
		if (cmd == fnc[i])
			break;
		i++;
	}
	switch (i)
	{
	case 0:
		nick(client, params);
		break;
	case 1:
		user(client, params);
		break;
	case 2:
		pass(client, params);
		break;
	case 3:
		join(client, params);
		break;
	case 4:
		part(client, params);
		break;
	case 5:
		privmsg(client, params);
		break;
	case 6:
		notice(client, params);
		break;
	case 7:
		kick(client, params);
		break;
	case 8:
		invite(client, params);
		break;
	case 9:
		topic(client, params);
		break;
	case 10:
		mode(client, params);
		break;
	case 11:
		quit(client, params);
		break;
	default:
		std::cerr << "Command not found: " << cmd << "\n";
		if (client->getIsRegistered())
			sendReply(client->getFd(), ERR_UNKNOWNCOMMAND(client->getNickname(), cmd));
		break;
	}
}
