#include "./../include/operations.h"/*
 * operations.c
 * ------------
 * Opérations bancaires exécutées par les threads de la banque :
 * dépôt, retrait, transfert et consultation.
 *
 * Chaque opération est ATOMIQUE : le compte est verrouillé (P) avant
 * de lire ou de modifier son solde, et déverrouillé (V) juste après.
 * La vérification du solde et sa modification se font dans la MÊME
 * section critique : aucun autre thread/processus ne peut modifier le
 * solde entre les deux (pas de condition de course).
 *
 * Règle commune : le compte rangé à la case i du tableau est protégé
 * par le sémaphore n° i.
 *
 * Paramètre de sortie "solde" (en centimes) :
 *   - succès            : nouveau solde du compte source
 *   - SOLDE_INSUFFISANT : solde actuel du compte source (inchangé)
 *   - autres erreurs    : 0
 */

#include <stddef.h>

#include "../include/operations.h"
#include "../include/comptes.h"
#include "../include/ipc.h"

/* ------------------------------------------------------------------ */
/*                      VÉRIFICATIONS COMMUNES                         */
/* ------------------------------------------------------------------ */

/*
 * Vérifie que le compte idCompte existe et appartient au client idClient.
 * Retourne l'indice du compte dans le tableau (= numéro de son sémaphore)
 * si tout va bien. Sinon, retourne -1 et place l'erreur dans *statut.
 * (idCompte et idClient ne changent jamais : lecture sans verrou possible.)
 */
static int compteDuClient(Compte_t *comptes, int nbComptes, int idCompte,
                          int idClient, Statut_t *statut)
{
    Compte_t *compte = rechercherCompte(comptes, nbComptes, idCompte);
    if (compte == NULL) {
        *statut = COMPTE_INEXISTANT;
        return -1;
    }
    if (compte->idClient != idClient) {
        *statut = ACCES_REFUSE;       /* on ne touche pas au compte d'un autre */
        return -1;
    }
    return (int)(compte - comptes);   /* indice = position dans le tableau */
}

/* Vérifie les pointeurs reçus et initialise le solde de sortie à 0. */
static int parametresValides(Compte_t *comptes, const Requete_t *requete, long long *solde)
{
    if (solde != NULL) {
        *solde = 0;
    }
    return comptes != NULL && requete != NULL && solde != NULL;
}

/* ------------------------------------------------------------------ */
/*                              DÉPÔT                                  */
/* ------------------------------------------------------------------ */

/*
 * Ajoute requete->montant sur le compte source (qui doit appartenir au client).
 */
Statut_t deposer(Compte_t *comptes, int nbComptes, int idSemaphores,
                 const Requete_t *requete, long long *solde)
{
    if (!parametresValides(comptes, requete, solde)) {
        return OPERATION_INVALIDE;
    }
    if (requete->montant <= 0) {
        return MONTANT_INVALIDE;
    }

    Statut_t statut;
    int i = compteDuClient(comptes, nbComptes, requete->idCompteSource,
                           requete->idClient, &statut);
    if (i == -1) {
        return statut;
    }

    if (P(idSemaphores, i) == -1) {           /* ---- début section critique ---- */
        return OPERATION_INVALIDE;
    }
    comptes[i].solde += requete->montant;
    *solde = comptes[i].solde;
    V(idSemaphores, i);                       /* ---- fin section critique ------ */

    return SUCCES;
}

/* ------------------------------------------------------------------ */
/*                              RETRAIT                                */
/* ------------------------------------------------------------------ */

/*
 * Retire requete->montant du compte source, seulement si le solde suffit.
 * Le test du solde est fait APRÈS le verrouillage : sinon un autre thread
 * pourrait retirer de l'argent entre le test et le retrait.
 */
