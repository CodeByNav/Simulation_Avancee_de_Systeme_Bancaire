/*
 * test_operations.c
 * -----------------
 * Test de operations.c avec les comptes en mémoire partagée.
 *
 * Partie 1 : chaque opération, cas normaux et cas d'erreur.
 * Partie 2 : concurrence. 4 processus font des milliers de transferts
 *            CROISÉS (A->B et B->A en même temps) et des retraits :
 *              - pas d'interblocage (sinon l'alarme arrête le test)
 *              - la somme totale des soldes ne change pas
 *              - aucun solde ne devient négatif
 *
 * Compilation : gcc -Wall -Wextra -Iinclude tests/test_operations.c src/operations.c src/comptes.c src/ipc.c -o tests/test_operations
 * Exécution   : ./tests/test_operations
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

#include "../include/ipc.h"
#include "../include/comptes.h"
#include "../include/operations.h"

#define NB_COMPTES_TEST 4
#define NB_ITERATIONS   20000
#define DELAI_MAX_S     20      /* au-delà : on considère qu'il y a interblocage */

static int nbErreurs = 0;

static void verifier(int condition, const char *message)
{
    printf("[%s] %s\n", condition ? " OK " : "ECHEC", message);
    if (!condition) {
        nbErreurs++;
    }
}

/* Construit une requête de test */
static Requete_t requete(int idClient, Operation_t op, int src, int dst, long long montant)
{
    Requete_t r;
    r.mtype = 1;
    r.pidClient = getpid();
    r.idClient = idClient;
    r.operation = op;
    r.idCompteSource = src;
    r.idCompteDestination = dst;
    r.montant = montant;
    return r;
}

/* Un processus fils : enchaîne des transferts src -> dst puis des retraits */
static void travailleur(Compte_t *comptes, int idSem, int idClient, int src, int dst)
{
    long long solde;
    for (int i = 0; i < NB_ITERATIONS; i++) {
        Requete_t t = requete(idClient, TRANSFERT, src, dst, 1 + (i % 7) * 100);
        transferer(comptes, NB_COMPTES_TEST, idSem, &t, &solde);
        if (i % 10 == 0) {
            Requete_t r = requete(idClient, RETRAIT, src, -1, 300);
            retirer(comptes, NB_COMPTES_TEST, idSem, &r, &solde);
        }
    }
}

static void alarmeInterblocage(int sig)
{
    (void)sig;
    const char msg[] = "\n[ECHEC] délai dépassé : interblocage probable !\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    _exit(EXIT_FAILURE);
}

