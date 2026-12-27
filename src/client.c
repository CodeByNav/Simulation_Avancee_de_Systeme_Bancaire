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

/* pour déterminer l'opération à effectuer */
Operation_t choisirOperation(int numeroOperation){
    Operation_t operations[] = {
        DEPOT,
        RETRAIT,
        TRANSFERT,
        CONSULTATION,
        RETRAIT};
    return operations[numeroOperation % 5];
}