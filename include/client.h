#ifndef CLIENT_H
#define CLIENT_H

#include "commun.h"

typedef enum {
    MODE_SCENARIO,
    MODE_ALEATOIRE
} ModeClient_t;

/* les diff types de transferts */
typedef enum {
    AUCUN,
    INTERNE,
    EXTERNE
} TypeTransfert_t;

/* une étape du scénario prédéfini; quelle operation <-> quel montant */
typedef struct {
    Operation_t operation;
    long long montant;
    TypeTransfert_t typeTransfert;
} EtapeScenario_t;

/* création d'un client */

Client_t creerClient(int idClient, const char *nom, const char *prenom);

/* gestion des priorités */
Priorite_t prioriteOperation(Operation_t operation);

/* communication avec la banque */
int envoyerRequete(int idFile,const Requete_t *requete);
int recevoirReponse(int idFile,Reponse_t *reponse);

/* lancement du processus client */
int lancerClient(Client_t client, int idFile,const Compte_t *comptes,int nbComptes, ModeClient_t mode, int nbOperations);
EtapeScenario_t choisirOperation(int numeroOperation);

const char* nomOperation(Operation_t operation);
const char* nomPriorite(Priorite_t priorite);
const char* nomTypeTransfert(TypeTransfert_t typeTransfert);

/* chercher le 1er compte source du client. On utilise const car le client ne doit pas modifier les comptes*/
int choisirCompteSource(const Compte_t *comptes,int nbComptes, int idClient);//id client qui soihiate effetcuer l'operations
//const psk processus client doit uniquement consulter les id des comptes et de leurs proprio et ne doit pas modifier directement les soldes. seule la banque peut le faire

/* cherche le compte destination */
int choisirCompteDestination(const Compte_t *comptes,int nbComptes,int idClient,int idCompteSource,TypeTransfert_t typeTransfert);

/* Construction d'une requête du scénario prédéfini */

int construireRequeteScenario(Requete_t *requete,int idClient,const Compte_t *comptes,int nbComptes,int numeroOperation);


int choisirIndiceAleatoire(const Compte_t *comptes,int nbComptes, int idClient);

/*nb d'opérations du scénario fixe d'un client */
int nombreEtapes(int idClient);

/* recup l'indice d'une opération du scénario fixe */
int indiceFixe(int idClient, int position);

#endif