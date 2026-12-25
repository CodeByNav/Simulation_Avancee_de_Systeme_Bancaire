#ifndef COMPTE_H
#include "client.h"

typedef struct elt_compte{
    Client client;
    double solde;
    char* iban;
    int rib;
    char* bic;
} Compte_t;

typedef Compte_t* Compte;

Compte creerCompte(Client client, double solde, char* iban, int rib, char* bic);
void supprimerCompte(Compte compte, int rib);
int estVideCompte(Compte compte);

#endif