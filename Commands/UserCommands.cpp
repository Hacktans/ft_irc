#include "../Server/Server.hpp"

void Server::nick(Client *client, std::vector<std::string>& params)
{
	std::string currentNick = (client->getNickname() == "Default") ? "*" : client->getNickname();
	if (!client->getIsValidPass())
	{
		sendReply(client->getFd(), ERR_PASSWDMISMATCH(currentNick));
		return;
	}
	if (params.empty() || params[0].empty())
	{
		sendReply(client->getFd(), ERR_NONICKNAMEGIVEN(currentNick));
		return;
	}
	if (!isValidNickname(params[0]))
	{
		sendReply(client->getFd(), ERR_ERRONEUSNICKNAME(currentNick, params[0]));
		return;
	}
	// Aynı nick'i kendi tekrar gönderdiyse işlem yapma
	if (client->getNickname() == params[0])
		return;
	// Tüm client'ları gezerek nick'in kullanımda olup olmadığını kontrol et
	for (std::map<int, Client*>::iterator it = clients.begin(); it != clients.end(); ++it)
	{
		if (it->second != client && params[0] == it->second->getNickname())
		{
			std::cout << "this nickname already uses\n";
			sendReply(client->getFd(), ERR_NICKNAMEINUSE(currentNick, params[0]));
			return;
		}
	}
	std::string oldNick = client->getNickname();
	client->setNickname(params[0]);
	// Kayıtlı bir kullanıcı nick değiştirdiyse kendisine ve bulunduğu kanallara bildir
	if (client->getIsRegistered())
	{
		std::string nickMsg = RPL_NICK(oldNick, client->getUsername(), params[0]);
		sendReply(client->getFd(), nickMsg);
		for (std::map<std::string, Channel*>::iterator chIt = channels.begin(); chIt != channels.end(); ++chIt)
		{
			if (chIt->second->isMember(client))
				chIt->second->broadcast(nickMsg, client);
		}
	}
}

void Server::pass(Client *client, std::vector<std::string>& params)
{
	std::string currentNick = (client->getNickname() == "Default") ? "*" : client->getNickname();
	if (client->getIsRegistered())
	{
		sendReply(client->getFd(), ERR_ALREADYREGISTRED(currentNick));
		return;
	}
	if (params.empty())
	{
		sendReply(client->getFd(), ERR_NEEDMOREPARAMS(currentNick, "PASS"));
		return;
	}
	if (params[0] == this->password)
	{
		std::cout << "Password is correct\n";
		client->setIsValidPass(true);
	}
	else
	{
		std::cout << "Password is not correct\n";
		client->setIsValidPass(false);
		sendReply(client->getFd(), ERR_PASSWDMISMATCH(currentNick));
	}
}

void Server::user(Client *client, std::vector<std::string>& params)
{
	std::string currentNick = (client->getNickname() == "Default") ? "*" : client->getNickname();
	if (!client->getIsValidPass())
	{
		sendReply(client->getFd(), ERR_PASSWDMISMATCH(currentNick));
		return;
	}
	if (client->getIsRegistered())
	{
		sendReply(client->getFd(), ERR_ALREADYREGISTRED(currentNick));
		return;
	}
	if (params.size() < 2)
	{
		sendReply(client->getFd(), ERR_NEEDMOREPARAMS(currentNick, "USER"));
		return;
	}
	client->setUsername(params[0]);
	if (params.size() >= 4)
		client->setRealname(params[3]);
	else
		client->setRealname(params[1]);
}

void Server::privmsg(Client *client, std::vector<std::string>& params)
{
	if (!client->getIsRegistered())
	{
		sendReply(client->getFd(), ERR_NOTREGISTERED(client->getNickname()));
		return;
	}
	if (params.empty())
	{
		sendReply(client->getFd(), ERR_NORECIPIENT(client->getNickname(), "PRIVMSG"));
		return;
	}
	if (params.size() < 2)
	{
		sendReply(client->getFd(), ERR_NOTEXTTOSEND(client->getNickname()));
		return;
	}
	if (params[0][0] == '#')
		channelMsg(client, params, false);
	else
	{
		Client *Target = findUser(params[0]);
		if (!Target)
		{
			std::cerr << "User not found : " << params[0] << std::endl;
			sendReply(client->getFd(), ERR_NOSUCHNICK(client->getNickname(), params[0]));
			return;
		}
		std::string response = ":" + client->getNickname()
			+ "!" + client->getUsername()
			+ "@localhost PRIVMSG "
			+ params[0]
			+ " :" + params[1]
			+ "\r\n";
		sendReply(Target->getFd(), response);
	}
}