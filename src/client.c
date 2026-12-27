#include "../include/client.h"
#include <stdio.h>
#include <unistd.h>
#include <sys/msg.h>
#include <stdlib.h>

/* Les scénarios prédéfinis  */
static const int scenarioAlice[] = {0, 1, 2, 5, 6, 7, 8, 9};
static const int scenarioLucas[] = {0, 3, 1, 6, 9};

Client_t creerClient(int idClient, const char* nom, const char* prenom){
    Client_t client;
    client.idClient = idClient;
    snprintf(client.nom, TAILLE_NOM, "%s", nom);
    snprintf(client.prenom, TAILLE_NOM, "%s", prenom);
    return client;
}

/* pour déterminier de la priorité d'une opération */
Priorite_t prioriteOperation(Operation_t operation){
    switch(operation){
        case TRANSFERT:
            return PRIORITE_HAUTE;
        case RETRAIT:
        case DEPOT:
            return PRIORITE_MOYENNE;
        case CONSULTATION:
            return PRIORITE_BASSE;
        default:
            return PRIORITE_BASSE;// par deafaut on dit priorité basse. Après la banque dira que c'est une operation invalide
    }
}



const char* nomOperation(Operation_t operation){
    switch(operation){
        case DEPOT:
            return "DEPOT";
        case RETRAIT:
            return "RETRAIT";
        case TRANSFERT:
            return "TRANSFERT";
        case CONSULTATION:
            return "CONSULTATION";
        default:
            return "INCONNUE";
    }
}


const char* nomPriorite(Priorite_t priorite){
    switch(priorite){
        case PRIORITE_HAUTE:
            return "HAUTE";
        case PRIORITE_MOYENNE:
            return "MOYENNE";
        case PRIORITE_BASSE:
            return "BASSE";
        default:
            return "INCONNUE";
    }
}

const char* nomTypeTransfert(TypeTransfert_t typeTransfert){
    switch(typeTransfert){
        case INTERNE:
            return "INTERNE";
        case EXTERNE:
            return "EXTERNE";
        case AUCUN:
            return "AUCUN";
        default:
            return "INCONNU";
    }
}
/* pour déterminer l'opération et le montant du scénario */
EtapeScenario_t choisirOperation(int numeroOperation){
    static const EtapeScenario_t scenario[] = { // en centimes  static permet d'éviter de recrer le catalogue à chq fois
        {DEPOT,        10000,  AUCUN},
        {RETRAIT,       5000,  AUCUN},
        {TRANSFERT,    10000,  INTERNE},
        {TRANSFERT,    10000,  EXTERNE},
        {TRANSFERT,    20000,  INTERNE},
        {TRANSFERT,    20000,  EXTERNE},
        {CONSULTATION,     0,  AUCUN},
        {RETRAIT,     500000,  AUCUN},
        {TRANSFERT,   500000,  INTERNE},
        {TRANSFERT,   500000,  EXTERNE}
    };
    int nbEtapes = sizeof(scenario) / sizeof(scenario[0]);
    int indice = numeroOperation % nbEtapes;
    EtapeScenario_t etape = scenario[indice];
    return etape;
}

/* chercher le premier compte appartenant au client */
int choisirCompteSource(const Compte_t *comptes,int nbComptes, int idClient){
    for(int i = 0; i < nbComptes; i++){
        if(comptes[i].idClient == idClient){
            return comptes[i].idCompte;
        }
    }
    return -1;
}

/* chercher le compte destination */
int choisirCompteDestination(const Compte_t *comptes,int nbComptes,int idClient,int idCompteSource,TypeTransfert_t typeTransfert){
    for(int i = 0; i < nbComptes; i++){
        if(comptes[i].idCompte != idCompteSource){// pas de boucle
            if(typeTransfert == INTERNE &&comptes[i].idClient == idClient){
                return comptes[i].idCompte;
            }
            if(typeTransfert == EXTERNE &&comptes[i].idClient != idClient){
                return comptes[i].idCompte;
            }
        }
    }
    return -1;
}

/* pour construire une requête du scénario prédéfini */
/* à ce stade je verif pas le solde du client psk que même si un client envoie une demande invalide
on construit la requête et c'est la banque qui verifira si la validite de la demande; 
on est dans un envi concurrent, le solde pourrait être modifié par une autre transaction entre sa lecture par le client et le traitement de la demande.*/
int construireRequeteScenario(Requete_t *requete,int idClient,const Compte_t *comptes,int nbComptes,int numeroOperation){
    if(numeroOperation < 0 || numeroOperation >= 10){
        return -1;
    }

    /* recup l'opération et le montant */
    EtapeScenario_t etape = choisirOperation(numeroOperation);//ex retrait , consultation etc

    /* id du client */
    requete->pidClient = getpid();
    requete->idClient = idClient;

    /* info sur l'opération */
    requete->operation = etape.operation;
    requete->montant = etape.montant;
    requete->mtype = prioriteOperation(etape.operation);

    /* sélection du compte source */
    requete->idCompteSource = choisirCompteSource(comptes, nbComptes, idClient );
    if(requete->idCompteSource == -1){
        return -1;
    }

    /* sélection du compte destination */
    requete->idCompteDestination = -1;
    if(etape.operation == TRANSFERT){
        requete->idCompteDestination = choisirCompteDestination(comptes,nbComptes,idClient,requete->idCompteSource,etape.typeTransfert);
        if(requete->idCompteDestination == -1){
            return -1;
        }
    }
    return 0;
}