int main(void)
{
    IPC_t ipc = { -1, -1, -1 };
    ipc.idMemoire    = creerMemoirePartagee(NB_COMPTES_TEST);
    ipc.idSemaphores = creerSemaphores(NB_COMPTES_TEST);
    Compte_t *comptes = (ipc.idMemoire != -1) ? attacherMemoire(ipc.idMemoire) : NULL;
    if (comptes == NULL || ipc.idSemaphores == -1) {
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }

    /* comptes 1 et 2 -> client 1, compte 3 -> client 2, compte 4 -> client 3 */
    int proprietaires[NB_COMPTES_TEST] = { 1, 1, 2, 3 };
    initialiserComptes(comptes, NB_COMPTES_TEST, proprietaires);   /* 1000,00 € chacun */
    int sem = ipc.idSemaphores;
    long long solde;
    Requete_t r;

    /* ---------------- Partie 1 : cas simples ---------------- */
    printf("=== Partie 1 : operations simples ===\n");

    r = requete(1, DEPOT, 1, -1, 5000);
    verifier(deposer(comptes, NB_COMPTES_TEST, sem, &r, &solde) == SUCCES && solde == 105000,
             "dépôt de 50 € sur le compte 1 -> 1050 €");

    r = requete(1, DEPOT, 1, -1, -10);
    verifier(deposer(comptes, NB_COMPTES_TEST, sem, &r, &solde) == MONTANT_INVALIDE,
             "dépôt d'un montant négatif refusé");

    r = requete(1, RETRAIT, 1, -1, 2000);
    verifier(retirer(comptes, NB_COMPTES_TEST, sem, &r, &solde) == SUCCES && solde == 103000,
             "retrait de 20 € -> 1030 €");

    r = requete(1, RETRAIT, 1, -1, 999999);
    verifier(retirer(comptes, NB_COMPTES_TEST, sem, &r, &solde) == SOLDE_INSUFFISANT
             && solde == 103000 && comptes[0].solde == 103000,
             "retrait trop grand : SOLDE_INSUFFISANT, solde inchangé");

    r = requete(1, RETRAIT, 3, -1, 100);
    verifier(retirer(comptes, NB_COMPTES_TEST, sem, &r, &solde) == ACCES_REFUSE,
             "retrait sur le compte d'un autre client : ACCES_REFUSE");

    r = requete(1, CONSULTATION, 99, -1, 0);
    verifier(consulter(comptes, NB_COMPTES_TEST, sem, &r, &solde) == COMPTE_INEXISTANT,
             "consultation d'un compte inexistant : COMPTE_INEXISTANT");

    r = requete(1, TRANSFERT, 1, 2, 3000);
    verifier(transferer(comptes, NB_COMPTES_TEST, sem, &r, &solde) == SUCCES
             && comptes[0].solde == 100000 && comptes[1].solde == 103000,
             "transfert interne 30 € (compte 1 -> 2)");

    r = requete(1, TRANSFERT, 2, 3, 3000);
    verifier(transferer(comptes, NB_COMPTES_TEST, sem, &r, &solde) == SUCCES
             && comptes[1].solde == 100000 && comptes[2].solde == 103000,
             "transfert externe 30 € (compte 2 du client 1 -> compte 3 du client 2)");

    r = requete(1, TRANSFERT, 1, 3, 5000000);
    verifier(transferer(comptes, NB_COMPTES_TEST, sem, &r, &solde) == SOLDE_INSUFFISANT
             && comptes[0].solde == 100000 && comptes[2].solde == 103000,
             "transfert trop grand : refusé, aucun compte modifié");

    r = requete(1, TRANSFERT, 1, 1, 100);
    verifier(transferer(comptes, NB_COMPTES_TEST, sem, &r, &solde) == OPERATION_INVALIDE,
             "transfert vers le même compte refusé");

    r = requete(2, CONSULTATION, 3, -1, 0);
    verifier(consulter(comptes, NB_COMPTES_TEST, sem, &r, &solde) == SUCCES && solde == 103000,
             "consultation du compte 3 par son propriétaire -> 1030 €");

    /* ---------------- Partie 2 : concurrence ---------------- */
    printf("\n=== Partie 2 : %d processus, transferts croises en parallele ===\n", 4);
    initialiserComptes(comptes, NB_COMPTES_TEST, proprietaires);
    long long totalAvant = soldeTotal(comptes, NB_COMPTES_TEST);

    /* Ici, uniquement des transferts : le total doit rester exactement le même.
     * Les retraits concurrents sont testés à part, juste après.
     * Si les processus se bloquent mutuellement, SIGALRM arrête le test. */
    signal(SIGALRM, alarmeInterblocage);
    alarm(DELAI_MAX_S);

    fflush(stdout);
    /* Paires croisées : 1 -> 3 et 3 -> 1 ; 2 -> 4 et 4 -> 2 ; mélangées avec 1 <-> 4 */
    struct { int client, src, dst; } taches[4] = {
        { 1, 1, 3 }, { 2, 3, 1 }, { 1, 2, 4 }, { 3, 4, 1 }
    };
    for (int f = 0; f < 4; f++) {
        if (fork() == 0) {
            alarm(0);
            /* uniquement des transferts : le total doit rester EXACTEMENT le même */
            long long s;
            for (int i = 0; i < NB_ITERATIONS; i++) {
                Requete_t t = requete(taches[f].client, TRANSFERT,
                                      taches[f].src, taches[f].dst, 1 + (i % 7) * 100);
                transferer(comptes, NB_COMPTES_TEST, sem, &t, &s);
            }
            detacherMemoire(comptes);
            _exit(EXIT_SUCCESS);
        }
    }
    while (wait(NULL) > 0) { }
    alarm(0);

    long long totalApres = soldeTotal(comptes, NB_COMPTES_TEST);
    verifier(1, "aucun interblocage (tous les processus ont terminé)");
    verifier(totalApres == totalAvant, "transferts seuls : total de la banque inchangé");

    int aucunNegatif = 1;
    for (int i = 0; i < NB_COMPTES_TEST; i++) {
        if (comptes[i].solde < 0) aucunNegatif = 0;
    }
    verifier(aucunNegatif, "aucun solde négatif");

    /* Retraits concurrents sur un même compte : jamais en dessous de 0 */
    initialiserComptes(comptes, NB_COMPTES_TEST, proprietaires);   /* 100000 centimes */
    alarm(DELAI_MAX_S);
    fflush(stdout);
    for (int f = 0; f < 4; f++) {
        if (fork() == 0) {
            alarm(0);
            travailleur(comptes, sem, 1, 1, 2);   /* tous vident le compte 1 du client 1 */
            detacherMemoire(comptes);
            _exit(EXIT_SUCCESS);
        }
    }
    while (wait(NULL) > 0) { }
    alarm(0);
    verifier(comptes[0].solde >= 0 && comptes[1].solde >= 0,
             "retraits et transferts concurrents : aucun solde négatif");

    printf("\nEtat final des comptes :\n");
    afficherComptes(comptes, NB_COMPTES_TEST);

    detacherMemoire(comptes);
    nettoyerIPC(&ipc);

    printf("\n%s (%d erreur(s))\n",
           nbErreurs == 0 ? "TOUS LES TESTS PASSENT" : "DES TESTS ECHOUENT", nbErreurs);
    return nbErreurs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}