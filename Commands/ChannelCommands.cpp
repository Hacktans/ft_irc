#include "../Server/Server.hpp"

void Server::join(Client *client, std::vector<std::string>& params)
{
	if (!client->getIsRegistered())
	{
		sendReply(client->getFd(), ERR_NOTREGISTERED(client->getNickname()));
		return;
	}
	if (params.empty() || params[0].empty())
	{
		sendReply(client->getFd(), ERR_NEEDMOREPARAMS(client->getNickname(), "JOIN"));
		return;
	}
	std::vector<std::string> chanList = splitComma(params[0]);
	std::vector<std::string> keyList;
	if (params.size() > 1)
		keyList = splitComma(params[1]);
	for (size_t idx = 0; idx < chanList.size(); ++idx)
	{
		std::string channelName = chanList[idx];
		std::string pass = (idx < keyList.size()) ? keyList[idx] : "";
		if (channelName.empty() || channelName[0] != '#')
		{
			sendReply(client->getFd(), ERR_NOSUCHCHANNEL(client->getNickname(), channelName));
			continue;
		}
		std::map<std::string, Channel*>::iterator it = this->channels.find(channelName);
		if (it != this->channels.end())
		{
			Channel *channel = it->second;
			if (channel->isMember(client))
				continue;
			if (channel->getMode('k'))
			{
				if (pass.empty() || pass != channel->getPass())
				{
					sendReply(client->getFd(), ERR_BADCHANNELKEY(client->getNickname(), channelName));
					continue;
				}
			}
			if (channel->getMode('i') && !channel->isInvited(client))
			{
				sendReply(client->getFd(), ERR_INVITEONLYCHAN(client->getNickname(), channelName));
				continue;
			}
			if (channel->getMode('l') && channel->getMemberNum() >= channel->getUserLimit())
			{
				sendReply(client->getFd(), ERR_CHANNELISFULL(client->getNickname(), channelName));
				continue;
			}
			channel->addMember(client);
			channel->removeInvited(client);
			channel->broadcast(RPL_JOIN(client->getNickname(), client->getUsername(), channelName), NULL);
			if (channel->getTopic() == "No topic is set" || channel->getTopic().empty())
				sendReply(client->getFd(), RPL_NOTOPIC(client->getNickname(), channelName));
			else
				sendReply(client->getFd(), RPL_TOPIC(client->getNickname(), channelName, channel->getTopic()));
			sendReply(client->getFd(), RPL_NAMREPLY(client->getNickname(), channelName, channel->getNamesList()));
			sendReply(client->getFd(), RPL_ENDOFNAMES(client->getNickname(), channelName));
			std::cout << client->getNickname() << " : Joined the channel " << channelName << std::endl;
		}
		// DURUM B: Kanal yoksa yeni oluştur
		else
		{
			Channel *newChannel = new Channel(channelName, pass);
			this->channels[channelName] = newChannel;
			newChannel->addMember(client);
			newChannel->addOperator(client);
			sendReply(client->getFd(), RPL_JOIN(client->getNickname(), client->getUsername(), channelName));
			sendReply(client->getFd(), RPL_NOTOPIC(client->getNickname(), channelName));
			sendReply(client->getFd(), RPL_NAMREPLY(client->getNickname(), channelName, newChannel->getNamesList()));
			sendReply(client->getFd(), RPL_ENDOFNAMES(client->getNickname(), channelName));
			std::cout << client->getNickname() << " : Created a new channel : " << channelName << std::endl;
			newChannel->printmembers();
		}
	}
}