/* envoyer une requête à la banque */
int envoyerRequete(int idFile, const Requete_t *requete){
    if(msgsnd(idFile, requete, TAILLE_REQUETE, 0) == -1){
        perror("Erreur lors de l'envoi de la requete");
        return -1;
    }
    return 0;
}

/* recevoir une réponse de la banque */
int recevoirReponse(int idFile, Reponse_t *reponse){
    ssize_t taille = msgrcv(idFile, reponse, TAILLE_REPONSE,TYPE_REPONSE(getpid()), 0);

    if(taille == -1){
        perror("erreur lors de la reception de la reponse");
        return -1;
    }
    if(taille != (ssize_t)TAILLE_REPONSE){
        fprintf(stderr, "taille de la reponse incorrecte\n");
        return -1;
    }
    return 0;
}

/* exécution des opérations d'un client */
int lancerClient(Client_t client, int idFile,const Compte_t *comptes, int nbComptes,ModeClient_t mode, int nbOperations){

    /* vérification des paramètres */
    if(mode != MODE_SCENARIO && mode != MODE_ALEATOIRE){
    return -1;
}
    if(nbOperations < 0){
        return -1;
    }
    if(mode == MODE_SCENARIO && nbOperations > nombreEtapes(client.idClient)){
        return -1;
    }

    /* vérifier que le client possède un compte */
    if(choisirCompteSource(comptes, nbComptes,client.idClient) == -1){
        return -1;
    }

    for(int i = 0; i < nbOperations; i++){

        Requete_t requete;
        Reponse_t reponse;
        int indice; 
        if(mode == MODE_SCENARIO){
            indice = indiceFixe(client.idClient, i);}
        else{
            indice = choisirIndiceAleatoire(comptes,nbComptes,client.idClient);}

        if(indice == -1){
            return -1;
        }
        /* construction de la requête */
        if(construireRequeteScenario(&requete, client.idClient, comptes, nbComptes, indice) == -1){

            printf("Client %d : operation %d impossible\n",client.idClient, i + 1);
            continue;
        }
        /* envoi de la requête */
        if(envoyerRequete(idFile, &requete) == -1){
            return -1;
        }
        /* réception de la réponse */
        if(recevoirReponse(idFile, &reponse) == -1){
            return -1;
        }
        /* affichage du résultat */
        printf("Le client : %d | PID : %d\n",client.idClient, getpid());
        printf("operation faite : %s\n",nomOperation(requete.operation));
        printf("Le montant : %.2f euros\n",requete.montant / 100.0);
        printf("Le statut : %d\n", reponse.statut);
        printf("Le solde : %.2f euros\n\n",reponse.solde / 100.0);
    }

    return 0;
}

/* choisir aléatoirement une opération possible */
int choisirIndiceAleatoire(const Compte_t *comptes,int nbComptes, int idClient){
    int indicesPossibles[10];
    int nbPossibles = 0;
    int source = choisirCompteSource(comptes, nbComptes, idClient);
    if(source == -1){
        return -1;
    }
    /* rechercher les opérations possibles */
    for(int i = 0; i < 10; i++){
        EtapeScenario_t etape = choisirOperation(i);
        if(etape.operation == TRANSFERT){
            int destination = choisirCompteDestination(
                comptes,
                nbComptes,
                idClient,
                source,
                etape.typeTransfert
            );
            if(destination == -1){
                continue;
            }
        }
        indicesPossibles[nbPossibles] = i;
        nbPossibles++;
    }
    if(nbPossibles == 0){
        return -1;
    }
    /* un tirage aléatoire */
    int indice = rand() % nbPossibles;
    return indicesPossibles[indice];
}

/* détermine le nb d'ops du scénario fixe */

int nombreEtapes(int idClient){
    if(idClient == 1){
        return sizeof(scenarioAlice) / sizeof(scenarioAlice[0]);
    }
    if(idClient == 2){
        return sizeof(scenarioLucas) / sizeof(scenarioLucas[0]);
    }
    return -1;
}

/* recup l'indice de l'op du scénario fixe */
int indiceFixe(int idClient, int position){
    if(position < 0 || position >= nombreEtapes(idClient)){
        return -1;
    }
    if(idClient == 1){
        return scenarioAlice[position];
    }
    if(idClient == 2){
        return scenarioLucas[position];
    }
    return -1;
}