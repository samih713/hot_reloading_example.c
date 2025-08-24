NAME:= libhotreload.a

CC:= gcc
CFLAGS:= -Wall -Werror -Wextra

SRCS:= monitor_file_changes.c recompile.c
OBJS:= $(SRCS:.c=.o)


all: $(NAME)

debug: CFLAGS += -DDEBUG
debug: all

$(NAME): $(OBJS)
	ar -rcs $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJS)

fclean: clean
	rm -rf $(NAME)

re: fclean all
