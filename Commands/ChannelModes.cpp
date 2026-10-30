#include "../Server/Server.hpp"

void Server::inviteMode(Channel *channel, bool add)
{
	channel->setMode('i', add);
}

void Server::passMode(Channel *channel, std::string& params, bool add)
{
	if (add == true)
	{
		channel->setMode('k', true);
		channel->setPass(params);
	}
	else
	{
		channel->setMode('k', false);
		channel->setPass("");
	}
}

void Server::userLimitMode(Channel *channel, std::string& params, bool add)
{
	if (add == true)
	{
		long l = std::strtol(params.c_str(), NULL, 10);
		if (l <= 0)
			return;
		channel->setMode('l', true);
		channel->setUserLimit(static_cast<unsigned int>(l));
	}
	else
	{
		channel->setMode('l', false);
		channel->setUserLimit(INT_MAX);
	}
}

void Server::topicMode(Channel *channel, bool add)
{
	channel->setMode('t', add);
}

void Server::operatorMode(Channel *channel, std::string& param, bool add)
{
	Client *target = findUser(param);
	if (!target || !channel->isMember(target))
	{
		std::cout << "Eleman member değil" << std::endl;
		return;
	}
	if (add == true)
		channel->addOperator(target);
	else
		channel->removeOperator(target);
}

void Server::mode(Client *client, std::vector<std::string>& params)
{
	if (!client->getIsRegistered())
	{
		sendReply(client->getFd(), ERR_NOTREGISTERED(client->getNickname()));
		return;
	}
	if (params.empty() || params[0].empty())
	{
		sendReply(client->getFd(), ERR_NEEDMOREPARAMS(client->getNickname(), "MODE"));
		return;
	}
	if (params[0][0] != '#')
	{
		sendReply(client->getFd(), ERR_NOSUCHCHANNEL(client->getNickname(), params[0]));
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
		channel->sendChannelInfo(client);
		return;
	}
	if (!channel->isOperator(client))
	{
		sendReply(client->getFd(), ERR_CHANOPRIVSNEEDED(client->getNickname(), params[0]));
		return;
	}
	bool add = true;
	size_t idx = 1;
	std::string appliedModes;
	std::string appliedParams;
	char lastSign = '\0';
	while (idx < params.size())
	{
		std::string modeStr = params[idx++];
		if (modeStr.empty() || (idx > 2 && modeStr[0] != '+' && modeStr[0] != '-'))
			break;
		size_t ac = idx;
		for (size_t i = 0; i < modeStr.size(); i++)
		{
			char c = modeStr[i];
			if (c == '+')
			{
				add = true;
				continue;
			}
			else if (c == '-')
			{
				add = false;
				continue;
			}
			char currentSign = add ? '+' : '-';
			switch (c)
			{
			case 'i':
				inviteMode(channel, add);
				if (lastSign != currentSign)
				{
					appliedModes += currentSign;
					lastSign = currentSign;
				}
				appliedModes += 'i';
				break;
			case 'k':
			{
				std::string param;
				if (add)
				{
					if (ac >= params.size() || params[ac].empty())
					{
						sendReply(client->getFd(), ERR_NEEDMOREPARAMS(client->getNickname(), "MODE"));
						continue;
					}
					param = params[ac++];
					passMode(channel, param, true);
					if (lastSign != currentSign)
					{
						appliedModes += currentSign;
						lastSign = currentSign;
					}
					appliedModes += 'k';
					appliedParams += " " + param;
				}
				else
				{
					passMode(channel, param, false);
					if (lastSign != currentSign)
					{
						appliedModes += currentSign;
						lastSign = currentSign;
					}
					appliedModes += 'k';
				}
				break;
			}
			case 'l':
			{
				std::string param;
				if (add)
				{
					if (ac >= params.size() || params[ac].empty())
					{
						sendReply(client->getFd(), ERR_NEEDMOREPARAMS(client->getNickname(), "MODE"));
						continue;
					}
					param = params[ac++];
					long l = std::strtol(param.c_str(), NULL, 10);
					if (l <= 0)
						continue;
					userLimitMode(channel, param, true);
					if (lastSign != currentSign)
					{
						appliedModes += currentSign;
						lastSign = currentSign;
					}
					appliedModes += 'l';
					std::ostringstream oss;
					oss << l;
					appliedParams += " " + oss.str();
				}
				else
				{
					userLimitMode(channel, param, false);
					if (lastSign != currentSign)
					{
						appliedModes += currentSign;
						lastSign = currentSign;
					}
					appliedModes += 'l';
				}
				break;
			}
			case 't':
				topicMode(channel, add);
				if (lastSign != currentSign)
				{
					appliedModes += currentSign;
					lastSign = currentSign;
				}
				appliedModes += 't';
				break;
			case 'o':
			{
				if (ac >= params.size() || params[ac].empty())
				{
					sendReply(client->getFd(), ERR_NEEDMOREPARAMS(client->getNickname(), "MODE"));
					continue;
				}
				std::string param = params[ac++];
				Client *target = findUser(param);
				if (!target)
				{
					sendReply(client->getFd(), ERR_NOSUCHNICK(client->getNickname(), param));
					continue;
				}
				if (!channel->isMember(target))
				{
					sendReply(client->getFd(), ERR_USERNOTINCHANNEL(client->getNickname(), param, channel->getName()));
					continue;
				}
				operatorMode(channel, param, add);
				if (lastSign != currentSign)
				{
					appliedModes += currentSign;
					lastSign = currentSign;
				}
				appliedModes += 'o';
				appliedParams += " " + param;
				break;
			}
			default:
				std::cout << "Wrong mode format" << std::endl;
				sendReply(client->getFd(), ERR_UNKNOWNMODE(client->getNickname(), std::string(1, c)));
				break;
			}
		}
		idx = ac;
	}
	if (!appliedModes.empty())
	{
		std::string modeNotification = RPL_MODE_MSG(client->getNickname(), client->getUsername(), channel->getName(), appliedModes + appliedParams);
		channel->broadcast(modeNotification, NULL);
	}
}