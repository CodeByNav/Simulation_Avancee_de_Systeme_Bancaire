/*
 * test_simulation.c
 * -----------------
 * Simulation complète, comme le fera le main final :
 *   [partie Navjit, provisoire ici] création des IPC, des clients et des comptes
 *   [partie processus.c]            fork banque + clients, attente, signaux, arrêt
 *   [partie Navjit, provisoire ici] affichage des soldes et nettoyage des IPC
 *
 * Utilisation :
 *   ./tests/test_simulation fixe
 *   ./tests/test_simulation aleatoire <nbClients> <nbOperations>
 * Ctrl+C pendant l'exécution : arrêt propre, IPC supprimés.
 *
 * Compilation :
 *   gcc -Wall -Wextra -Iinclude -pthread tests/test_simulation.c src/processus.c \
 *       src/banque.c src/operations.c src/comptes.c src/ipc.c src/client.c -o tests/test_simulation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/ipc.h"
#include "../include/comptes.h"
#include "../include/client.h"
#include "../include/processus.h"

int main(int argc, char *argv[])
{
    ModeClient_t mode = MODE_SCENARIO;
    int nbClients = 2, nbOperations = 0;

    if (argc == 4 && strcmp(argv[1], "aleatoire") == 0) {
        mode = MODE_ALEATOIRE;
        nbClients = atoi(argv[2]);
        nbOperations = atoi(argv[3]);
        if (nbClients < 1 || nbClients > MAX_CLIENTS || nbOperations < 1) {
            fprintf(stderr, "paramètres invalides\n");
            return EXIT_FAILURE;
        }
    } else if (!(argc == 1 || (argc == 2 && strcmp(argv[1], "fixe") == 0))) {
        fprintf(stderr, "Utilisation : %s fixe | aleatoire nbClients nbOperations\n", argv[0]);
        return EXIT_FAILURE;
    }

    /* Signaux en premier : un Ctrl+C pendant l'initialisation est aussi géré */
    installerSignaux();

    /* ---------- [Navjit] clients et comptes : 2 comptes par client ---------- */
    Client_t clients[MAX_CLIENTS];
    int proprietaires[MAX_COMPTES];
    int nbComptes = 2 * nbClients;
    if (nbComptes > MAX_COMPTES) {
        fprintf(stderr, "trop de comptes\n");
        return EXIT_FAILURE;
    }
    for (int i = 0; i < nbClients; i++) {
        char prenom[TAILLE_NOM];
        snprintf(prenom, sizeof(prenom), "%d", i + 1);
        clients[i] = creerClient(i + 1, "Client", prenom);
        proprietaires[2 * i] = i + 1;
        proprietaires[2 * i + 1] = i + 1;
    }

    /* ---------- [Navjit] création des IPC et des comptes ---------- */
    IPC_t ipc = { -1, -1, -1 };
    ipc.idFile       = creerFileMessages();
    ipc.idMemoire    = creerMemoirePartagee(nbComptes);
    ipc.idSemaphores = creerSemaphores(nbComptes);
    Compte_t *comptes = (ipc.idMemoire != -1) ? attacherMemoire(ipc.idMemoire) : NULL;
    if (ipc.idFile == -1 || ipc.idSemaphores == -1 || comptes == NULL) {
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }
    initialiserComptes(comptes, nbComptes, proprietaires);
    long long totalInitial = soldeTotal(comptes, nbComptes);

    printf("===== SIMULATION : mode %s, %d clients =====\n",
           mode == MODE_SCENARIO ? "FIXE" : "ALEATOIRE", nbClients);
    afficherComptes(comptes, nbComptes);

    /* ---------- [processus.c] lancement, attente, arrêt ---------- */
    int resultat = -1;
    pid_t pids[MAX_CLIENTS];
    pid_t pidBanque = lancerProcessusBanque(ipc, comptes, nbComptes);
    if (pidBanque != -1) {
        int nbLances = lancerProcessusClients(clients, nbClients, ipc.idFile, comptes, nbComptes,
                                              mode, nbOperations, pids);
        resultat = attendreFinSimulation(pidBanque, pids, nbLances);
    }

    /* ---------- [Navjit] affichage final et nettoyage ---------- */
    printf("\n===== ETAT FINAL DES COMPTES =====\n");
    afficherComptes(comptes, nbComptes);
    printf("Total initial : %.2f EUR\n", totalInitial / 100.0);
    if (arretDemande()) {
        printf("Simulation interrompue par Ctrl+C\n");
    }

    detacherMemoire(comptes);
    if (nettoyerIPC(&ipc) == 0) {
        printf("IPC supprimés\n");
    }
    return resultat == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}