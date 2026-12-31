/*
 * test_comptes.c
 * --------------
 * Test de comptes.c avec les comptes placés en mémoire partagée,
 * comme dans la vraie simulation.
 *
 * Compilation : gcc -Wall -Wextra -Iinclude tests/test_comptes.c src/comptes.c src/ipc.c -o tests/test_comptes
 * Exécution   : ./tests/test_comptes
 */

#include <stdio.h>
#include <stdlib.h>

#include "../include/ipc.h"
#include "../include/comptes.h"

#define NB_COMPTES_TEST 5

static int nbErreurs = 0;

static void verifier(int condition, const char *message)
{
    printf("[%s] %s\n", condition ? " OK " : "ECHEC", message);
    if (!condition) {
        nbErreurs++;
    }
}

int main(void)
{
    IPC_t ipc = { -1, -1, -1 };
    ipc.idMemoire = creerMemoirePartagee(NB_COMPTES_TEST);
    if (ipc.idMemoire == -1) {
        return EXIT_FAILURE;
    }
    Compte_t *comptes = attacherMemoire(ipc.idMemoire);
    if (comptes == NULL) {
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }

    /* client 1 : comptes 1 et 2, client 2 : compte 3, client 3 : comptes 4 et 5 */
    int proprietaires[NB_COMPTES_TEST] = { 1, 1, 2, 3, 3 };

    verifier(initialiserComptes(comptes, NB_COMPTES_TEST, proprietaires) == 0,
             "initialisation de 5 comptes");
    verifier(comptes[0].idCompte == 1 && comptes[4].idCompte == 5,
             "numéros de compte de 1 à 5");
    verifier(comptes[2].idClient == 2, "le compte 3 appartient au client 2");
    verifier(comptes[3].solde == SOLDE_INITIAL, "solde initial correct");

    Compte_t *c = rechercherCompte(comptes, NB_COMPTES_TEST, 3);
    verifier(c != NULL && c->idCompte == 3, "recherche du compte 3");
    verifier(c != NULL && (c - comptes) == 2, "le compte 3 est en case 2 (sémaphore n° 2)");
    verifier(rechercherCompte(comptes, NB_COMPTES_TEST, 99) == NULL,
             "compte 99 inexistant -> NULL");

    verifier(soldeTotal(comptes, NB_COMPTES_TEST) == (long long)NB_COMPTES_TEST * SOLDE_INITIAL,
             "total = 5 x solde initial");
    verifier(initialiserComptes(comptes, 0, proprietaires) == -1,
             "nombre de comptes invalide refusé");

    printf("\n");
    afficherComptes(comptes, NB_COMPTES_TEST);

    detacherMemoire(comptes);
    nettoyerIPC(&ipc);

    printf("\n%s (%d erreur(s))\n", nbErreurs == 0 ? "TOUS LES TESTS PASSENT" : "DES TESTS ECHOUENT", nbErreurs);
    return nbErreurs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}