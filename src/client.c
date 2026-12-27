#include "../include/client.h"
#include <stdio.h>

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
/* pour déterminer l'opération et le montant du scénario */
EtapeScenario_t  choisirOperation(int numeroOperation){
    EtapeScenario_t  scenario[] = {// en centimes
        {DEPOT,        10000},
        {RETRAIT,       5000},//50 euros
        {TRANSFERT,    10000},
        {TRANSFERT,    20000},
        {CONSULTATION,     0},
        {RETRAIT,     500000},
        {TRANSFERT,   500000}
    };
    int nbEtapes = sizeof(scenario) / sizeof(scenario[0]);//nb de cases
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