Statut_t retirer(Compte_t *comptes, int nbComptes, int idSemaphores,
                 const Requete_t *requete, long long *solde)
{
    if (!parametresValides(comptes, requete, solde)) {
        return OPERATION_INVALIDE;
    }
    if (requete->montant <= 0) {
        return MONTANT_INVALIDE;
    }

    Statut_t statut;
    int i = compteDuClient(comptes, nbComptes, requete->idCompteSource,
                           requete->idClient, &statut);
    if (i == -1) {
        return statut;
    }

    if (P(idSemaphores, i) == -1) {           /* ---- début section critique ---- */
        return OPERATION_INVALIDE;
    }
    if (comptes[i].solde < requete->montant) {
        statut = SOLDE_INSUFFISANT;           /* échec propre : rien n'est modifié */
    } else {
        comptes[i].solde -= requete->montant;
        statut = SUCCES;
    }
    *solde = comptes[i].solde;
    V(idSemaphores, i);                       /* ---- fin section critique ------ */

    return statut;
}

/* ------------------------------------------------------------------ */
/*                             TRANSFERT                               */
/* ------------------------------------------------------------------ */

/*
 * Transfère requete->montant du compte source (au client) vers le compte
 * destination (au client ou à un autre client).
 *
 * Les DEUX comptes sont verrouillés pendant toute l'opération : le débit
 * et le crédit forment un tout indivisible (l'argent n'est jamais « perdu »
 * ni « créé », même si un autre thread lit les soldes au même moment).
 *
 * PRÉVENTION DE L'INTERBLOCAGE : les deux verrous sont toujours pris dans
 * l'ordre croissant des indices. Sans cette règle, deux transferts croisés
 * A->B et B->A pourraient se bloquer mutuellement (l'un tient A et attend B,
 * l'autre tient B et attend A). Avec un ordre fixe, cette attente circulaire
 * est impossible.
 */
Statut_t transferer(Compte_t *comptes, int nbComptes, int idSemaphores,
                    const Requete_t *requete, long long *solde)
{
    if (!parametresValides(comptes, requete, solde)) {
        return OPERATION_INVALIDE;
    }
    if (requete->montant <= 0) {
        return MONTANT_INVALIDE;
    }
    if (requete->idCompteSource == requete->idCompteDestination) {
        return OPERATION_INVALIDE;            /* transfert vers le même compte */
    }

    Statut_t statut;
    int src = compteDuClient(comptes, nbComptes, requete->idCompteSource,
                             requete->idClient, &statut);
    if (src == -1) {
        return statut;
    }

    Compte_t *destination = rechercherCompte(comptes, nbComptes, requete->idCompteDestination);
    if (destination == NULL) {
        return COMPTE_INEXISTANT;
    }
    int dst = (int)(destination - comptes);

    /* Ordre de verrouillage fixe : le plus petit indice d'abord */
    int premier = (src < dst) ? src : dst;
    int second  = (src < dst) ? dst : src;

    if (P(idSemaphores, premier) == -1) {     /* ---- début section critique ---- */
        return OPERATION_INVALIDE;
    }
    if (P(idSemaphores, second) == -1) {
        V(idSemaphores, premier);
        return OPERATION_INVALIDE;
    }

    if (comptes[src].solde < requete->montant) {
        statut = SOLDE_INSUFFISANT;           /* échec propre : rien n'est modifié */
    } else {
        comptes[src].solde -= requete->montant;
        comptes[dst].solde += requete->montant;
        statut = SUCCES;
    }
    *solde = comptes[src].solde;

    V(idSemaphores, second);                  /* déverrouillage dans l'ordre inverse */
    V(idSemaphores, premier);                 /* ---- fin section critique ------ */

    return statut;
}

/* ------------------------------------------------------------------ */
/*                            CONSULTATION                             */
/* ------------------------------------------------------------------ */

/*
 * Lit le solde du compte source (qui doit appartenir au client).
 * La lecture est aussi protégée : sans verrou, on pourrait lire le solde
 * pendant qu'un autre thread le modifie.
 */
Statut_t consulter(Compte_t *comptes, int nbComptes, int idSemaphores,
                   const Requete_t *requete, long long *solde)
{
    if (!parametresValides(comptes, requete, solde)) {
        return OPERATION_INVALIDE;
    }

    Statut_t statut;
    int i = compteDuClient(comptes, nbComptes, requete->idCompteSource,
                           requete->idClient, &statut);
    if (i == -1) {
        return statut;
    }

    if (P(idSemaphores, i) == -1) {           /* ---- début section critique ---- */
        return OPERATION_INVALIDE;
    }
    *solde = comptes[i].solde;
    V(idSemaphores, i);                       /* ---- fin section critique ------ */

    return SUCCES;
}