void Server::part(Client *client, std::vector<std::string>& params)
{
	if (!client->getIsRegistered())
	{
		sendReply(client->getFd(), ERR_NOTREGISTERED(client->getNickname()));
		return;
	}
	if (params.empty() || params[0].empty())
	{
		sendReply(client->getFd(), ERR_NEEDMOREPARAMS(client->getNickname(), "PART"));
		return;
	}
	std::vector<std::string> chanList = splitComma(params[0]);
	std::string reason = (params.size() > 1) ? params[1] : "";
	for (size_t idx = 0; idx < chanList.size(); ++idx)
	{
		std::string channelName = chanList[idx];
		std::map<std::string, Channel*>::iterator it = this->channels.find(channelName);
		if (it == this->channels.end())
		{
			sendReply(client->getFd(), ERR_NOSUCHCHANNEL(client->getNickname(), channelName));
			continue;
		}
		Channel *channel = it->second;
		if (!channel->isMember(client))
		{
			sendReply(client->getFd(), ERR_NOTONCHANNEL(client->getNickname(), channelName));
			continue;
		}
		channel->broadcast(RPL_PART(client->getNickname(), client->getUsername(), channelName, reason), NULL);
		channel->removeMember(client);
		channel->removeOperator(client);
		channel->removeInvited(client);
		if (channel->getMemberNum() == 0)
		{
			delete channel;
			this->channels.erase(it);
		}
	}
}

void Server::channelMsg(Client *client, std::vector<std::string>& params, bool isNotice)
{
	std::map<std::string, Channel*>::iterator it = this->channels.find(params[0]);
	if (it == this->channels.end())
	{
		if (!isNotice)
			sendReply(client->getFd(), ERR_NOSUCHCHANNEL(client->getNickname(), params[0]));
		return;
	}
	if (!it->second->isMember(client))
	{
		std::cout << client->getNickname() << " : is not member" << std::endl;
		if (!isNotice)
			sendReply(client->getFd(), ERR_CANNOTSENDTOCHAN(client->getNickname(), params[0]));
		return;
	}
	std::string cmdName = isNotice ? "NOTICE" : "PRIVMSG";
	std::string response = ":" + client->getNickname()
		+ "!" + client->getUsername()
		+ "@localhost " + cmdName + " "
		+ params[0]
		+ " :" + params[1]
		+ "\r\n";
	it->second->broadcast(response, client);
}

void Server::notice(Client *client, std::vector<std::string>& params)
{
	if (!client->getIsRegistered() || params.size() < 2)
		return;
	if (params[0][0] == '#')
		channelMsg(client, params, true);
	else
	{
		Client *Target = findUser(params[0]);
		if (!Target || Target == client)
			return;
		std::string response = ":" + client->getNickname()
			+ "!" + client->getUsername()
			+ "@localhost NOTICE "
			+ params[0]
			+ " :" + params[1]
			+ "\r\n";
		sendReply(Target->getFd(), response);
	}
}

void Server::kick(Client *client, std::vector<std::string>& params)
{
	if (!client->getIsRegistered())
	{
		sendReply(client->getFd(), ERR_NOTREGISTERED(client->getNickname()));
		return;
	}
	if (params.size() < 2)
	{
		sendReply(client->getFd(), ERR_NEEDMOREPARAMS(client->getNickname(), "KICK"));
		return;
	}
	std::map<std::string, Channel*>::iterator it = channels.find(params[0]);
	if (it == channels.end())
	{
		sendReply(client->getFd(), ERR_NOSUCHCHANNEL(client->getNickname(), params[0]));
		return;
	}
	Channel *channel = it->second;
	if (!channel->isMember(client))
	{
		sendReply(client->getFd(), ERR_NOTONCHANNEL(client->getNickname(), params[0]));
		return;
	}
	if (!channel->isOperator(client))
	{
		sendReply(client->getFd(), ERR_CHANOPRIVSNEEDED(client->getNickname(), params[0]));
		return;
	}
	Client *Target = findUser(params[1]);
	if (!Target)
	{
		sendReply(client->getFd(), ERR_NOSUCHNICK(client->getNickname(), params[1]));
		return;
	}
	if (!channel->isMember(Target))
	{
		std::cout << params[1] << " not member this channel" << std::endl;
		sendReply(client->getFd(), ERR_USERNOTINCHANNEL(client->getNickname(), params[1], params[0]));
		return;
	}
	std::string reason = (params.size() >= 3) ? params[2] : client->getNickname();
	std::string msg = RPL_KICK(client->getNickname(), client->getUsername(), channel->getName(), Target->getNickname(), reason);
	channel->broadcast(msg, NULL);
	channel->removeMember(Target);
	channel->removeOperator(Target);
	channel->removeInvited(Target);
	if (channel->getMemberNum() == 0)
	{
		delete channel;
		this->channels.erase(it);
	}
}

