/*
 * test_banque.c
 * -------------
 * Test du processus banque (banque.c) dans les conditions réelles :
 *   - le père crée les IPC et les comptes (comme le fera le main) ;
 *   - un fils devient la BANQUE (lancerBanque, avec ses threads workers) ;
 *   - NB_CLIENTS fils jouent les CLIENTS : chacun envoie NB_OPERATIONS
 *     requêtes aléatoires par la file de messages et attend chaque réponse ;
 *   - chaque client renvoie au père, par un pipe, la somme de ses dépôts
 *     réussis moins ses retraits réussis ;
 *   - le père arrête la banque avec SIGTERM, puis vérifie :
 *       total final = total initial + (dépôts réussis - retraits réussis)
 *     (les transferts ne doivent jamais créer ni détruire d'argent).
 *
 * Compilation (sans l'affichage détaillé de la banque) :
 *   gcc -Wall -Wextra -Iinclude -pthread -DBANQUE_VERBEUX=0 tests/test_banque.c \
 *       src/banque.c src/operations.c src/comptes.c src/ipc.c -o tests/test_banque
 * Exécution : ./tests/test_banque
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/msg.h>

#include "../include/ipc.h"
#include "../include/comptes.h"
#include "../include/banque.h"

#define NB_COMPTES_TEST 6
#define NB_CLIENTS      3
#define NB_OPERATIONS   2000

static int prioriteDe(Operation_t op)
{
    if (op == TRANSFERT)    return PRIORITE_HAUTE;
    if (op == CONSULTATION) return PRIORITE_BASSE;
    return PRIORITE_MOYENNE;
}

/*
 * Code d'un client de test : opérations aléatoires sur ses comptes.
 * Retourne (par le pipe) dépôts réussis - retraits réussis.
 */
static int clientTest(int idClient, int idFile, const Compte_t *comptes, int fdPipe)
{
    srand(getpid());
    int mesComptes[NB_COMPTES_TEST], nbMes = 0;
    for (int i = 0; i < NB_COMPTES_TEST; i++) {
        if (comptes[i].idClient == idClient) {
            mesComptes[nbMes++] = comptes[i].idCompte;
        }
    }

    long long net = 0;
    int reponsesRecues = 0;

    for (int i = 0; i < NB_OPERATIONS; i++) {
        Requete_t req;
        req.pidClient = getpid();
        req.idClient = idClient;
        req.operation = (Operation_t)(rand() % 4);
        req.idCompteSource = mesComptes[rand() % nbMes];
        req.idCompteDestination = (rand() % NB_COMPTES_TEST) + 1;   /* n'importe quel compte */
        req.montant = (req.operation == CONSULTATION) ? 0 : (rand() % 30000) + 1;
        req.mtype = prioriteDe(req.operation);

        if (msgsnd(idFile, &req, TAILLE_REQUETE, 0) == -1) {
            perror("client msgsnd");
            return 1;
        }
        Reponse_t rep;
        if (msgrcv(idFile, &rep, TAILLE_REPONSE, TYPE_REPONSE(getpid()), 0) == -1) {
            perror("client msgrcv");
            return 1;
        }
        reponsesRecues++;
        if (rep.statut == SUCCES) {
            if (req.operation == DEPOT)   net += req.montant;
            if (req.operation == RETRAIT) net -= req.montant;
        }
    }
    write(fdPipe, &net, sizeof(net));
    return (reponsesRecues == NB_OPERATIONS) ? 0 : 1;
}

int main(void)
{
    int erreurs = 0;
    IPC_t ipc;
    ipc.idFile       = creerFileMessages();
    ipc.idMemoire    = creerMemoirePartagee(NB_COMPTES_TEST);
    ipc.idSemaphores = creerSemaphores(NB_COMPTES_TEST);
    Compte_t *comptes = (ipc.idMemoire != -1) ? attacherMemoire(ipc.idMemoire) : NULL;
    if (ipc.idFile == -1 || ipc.idSemaphores == -1 || comptes == NULL) {
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }

    /* client 1 : comptes 1,2 ; client 2 : comptes 3,4 ; client 3 : comptes 5,6 */
    int proprietaires[NB_COMPTES_TEST] = { 1, 1, 2, 2, 3, 3 };
    initialiserComptes(comptes, NB_COMPTES_TEST, proprietaires);
    long long totalInitial = soldeTotal(comptes, NB_COMPTES_TEST);

    int tube[2];
    if (pipe(tube) == -1) {
        perror("pipe");
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }

    printf("=== Test banque : %d clients x %d operations ===\n", NB_CLIENTS, NB_OPERATIONS);
    fflush(stdout);

    /* --- Processus banque --- */
    pid_t pidBanque = fork();
    if (pidBanque == 0) {
        close(tube[0]);
        close(tube[1]);
        int r = lancerBanque(ipc, comptes, NB_COMPTES_TEST);
        detacherMemoire(comptes);
        _exit(r == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    }

    /* --- Processus clients --- */
    pid_t pidsClients[NB_CLIENTS];
    for (int c = 0; c < NB_CLIENTS; c++) {
        pidsClients[c] = fork();
        if (pidsClients[c] == 0) {
            close(tube[0]);
            int r = clientTest(c + 1, ipc.idFile, comptes, tube[1]);
            close(tube[1]);
            detacherMemoire(comptes);
            _exit(r);
        }
    }
    close(tube[1]);

    /* --- Attente des clients --- */
    int clientsOk = 1;
    for (int c = 0; c < NB_CLIENTS; c++) {
        int statut;
        waitpid(pidsClients[c], &statut, 0);
        if (!WIFEXITED(statut) || WEXITSTATUS(statut) != 0) {
            clientsOk = 0;
        }
    }
    long long netTotal = 0, net;
    while (read(tube[0], &net, sizeof(net)) == (ssize_t)sizeof(net)) {
        netTotal += net;
    }
    close(tube[0]);

    /* --- Arrêt de la banque --- */
    kill(pidBanque, SIGTERM);
    int statutBanque;
    waitpid(pidBanque, &statutBanque, 0);

    /* --- Vérifications --- */
    long long totalFinal = soldeTotal(comptes, NB_COMPTES_TEST);
    long long attendu = totalInitial + netTotal;

    printf("\n");
    afficherComptes(comptes, NB_COMPTES_TEST);
    printf("\nTotal initial : %.2f EUR | depots - retraits reussis : %+.2f EUR\n",
           totalInitial / 100.0, netTotal / 100.0);
    printf("Total attendu : %.2f EUR | total final : %.2f EUR\n\n",
           attendu / 100.0, totalFinal / 100.0);

    #define VERIFIER(cond, msg) do { printf("[%s] %s\n", (cond) ? " OK " : "ECHEC", msg); if (!(cond)) erreurs++; } while (0)
    VERIFIER(clientsOk, "chaque client a recu une reponse a chacune de ses requetes");
    VERIFIER(WIFEXITED(statutBanque) && WEXITSTATUS(statutBanque) == 0,
             "la banque s'est arretee proprement apres SIGTERM");
    VERIFIER(totalFinal == attendu, "coherence : total final = total initial + depots - retraits");
    int aucunNegatif = 1;
    for (int i = 0; i < NB_COMPTES_TEST; i++) {
        if (comptes[i].solde < 0) aucunNegatif = 0;
    }
    VERIFIER(aucunNegatif, "aucun solde negatif");

    detacherMemoire(comptes);
    nettoyerIPC(&ipc);

    printf("\n%s (%d erreur(s))\n", erreurs == 0 ? "TOUS LES TESTS PASSENT" : "DES TESTS ECHOUENT", erreurs);
    return erreurs == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}