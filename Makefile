CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude -pthread

SHELL = /bin/bash
.SHELLFLAGS = -o pipefail -c

EXEC = banque
EXEC_TEST = test_client

SRC = src/main.c \
      src/ipc.c \
      src/comptes.c \
      src/operations.c \
      src/banque.c \
	  src/client.c \
      src/processus.c

OBJ = $(SRC:.c=.o)

#fichiers des tests clients
SRC_TEST = tests/test_client.c \
           src/client.c \
           src/comptes.c

OBJ_TEST = $(SRC_TEST:.c=.o)

all: $(EXEC)

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(EXEC)


src/%.o: src/%.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) -c $< -o $@

tests/%.o: tests/%.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) -c $< -o $@

$(EXEC_TEST): $(OBJ_TEST)
	$(CC) $(CFLAGS) $(OBJ_TEST) -o $(EXEC_TEST)

# executer la simulation
run historique: $(EXEC)
	./$(EXEC) 2>&1 | tee historique.txt

# pr executer des tests clients
test: $(EXEC_TEST)
	./$(EXEC_TEST) 2>&1 | tee historique_tests.txt

clean:
	rm -f $(OBJ) $(OBJ_TEST) $(EXEC) $(EXEC_TEST)

.PHONY: all run clean historique test