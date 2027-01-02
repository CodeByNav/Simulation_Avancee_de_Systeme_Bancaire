#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#include "../include/ipc.h"

#define NB_COMPTES_TEST 3
#define NB_FILS 3
#define NB_DEPOTS 10000

static void deposerEnBoucle(Compte_t *comptes, int idSemaphores)
{
    for (int i = 0; i < NB_DEPOTS; i++) {
        P(idSemaphores, 0);
        comptes[0].solde += 1;            
        V(idSemaphores, 0);                   
    }
}

int main(void)
{
    IPC_t ipc;

    ipc.idFile       = creerFileMessages();
    ipc.idMemoire    = creerMemoirePartagee(NB_COMPTES_TEST);
    ipc.idSemaphores = creerSemaphores(NB_COMPTES_TEST);
    if (ipc.idFile == -1 || ipc.idMemoire == -1 || ipc.idSemaphores == -1) {
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }
    printf("IPC créés : file=%d memoire=%d semaphores=%d\n",
           ipc.idFile, ipc.idMemoire, ipc.idSemaphores);

    Compte_t *comptes = attacherMemoire(ipc.idMemoire);
    if (comptes == NULL) {
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }
    for (int i = 0; i < NB_COMPTES_TEST; i++) {
        comptes[i].idCompte = i + 1;
        comptes[i].idClient = 1;
        comptes[i].solde = 0;
    }

     fflush(stdout);
    for (int f = 0; f < NB_FILS; f++) {
        pid_t pid = fork();
        if (pid == 0) {       
            deposerEnBoucle(comptes, ipc.idSemaphores);
            detacherMemoire(comptes);
            exit(EXIT_SUCCESS);
        } else if (pid == -1) {
            perror("fork");
        }
    }
    deposerEnBoucle(comptes, ipc.idSemaphores);
    while (wait(NULL) > 0) { }               

    long long attendu = (long long)(NB_FILS + 1) * NB_DEPOTS;
    printf("Solde final : %lld (attendu : %lld) -> %s\n",
           comptes[0].solde, attendu, comptes[0].solde == attendu ? "OK" : "ERREUR");
    int ok = (comptes[0].solde == attendu);

    detacherMemoire(comptes);
    if (nettoyerIPC(&ipc) == 0) {
        printf("IPC supprimés\n");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}