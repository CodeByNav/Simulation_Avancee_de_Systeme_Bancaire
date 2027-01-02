#ifndef OPERATIONS_H
#define OPERATIONS_H

#include "commun.h"

/*
 * Opérations bancaires exécutées par les threads de la banque.
 * Chacune est atomique : le ou les comptes concernés sont verrouillés (P)
 * pendant la vérification et la modification du solde, puis déverrouillés (V).
 * Le compte source doit appartenir au client de la requête (sinon ACCES_REFUSE).
 * Paramètre de sortie "solde" (en centimes) : solde du compte source après l'opération.
 */

/* ajoute requete->montant sur le compte source */
Statut_t deposer(Compte_t *comptes, int nbComptes, int idSemaphores, const Requete_t *requete, long long *solde);

/* retire requete->montant si le solde suffit, sinon SOLDE_INSUFFISANT */
Statut_t retirer(Compte_t *comptes, int nbComptes, int idSemaphores, const Requete_t *requete, long long *solde);

/* transfère vers le compte destination ; les deux verrous sont pris dans l'ordre croissant (pas d'interblocage) */
Statut_t transferer(Compte_t *comptes, int nbComptes, int idSemaphores, const Requete_t *requete, long long *solde);

/* lit le solde du compte source */
Statut_t consulter(Compte_t *comptes, int nbComptes, int idSemaphores, const Requete_t *requete, long long *solde);

#endif