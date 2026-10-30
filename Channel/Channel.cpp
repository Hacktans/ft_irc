#include "Channel.hpp"

Channel::Channel(const std::string& name, const std::string &pass)
{
	this->name = name;
	this->password = pass;
	this->topic = "No topic is set";
	this->userLimit = INT_MAX;
	this->modes['i'] = false;
	this->modes['t'] = false;
	if (pass == "")
		this->modes['k'] = false;
	else
		this->modes['k'] = true;
	this->modes['o'] = false;
	this->modes['l'] = false;
}

Channel::Channel(const Channel& src)
{
	*this = src;
}

Channel& Channel::operator=(const Channel& src)
{
	if (this != &src)
	{
		this->name = src.name;
		this->topic = src.topic;
		this->password = src.password;
		this->members = src.members;
		this->operators = src.operators;
		this->invited = src.invited;
		this->userLimit = src.userLimit;
		this->modes = src.modes;
	}
	return (*this);
}

Channel::~Channel()
{
}

std::string Channel::getPass() const
{
	return (this->password);
}

void Channel::addMember(Client* client)
{
	if (!client)
		return;
	if (!isMember(client))
		members.push_back(client);
}

void Channel::addOperator(Client* client)
{
	if (!client)
		return;
	if (!isOperator(client))
		operators.push_back(client);
}

void Channel::printmembers() const
{
	for (std::vector<Client*>::const_iterator it = this->members.begin(); it != this->members.end(); ++it)
	{
		std::cout << (*it)->getUsername() << std::endl;
	}
}

bool Channel::isMember(Client* client) const
{
	if (!client)
		return (false);
	for (std::vector<Client*>::const_iterator it = this->members.begin(); it != this->members.end(); ++it)
	{
		if (*it == client || (*it)->getNickname() == client->getNickname())
			return (true);
	}
	return (false);
}

void Channel::broadcast(const std::string& message, Client* sender)
{
	for (std::vector<Client *>::iterator it = members.begin(); it != members.end(); ++it)
	{
		if (!sender || sender != *it)
			(*it)->addToOutputBuffer(message);
	}
}

void Channel::removeMember(Client *client)
{
	if (!client)
		return;
	std::vector<Client*>::iterator it = std::find(members.begin(), members.end(), client);
	if (it != members.end())
		members.erase(it);
}

bool Channel::isOperator(Client* client) const
{
	if (!client)
		return (false);
	std::vector<Client*>::const_iterator it = std::find(operators.begin(), operators.end(), client);
	if (it != operators.end())
		return (true);
	return (false);
}

std::string Channel::getName() const
{
	return (this->name);
}

void Channel::removeOperator(Client* client)
{
	if (!client)
		return;
	std::vector<Client*>::iterator it = std::find(operators.begin(), operators.end(), client);
	if (it != operators.end())
		operators.erase(it);
}

void Channel::addInvited(Client *client)
{
	if (!client)
		return;
	if (std::find(invited.begin(), invited.end(), client) == invited.end())
		invited.push_back(client);
}

void Channel::removeInvited(Client *client)
{
	if (!client)
		return;
	std::vector<Client*>::iterator it = std::find(invited.begin(), invited.end(), client);
	if (it != invited.end())
		invited.erase(it);
}

std::string Channel::getTopic() const
{
	return (this->topic);
}

void Channel::setTopic(const std::string& topic)
{
	this->topic = topic;
}

void Channel::setMode(char mode, bool value)
{
	switch (mode)
	{
	case 'i':
	case 'k':
	case 'l':
	case 't':
	case 'o':
		modes[mode] = value;
		break;
	default:
		break;
	}
}

bool Channel::getMode(char mode) const
{
	std::map<char, bool>::const_iterator it = modes.find(mode);
	if (it != modes.end())
		return (it->second);
	return (false);
}

void Channel::setPass(std::string pass)
{
	this->password = pass;
}

void Channel::setUserLimit(unsigned int l)
{
	this->userLimit = l;
}

unsigned int Channel::getUserLimit() const
{
	return (this->userLimit);
}

unsigned int Channel::getMemberNum() const
{
	return (static_cast<unsigned int>(members.size()));
}

bool Channel::isInvited(Client *client) const
{
	if (!client)
		return (false);
	if (getMode('i') == false)
		return (true);
	std::vector<Client *>::const_iterator it = std::find(invited.begin(), invited.end(), client);
	return (it != invited.end());
}

std::string Channel::getNamesList() const
{
	std::string list;
	for (std::vector<Client*>::const_iterator it = members.begin(); it != members.end(); ++it)
	{
		if (!list.empty())
			list += " ";
		if (isOperator(*it))
			list += "@";
		list += (*it)->getNickname();
	}
	return (list);
}

void Channel::sendChannelInfo(Client *client)
{
	if (!client)
		return;
	std::string modeFlags = "+";
	std::string modeParams = "";

	if (modes['i'])
		modeFlags += "i";
	if (modes['t'])
		modeFlags += "t";
	if (modes['k'])
	{
		modeFlags += "k";
		modeParams += " " + this->password;
	}
	if (modes['l'])
	{
		modeFlags += "l";
		std::ostringstream oss;
		oss << this->userLimit;
		modeParams += " " + oss.str();
	}
	std::string msg = ":localhost 324 " + client->getNickname() + " " + this->getName() + " " + modeFlags + modeParams + "\r\n";
	client->addToOutputBuffer(msg);
}
