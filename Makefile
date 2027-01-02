CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude -pthread

SHELL = /bin/bash
# Pour recup le code d'erreur du programme même avec tee.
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

# lancer la simulation et conserver une trace
run historique: $(EXEC)
	./$(EXEC) 2>&1 | tee historique.txt

# lancer les tests clients et conserver les résultats
test: $(EXEC_TEST)
	./$(EXEC_TEST) 2>&1 | tee historique_tests.txt

# tests de la partie banque (chaque test crée et supprime ses propres IPC)
TESTS_BANQUE = tests/test_ipc tests/test_comptes tests/test_operations tests/test_banque

tests/test_ipc: tests/test_ipc.c src/ipc.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) tests/test_ipc.c src/ipc.c -o $@

tests/test_comptes: tests/test_comptes.c src/comptes.c src/ipc.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) tests/test_comptes.c src/comptes.c src/ipc.c -o $@

tests/test_operations: tests/test_operations.c src/operations.c src/comptes.c src/ipc.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) tests/test_operations.c src/operations.c src/comptes.c src/ipc.c -o $@

# BANQUE_VERBEUX=0 : la banque n'affiche pas une ligne par demande (6 000 demandes)
tests/test_banque: tests/test_banque.c src/banque.c src/operations.c src/comptes.c src/ipc.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) -DBANQUE_VERBEUX=0 tests/test_banque.c src/banque.c src/operations.c src/comptes.c src/ipc.c -o $@

# pr executer les tests de la partie banque, l'un après l'autre
tests_banque: $(TESTS_BANQUE)
	./tests/test_ipc
	./tests/test_comptes
	./tests/test_operations
	./tests/test_banque

clean:
	rm -f $(OBJ) $(OBJ_TEST) $(EXEC) $(EXEC_TEST) $(TESTS_BANQUE) tests/test_simulation

.PHONY: all run clean historique test tests_banque