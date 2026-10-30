#include "Parse.hpp"

Parse::Parse() {}

Parse::~Parse() {}

Parse::Parse(const Parse& other)
{
    (void)other;
}

Parse& Parse::operator=(const Parse& other)
{
    (void)other;
    return *this;
}

bool Parse::isValidPort(char **av)
{
    if (!av || !av[1] || av[1][0] == '\0')
        return false;

    std::string str(av[1]);
    if (str.size() > 5)
        return false;

    for (size_t i = 0; i < str.size(); i++)
    {
        if (!std::isdigit(static_cast<unsigned char>(str[i])))
            return false;
    }

    long port = std::strtol(str.c_str(), NULL, 10);
    if (port < 1024 || port > 65535)
        return false;

    return true;
}
