#include "../include/client.h"
#include <stdio.h>
#include <unistd.h>
#include <sys/msg.h>
#include <stdlib.h>

/* Indices des opérations à effectuer dans le scénario fixe, haque client suit son propre ordre d'opérations. */
static const int scenarioAlice[] = {0, 1, 2, 5, 6, 7, 8, 9};
static const int scenarioLucas[] = {0, 3, 1, 6, 9};

Client_t creerClient(int idClient, const char* nom, const char* prenom){
    Client_t client;
    client.idClient = idClient;
    /*on limite la copie à la taille prévue pour le nom et le prénom*/
    snprintf(client.nom, TAILLE_NOM, "%s", nom);
    snprintf(client.prenom, TAILLE_NOM, "%s", prenom);
    return client;
}

/* pour déterminier de la priorité d'une opération surtout aux transferts parmi les demandes en attente*/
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
/* Catalogue des opérations utilisé dans les deux modes, static permet de ne pas recréer le tableau à chaque appel*/
    static const EtapeScenario_t scenario[] = { // en centimes  static permet d'éviter de recrer le catalogue à chq fois
        {DEPOT,        10000,  AUCUN},
        {RETRAIT,       5000,  AUCUN},
        {TRANSFERT,    10000,  INTERNE},
        {TRANSFERT,    10000,  EXTERNE},
        {TRANSFERT,    20000,  INTERNE},
        {TRANSFERT,    20000,  EXTERNE},
        {CONSULTATION,     0,  AUCUN},
        /*On a jouté des montants volontairement élevés pour tester les refus*/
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
        if(comptes[i].idCompte != idCompteSource){//éviter un transfert vers le même compte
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
/* On ne vérifie pas le solde ici car il peut changer entre l'envoi et le traitement de la demande. C'est la banque qui le vérifie. */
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

    /*seuls les transferts nécessitent un compte destination. */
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
    /*le client attend uniquement la réponse associée à son PID*/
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

/* exécuter les ops d'un client */
int lancerClient(Client_t client, int idFile,const Compte_t *comptes, int nbComptes,ModeClient_t mode, int nbOperations){

    /* verif params */
    if(mode != MODE_SCENARIO && mode != MODE_ALEATOIRE){
    return -1;
}
    if(nbOperations < 0){
        return -1;
    }
    if(mode == MODE_SCENARIO && nbOperations > nombreEtapes(client.idClient)){
        return -1;
    }

    /* verif que le client possède un compte */
    if(choisirCompteSource(comptes, nbComptes,client.idClient) == -1){
        return -1;
    }
    /* Le client attend la réponse de la banque avant de passer à l'opération suivante. */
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
            continue; // laisse ocntibuer, ne bloque pas
        }
        /* envoi de la requête */
        if(envoyerRequete(idFile, &requete) == -1){
            return -1;
        }
        /* réception de la réponse */
        if(recevoirReponse(idFile, &reponse) == -1){
            return -1;
        }
        /* affiche le résultat */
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
    /*on garde uniquement les opérations possibles pour ce client, par exemple, pas de transfert externe s'il est le seul client*/
    for(int i = 0; i < 10; i++){
        EtapeScenario_t etape = choisirOperation(i);
        if(etape.operation == TRANSFERT){
            int destination = choisirCompteDestination(comptes,nbComptes,idClient,source,etape.typeTransfert);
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
    /*tire au hasard parmi les opérations retenues. */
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