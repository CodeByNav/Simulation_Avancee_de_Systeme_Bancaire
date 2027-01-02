#ifndef COMMUN_H
#define COMMUN_H

#include <sys/types.h>
#include <sys/ipc.h>

#define MAX_CLIENTS 100
#define MAX_COMPTES 200
#define TAILLE_NOM 50
/*Solde initial de chaque compte qu'on a choisi d'exprimé en centimes */
#define SOLDE_INITIAL 100000

/*On crée de nouvelles ressources IPC à chaque simulation. */
#define CLE_IPC IPC_PRIVATE
#define DROITS_IPC 0600 //lecture et écriture pour le propriétaire uniquement

/* nb de de threads de la banque */

#define NB_WORKERS 4

/* Les types 1, 2 et 3 sont réservés aux requête;on ajoute donc 3 au PID pour identifier les réponses. */
#define TYPE_REPONSE(pid) ((long)(pid) + PRIORITE_BASSE)

/*La taille passée à msgsnd et msgrcv ne compte pas le champ mtype dans la taille du message. */
#define TAILLE_REQUETE (sizeof(Requete_t) - sizeof(long))
#define TAILLE_REPONSE (sizeof(Reponse_t) - sizeof(long))



typedef struct elt_client {
    int idClient;
    char nom[TAILLE_NOM];
    char prenom[TAILLE_NOM];
} Client_t;

typedef struct elt_compte {
    int idCompte;
    int idClient;
    long long solde;//en centimes pour éviter les erreurs d'arrondi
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


/* requête envoyée par un client à la banque */

typedef struct elt_requete {
    long mtype;
    pid_t pidClient;
    int idClient;
    Operation_t operation;
    int idCompteSource;
    int idCompteDestination; //-1 si ce n'est pas un transfert
    long long montant;
} Requete_t;

/* la réponse envoyée par la banque au client */

typedef struct elt_reponse {
    long mtype;
    Statut_t statut;
    long long solde;
} Reponse_t;


/* id des ressources IPC */

typedef struct elt_ipc {
    int idFile;
    int idMemoire;
    int idSemaphores;
} IPC_t;




#endif