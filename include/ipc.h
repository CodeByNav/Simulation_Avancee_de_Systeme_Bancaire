#ifndef IPC_H
#define IPC_H

#include "commun.h"

/* création des ressources IPC */

int creerFileMessages(void);
int creerMemoirePartagee(int nbComptes);
int creerSemaphores(int nbComptes);

/* gestion de la mémoire partagée */

Compte_t *attacherMemoire(int idMemoire);
int detacherMemoire(Compte_t *comptes);

/* manipulation des sémaphores */

int P(int idSemaphores, int indice);
int V(int idSemaphores, int indice);

/* suppression des ressources IPC */

int supprimerFileMessages(IPC_t *ipc);
int nettoyerIPC(IPC_t *ipc);

#endif