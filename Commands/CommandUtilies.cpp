#include "../Server/Server.hpp"

std::vector<std::string> Server::splitComma(const std::string& s)
{
	std::vector<std::string> result;
	std::stringstream ss(s);
	std::string item;
	while (std::getline(ss, item, ','))
		result.push_back(item);
	return result;
}

bool Server::isValidNickname(const std::string& nick) const
{
    if (nick.empty() || nick.size() > 30)
        return false;
    if (nick[0] == '#' || nick[0] == ':' || nick[0] == '&' || std::isdigit(static_cast<unsigned char>(nick[0])))
        return false;
    for (size_t i = 0; i < nick.size(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(nick[i]);
        if (std::isspace(c) || c == ',' || c == '*' || c == '?' || c == '!' || c == '@' || c == '.')
            return false;
    }
    return true;
}

Client* Server::findUser(std::string& nick)
{
	for (std::map<int, Client *>::iterator it = clients.begin(); it != clients.end(); ++it)
	{
		if (it->second->getNickname() == nick)
			return (it->second);
	}
	return (NULL);
}