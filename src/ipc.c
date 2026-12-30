#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <sys/sem.h>

#include "../include/ipc.h"


union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};


int creerFileMessages(void)
{
    int idFile = msgget(CLE_IPC, IPC_CREAT | DROITS_IPC);
    if (idFile == -1) {
        perror("[IPC] msgget");
    }
    return idFile;
}


int creerMemoirePartagee(int nbComptes)
{
    if (nbComptes <= 0 || nbComptes > MAX_COMPTES) {
        fprintf(stderr, "[IPC] nombre de comptes invalide : %d\n", nbComptes);
        return -1;
    }

    int idMemoire = shmget(CLE_IPC, nbComptes * sizeof(Compte_t), IPC_CREAT | DROITS_IPC);
    if (idMemoire == -1) {
        perror("[IPC] shmget");
    }
    return idMemoire;
}


int creerSemaphores(int nbComptes)
{
    if (nbComptes <= 0 || nbComptes > MAX_COMPTES) {
        fprintf(stderr, "[IPC] nombre de sémaphores invalide : %d\n", nbComptes);
        return -1;
    }

    int idSemaphores = semget(CLE_IPC, nbComptes, IPC_CREAT | DROITS_IPC);
    if (idSemaphores == -1) {
        perror("[IPC] semget");
        return -1;
    }

    union semun arg;
    arg.val = 1;
    for (int i = 0; i < nbComptes; i++) {
        if (semctl(idSemaphores, i, SETVAL, arg) == -1) {
            perror("[IPC] semctl SETVAL");
            semctl(idSemaphores, 0, IPC_RMID);
            return -1;
        }
    }
    return idSemaphores;
}


Compte_t *attacherMemoire(int idMemoire)
{
    void *adresse = shmat(idMemoire, NULL, 0);
    if (adresse == (void *)-1) {           /* shmat renvoie (void*)-1 en cas d'échec, pas NULL */
        perror("[IPC] shmat");
        return NULL;
    }
    return (Compte_t *)adresse;
}


int detacherMemoire(Compte_t *comptes)
{
    if (comptes == NULL) {
        return -1;
    }
    if (shmdt(comptes) == -1) {
        perror("[IPC] shmdt");
        return -1;
    }
    return 0;
}


static int operationSemaphore(int idSemaphores, int indice, short valeur)
{
    struct sembuf op;
    op.sem_num = (unsigned short)indice;
    op.sem_op  = valeur;
    op.sem_flg = 0; 

    while (semop(idSemaphores, &op, 1) == -1) {
        if (errno != EINTR) {
            perror("[IPC] semop");
            return -1;
        }
    }
    return 0;
}

int P(int idSemaphores, int indice)
{
    return operationSemaphore(idSemaphores, indice, -1);
}


int V(int idSemaphores, int indice)
{
    return operationSemaphore(idSemaphores, indice, +1);
}

int supprimerFileMessages(IPC_t *ipc)
{
    if (ipc == NULL || ipc->idFile == -1) {
        return -1;
    }
    if (msgctl(ipc->idFile, IPC_RMID, NULL) == -1) {
        perror("[IPC] msgctl IPC_RMID");
        return -1;
    }
    ipc->idFile = -1;
    return 0;
}


int nettoyerIPC(IPC_t *ipc)
{
    if (ipc == NULL) {
        return -1;
    }
    int resultat = 0;

    if (ipc->idFile != -1 && supprimerFileMessages(ipc) == -1) {
        resultat = -1;
    }

    if (ipc->idMemoire != -1) {
        if (shmctl(ipc->idMemoire, IPC_RMID, NULL) == -1) {
            perror("[IPC] shmctl IPC_RMID");
            resultat = -1;
        } else {
            ipc->idMemoire = -1;
        }
    }

    if (ipc->idSemaphores != -1) {
        if (semctl(ipc->idSemaphores, 0, IPC_RMID) == -1) {
            perror("[IPC] semctl IPC_RMID");
            resultat = -1;
        } else {
            ipc->idSemaphores = -1;
        }
    }
    return resultat;
}