void Server::invite(Client *client, std::vector<std::string>& params)
{
	if (!client->getIsRegistered())
	{
		sendReply(client->getFd(), ERR_NOTREGISTERED(client->getNickname()));
		return;
	}
	if (params.size() < 2)
	{
		sendReply(client->getFd(), ERR_NEEDMOREPARAMS(client->getNickname(), "INVITE"));
		return;
	}
	Client *Target = findUser(params[0]);
	if (!Target)
	{
		std::cout << "User not found" << std::endl;
		sendReply(client->getFd(), ERR_NOSUCHNICK(client->getNickname(), params[0]));
		return;
	}
	std::map<std::string, Channel*>::iterator it = channels.find(params[1]);
	if (it == channels.end())
	{
		sendReply(client->getFd(), ERR_NOSUCHCHANNEL(client->getNickname(), params[1]));
		return;
	}
	Channel *channel = it->second;
	if (!channel->isMember(client))
	{
		sendReply(client->getFd(), ERR_NOTONCHANNEL(client->getNickname(), params[1]));
		return;
	}
	if (!channel->isOperator(client))
	{
		std::cout << "User is not operator or not a member this channel" << std::endl;
		sendReply(client->getFd(), ERR_CHANOPRIVSNEEDED(client->getNickname(), params[1]));
		return;
	}
	if (channel->isMember(Target))
	{
		sendReply(client->getFd(), ERR_USERONCHANNEL(client->getNickname(), Target->getNickname(), params[1]));
		return;
	}
	channel->addInvited(Target);
	sendReply(client->getFd(), RPL_INVITING(client->getNickname(), Target->getNickname(), channel->getName()));
	sendReply(Target->getFd(), RPL_INVITE_MSG(client->getNickname(), client->getUsername(), Target->getNickname(), channel->getName()));
}

void Server::topic(Client *client, std::vector<std::string>& params)
{
	if (!client->getIsRegistered())
	{
		sendReply(client->getFd(), ERR_NOTREGISTERED(client->getNickname()));
		return;
	}
	if (params.empty())
	{
		sendReply(client->getFd(), ERR_NEEDMOREPARAMS(client->getNickname(), "TOPIC"));
		return;
	}
	std::map<std::string, Channel*>::iterator it = channels.find(params[0]);
	if (it == channels.end())
	{
		sendReply(client->getFd(), ERR_NOSUCHCHANNEL(client->getNickname(), params[0]));
		return;
	}
	Channel *channel = it->second;
	if (!channel->isMember(client))
	{
		sendReply(client->getFd(), ERR_NOTONCHANNEL(client->getNickname(), params[0]));
		return;
	}
	if (params.size() == 1)
	{
		if (channel->getTopic() == "No topic is set" || channel->getTopic().empty())
			sendReply(client->getFd(), RPL_NOTOPIC(client->getNickname(), channel->getName()));
		else
			sendReply(client->getFd(), RPL_TOPIC(client->getNickname(), channel->getName(), channel->getTopic()));
	}
	else
	{
		if (channel->getMode('t') && !channel->isOperator(client))
		{
			sendReply(client->getFd(), ERR_CHANOPRIVSNEEDED(client->getNickname(), channel->getName()));
			return;
		}
		if (params[1].empty())
			channel->setTopic("No topic is set");
		else
			channel->setTopic(params[1]);
		std::string msg = RPL_TOPIC_MSG(client->getNickname(), client->getUsername(), channel->getName(), params[1]);
		channel->broadcast(msg, NULL);
	}
}