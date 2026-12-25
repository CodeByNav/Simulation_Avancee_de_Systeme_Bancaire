#ifndef CLIENT_H
#define CLIENT_H

#include "commun.h"

/* création d'un client */

Client_t creerClient(int idClient, const char *nom,
                     const char *prenom);

/* modes de fonctionnement */

typedef enum {
    MODE_SIMULATION,
    MODE_INTERACTIF
} ModeClient_t;

/* gestion des priorités */
Priorite_t prioriteOperation(Operation_t operation);

/* communication avec la banque */
int envoyerRequete(int idFile,const Requete_t *requete);

int recevoirReponse(int idFile,Reponse_t *reponse);

/* lancement du processus client */
int lancerClient(Client_t client, int idFile,const Compte_t *comptes,int nbComptes, ModeClient_t mode,int nbOperations);

#endif