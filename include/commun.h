#ifndef COMMUN_H
#define COMMUN_H

#define MAX_CLIENTS 100
#define MAX_COMPTES 200
#define TAILLE_NOM 50
#define SOLDE_INITIAL 100000


typedef struct elt_client {
    int idClient;
    char nom[TAILLE_NOM];
    char prenom[TAILLE_NOM];
} Client_t;

typedef struct elt_compte {
    int idCompte;
    int idClient;
    long long solde;
} Compte_t;

#endif