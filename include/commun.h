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


/* les opérations bancaires */

typedef enum {
    DEPOT,
    RETRAIT,
    TRANSFERT,
    CONSULTATION
} Operation_t;

/* niveau de priorités des opérations */

typedef enum {
    PRIORITE_HAUTE = 1,
    PRIORITE_MOYENNE = 2,
    PRIORITE_BASSE = 3
} Priorite_t;


/* résultats des opérations bancaires */

typedef enum {
    SUCCES,
    SOLDE_INSUFFISANT,
    COMPTE_INEXISTANT,
    MONTANT_INVALIDE,
    ACCES_REFUSE,
    OPERATION_INVALIDE
} Statut_t;

#endif