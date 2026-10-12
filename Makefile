CC = c++

# CFLAGS = -Wall -Werror -Wextra -std=c++98
CFLAGS =  -std=c++98

SRC = main.cpp cgi.cpp

OBJ = $(SRC:.cpp=.o)

HEAD = main.hpp

NAME = sr

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(NAME) && echo "" && ./sr

%.o: %.cpp $(HEAD)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ)

fclean: clean
	rm -rf $(NAME)

re: fclean all

.PHONY: all clean fclean re

