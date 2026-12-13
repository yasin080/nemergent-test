NAME = number_lists
CC = cc
CFLAGS = -std=c11 -O2 -g -pthread -Wall -Wextra -Wpedantic -Wshadow -Wconversion \
         -Wsign-conversion -Wformat=2 -Wstrict-prototypes -Wmissing-prototypes \
         -Werror $(EXTRA_FLAGS)
CPPFLAGS = -I $(INC_DIR) -D_POSIX_C_SOURCE=200809L
LDFLAGS = -pthread $(EXTRA_FLAGS)

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj
TEST_DIR = tests

SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/parsing.c \
       $(SRC_DIR)/list.c \
       $(SRC_DIR)/threads.c \
       $(SRC_DIR)/data.c \
       $(SRC_DIR)/random.c
HEADERS = $(INC_DIR)/data.h \
          $(INC_DIR)/list.h \
          $(INC_DIR)/parsing.h \
          $(INC_DIR)/threads.h \
          $(INC_DIR)/random.h
OBJS = $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

TEST_SRCS = $(TEST_DIR)/unit/test_main.c \
            $(TEST_DIR)/unit/test_parsing.c \
            $(TEST_DIR)/unit/test_random.c \
            $(TEST_DIR)/unit/test_list.c \
            $(TEST_DIR)/unit/test_threads.c
TEST_OBJS = $(TEST_SRCS:$(TEST_DIR)/%.c=$(OBJ_DIR)/tests/%.o)
UNIT_TESTS = $(OBJ_DIR)/unit_tests

VALGRIND = valgrind --quiet --error-exitcode=99

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $(NAME)

# objects are rebuilt if any header changes
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS)
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/tests/%.o: $(TEST_DIR)/%.c $(HEADERS) $(TEST_DIR)/unit/check.h
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# the unit tests use every object except main.o
$(UNIT_TESTS): $(filter-out $(OBJ_DIR)/main.o, $(OBJS)) $(TEST_OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

test: unit integration

unit: $(UNIT_TESTS)
	./$(UNIT_TESTS)

integration: $(NAME)
	./$(TEST_DIR)/integration.sh ./$(NAME)

# leaks, on a normal run and when exiting because of an error
memcheck: $(NAME)
	$(VALGRIND) --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all \
		./$(NAME) 8 10000 > /dev/null
	$(VALGRIND) --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all \
		./$(NAME) abc 5 2> /dev/null; test $$? -eq 1

# data races
helgrind: $(NAME)
	$(VALGRIND) --tool=helgrind ./$(NAME) 8 10000 > /dev/null

# all the tests again, built with the sanitizers
asan:
	$(MAKE) --no-print-directory OBJ_DIR=$(OBJ_DIR)/asan NAME=$(OBJ_DIR)/asan/$(NAME) \
		EXTRA_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" test

tsan:
	$(MAKE) --no-print-directory OBJ_DIR=$(OBJ_DIR)/tsan NAME=$(OBJ_DIR)/tsan/$(NAME) \
		EXTRA_FLAGS="-fsanitize=thread" test

check: test memcheck helgrind asan tsan

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all test unit integration memcheck helgrind asan tsan check clean fclean re
