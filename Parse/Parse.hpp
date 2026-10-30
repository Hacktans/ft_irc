#ifndef PARSE_HPP
#define PARSE_HPP

#include <iostream>
#include <string>
#include <cstdlib>
#include <cctype>

class Parse
{
private:
    Parse();
    ~Parse();
    Parse(const Parse& other);
    Parse& operator=(const Parse& other);
public:
    static bool isValidPort(char **av);
};

#endif
