/*
 * ipc.c
 * -----
 * Gestion des ressources IPC System V utilisées par la simulation bancaire :
 *   - une file de messages   : requêtes des clients -> banque, réponses banque -> clients
 *   - une mémoire partagée   : le tableau des comptes (Compte_t), visible par tous les processus
 *   - un ensemble de sémaphores : un sémaphore par compte (verrou d'accès exclusif)
 *
 * Les ressources sont créées par le main avec IPC_PRIVATE AVANT les fork() :
 * les processus fils (banque, clients) héritent des identifiants.
 *
 * Règle commune : le sémaphore n° i protège le compte rangé à la case i du tableau.
 */

#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <sys/sem.h>

#include "../include/ipc.h"

/*
 * Sous Linux, l'union semun (4e argument de semctl) n'est pas définie
 * par <sys/sem.h> : c'est au programme de la déclarer (cf. man semctl).
 */
union semun {
    int val;                 /* valeur pour SETVAL            */
    struct semid_ds *buf;    /* tampon pour IPC_STAT, IPC_SET */
    unsigned short *array;   /* tableau pour GETALL, SETALL   */
};

/* ------------------------------------------------------------------ */
/*                    CRÉATION DES RESSOURCES IPC                      */
/* ------------------------------------------------------------------ */

/*
 * Crée la file de messages.
 * Retourne son identifiant, ou -1 en cas d'erreur.
 */
int creerFileMessages(void)
{
    int idFile = msgget(CLE_IPC, IPC_CREAT | DROITS_IPC);
    if (idFile == -1) {
        perror("[IPC] msgget");
    }
    return idFile;
}

/*
 * Crée un segment de mémoire partagée assez grand pour contenir
 * nbComptes structures Compte_t.
 * Retourne son identifiant, ou -1 en cas d'erreur.
 */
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

/*
 * Crée un ensemble de nbComptes sémaphores (un par compte)
 * et initialise chacun à 1 : 1 = compte libre, 0 = compte verrouillé.
 * Retourne l'identifiant de l'ensemble, ou -1 en cas d'erreur.
 */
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

    /* Initialisation de chaque sémaphore à 1 (verrou libre) */
    union semun arg;
    arg.val = 1;
    for (int i = 0; i < nbComptes; i++) {
        if (semctl(idSemaphores, i, SETVAL, arg) == -1) {
            perror("[IPC] semctl SETVAL");
            semctl(idSemaphores, 0, IPC_RMID);   /* on ne laisse pas un ensemble à moitié prêt */
            return -1;
        }
    }
    return idSemaphores;
}

/* ------------------------------------------------------------------ */
/*                    GESTION DE LA MÉMOIRE PARTAGÉE                   */
/* ------------------------------------------------------------------ */

/*
 * Attache le segment de mémoire partagée à l'espace d'adressage
 * du processus appelant.
 * Retourne un pointeur vers le tableau des comptes, ou NULL en cas d'erreur.
 */
Compte_t *attacherMemoire(int idMemoire)
{
    void *adresse = shmat(idMemoire, NULL, 0);
    if (adresse == (void *)-1) {           /* shmat renvoie (void*)-1 en cas d'échec, pas NULL */
        perror("[IPC] shmat");
        return NULL;
    }
    return (Compte_t *)adresse;
}

/*
 * Détache le segment de mémoire partagée du processus appelant.
 * (Le segment continue d'exister : il n'est supprimé que par nettoyerIPC.)
 * Retourne 0 si succès, -1 sinon.
 */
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

/* ------------------------------------------------------------------ */
/*                    MANIPULATION DES SÉMAPHORES                      */
/* ------------------------------------------------------------------ */

/*
 * Opération commune à P et V : ajoute "valeur" (-1 ou +1) au sémaphore n° indice.
 * Si l'appel est interrompu par un signal (errno == EINTR, par exemple
 * SIGCHLD reçu pendant l'attente), on recommence au lieu d'échouer.
 */
static int operationSemaphore(int idSemaphores, int indice, short valeur)
{
    struct sembuf op;
    op.sem_num = (unsigned short)indice;  /* quel sémaphore de l'ensemble       */
    op.sem_op  = valeur;                  /* -1 = prendre, +1 = rendre          */
    op.sem_flg = 0;                       /* opération bloquante                */

    while (semop(idSemaphores, &op, 1) == -1) {
        if (errno != EINTR) {
            perror("[IPC] semop");
            return -1;
        }
        /* EINTR : interrompu par un signal, on réessaie */
    }
    return 0;
}

/*
 * P (« prendre ») : verrouille le compte n° indice.
 * Si un autre processus/thread le détient déjà, l'appelant est bloqué
 * jusqu'à ce que le verrou soit rendu.
 */
int P(int idSemaphores, int indice)
{
    return operationSemaphore(idSemaphores, indice, -1);
}

/*
 * V (« rendre ») : déverrouille le compte n° indice
 * et réveille un éventuel processus/thread en attente.
 */
int V(int idSemaphores, int indice)
{
    return operationSemaphore(idSemaphores, indice, +1);
}

/* ------------------------------------------------------------------ */
/*                    SUPPRESSION DES RESSOURCES IPC                   */
/* ------------------------------------------------------------------ */

/*
 * Supprime la file de messages.
 * Retourne 0 si succès, -1 sinon.
 */
int supprimerFileMessages(IPC_t *ipc)
{
    if (ipc == NULL || ipc->idFile == -1) {
        return -1;
    }
    if (msgctl(ipc->idFile, IPC_RMID, NULL) == -1) {
        perror("[IPC] msgctl IPC_RMID");
        return -1;
    }
    ipc->idFile = -1;   /* évite une double suppression */
    return 0;
}

/*
 * Supprime toutes les ressources IPC (file, mémoire, sémaphores).
 * À appeler une seule fois, par le main, à la fin de la simulation
 * ou à la réception de SIGINT.
 * Continue même si une suppression échoue, pour nettoyer le maximum.
 * Retourne 0 si tout a été supprimé, -1 si au moins une suppression a échoué.
 */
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
