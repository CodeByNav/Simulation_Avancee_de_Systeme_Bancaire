#include "../include/client.h"
#include <stdio.h>

Client_t creerClient(int idClient, const char* nom, const char* prenom){
    Client_t client;
    client.idClient = idClient;
    snprintf(client.nom, TAILLE_NOM, "%s", nom);
    snprintf(client.prenom, TAILLE_NOM, "%s", prenom);
    return client;
}