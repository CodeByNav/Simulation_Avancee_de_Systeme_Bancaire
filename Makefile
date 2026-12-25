CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude -pthread

EXEC = banque

SRC = src/main.c \
      src/ipc.c \
      src/comptes.c \
      src/operations.c \
      src/banque.c \
      src/client.c
OBJ = $(SRC:.c=.o)

all: $(EXEC)

historique: $(EXEC)
	./$(EXEC) | tee historique.txt

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(EXEC)

src/%.o: src/%.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(EXEC)
	./$(EXEC) | tee historique.txt

clean:
	rm -f $(OBJ) $(EXEC)

.PHONY: all run clean historique