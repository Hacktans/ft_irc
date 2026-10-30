NAME = ircserv

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98

SRC = main.cpp \
      Client/Client.cpp \
      Channel/Channel.cpp \
      Server/Server.cpp \
      Parse/Parse.cpp \
      Commands/Commands.cpp \
      Commands/CommandUtilies.cpp \
      Commands/UserCommands.cpp \
      Commands/ChannelCommands.cpp \
      Commands/ChannelModes.cpp

HEADERS = Client/Client.hpp \
          Channel/Channel.hpp \
          Server/Server.hpp \
          Server/NumericReply.hpp \
          Parse/Parse.hpp

OBJ = $(SRC:.cpp=.o)

INCLUDES = -I. -IClient -IChannel -IServer -IParse

all: $(NAME)

$(NAME): $(OBJ)
	$(CXX) $(CXXFLAGS) $(OBJ) -o $(NAME)

%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
