
#include <stdio.h>

#include "../include/comptes.h"

/*
 * Crée un compte (structure renvoyée par valeur).
 * Le solde est exprimé en centimes (long long) pour éviter les erreurs
 * d'arrondi des nombres à virgule.
 */
Compte_t creerCompte(int idCompte, int idClient, long long solde)
{
    Compte_t compte;
    compte.idCompte = idCompte;
    compte.idClient = idClient;
    compte.solde = solde;
    return compte;
}

/*
 * Initialise les nbComptes premiers comptes du tableau.
 *   - proprietaires[i] : idClient du propriétaire du compte en case i
 *   - idCompte = i + 1 (les numéros de compte commencent à 1)
 *   - solde    = SOLDE_INITIAL
 * Exemple : proprietaires = {1, 1, 2}
 *   case 0 -> compte 1 du client 1
 *   case 1 -> compte 2 du client 1
 *   case 2 -> compte 3 du client 2
 * Retourne 0 si succès, -1 si les paramètres sont invalides.
 */
int initialiserComptes(Compte_t *comptes, int nbComptes, const int *proprietaires)
{
    if (comptes == NULL || proprietaires == NULL
        || nbComptes <= 0 || nbComptes > MAX_COMPTES) {
        fprintf(stderr, "[COMPTES] paramètres d'initialisation invalides\n");
        return -1;
    }

    for (int i = 0; i < nbComptes; i++) {
        comptes[i] = creerCompte(i + 1, proprietaires[i], SOLDE_INITIAL);
    }
    return 0;
}

/*
 * Cherche le compte dont le numéro est idCompte.
 * Retourne un pointeur vers ce compte dans le tableau,
 * ou NULL si aucun compte ne porte ce numéro.
 */
Compte_t *rechercherCompte(Compte_t *comptes, int nbComptes, int idCompte)
{
    if (comptes == NULL) {
        return NULL;
    }
    for (int i = 0; i < nbComptes; i++) {
        if (comptes[i].idCompte == idCompte) {
            return &comptes[i];
        }
    }
    return NULL;
}

/*
 * Calcule la somme de tous les soldes (en centimes).
 * Sert au test de cohérence : après des dépôts/retraits,
 *   total final = total initial + dépôts réussis - retraits réussis,
 * et les transferts ne doivent jamais modifier le total.
 * À appeler quand plus aucune opération n'est en cours (sinon le total
 * peut être lu au milieu d'un transfert).
 */
long long soldeTotal(const Compte_t *comptes, int nbComptes)
{
    long long total = 0;
    if (comptes == NULL) {
        return 0;
    }
    for (int i = 0; i < nbComptes; i++) {
        total += comptes[i].solde;
    }
    return total;
}

/*
 * Affiche l'état de tous les comptes et le total de la banque.
 * Les soldes sont stockés en centimes et affichés en euros.
 */
void afficherComptes(const Compte_t *comptes, int nbComptes)
{
    if (comptes == NULL) {
        return;
    }
    printf("+--------+--------+-----------------+\n");
    printf("| Compte | Client |    Solde (EUR)  |\n");
    printf("+--------+--------+-----------------+\n");
    for (int i = 0; i < nbComptes; i++) {
        printf("| %6d | %6d | %15.2f |\n",
               comptes[i].idCompte, comptes[i].idClient, comptes[i].solde / 100.0);
    }
    printf("+--------+--------+-----------------+\n");
    printf("| Total de la banque : %12.2f |\n", soldeTotal(comptes, nbComptes) / 100.0);
    printf("+-----------------------------------+\n");
    fflush(stdout);   /* affichage immédiat, même avant un fork() */
}