NAME = number_lists
CC = cc
CFLAGS = -Wall -Wextra -Werror -pthread -I $(INC_DIR)

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj

SRCS = $(SRC_DIR)/main.c \
		$(SRC_DIR)/parsing.c \
		$(SRC_DIR)/list.c \
		$(SRC_DIR)/threads.c \
		$(SRC_DIR)/data.c
HEADERS = $(INC_DIR)/data.h \
		$(INC_DIR)/list.h \
		$(INC_DIR)/threads.h \
		$(INC_DIR)/parsing.h
OBJS = $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

# objects are rebuilt if any header changes
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS)
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re