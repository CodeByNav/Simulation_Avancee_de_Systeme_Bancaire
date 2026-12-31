/*
 * processus.c
 * -----------
 * Gestion des processus de la simulation, appelée par le main :
 *   - création du processus banque et d'un processus par client (fork) ;
 *   - gestion des signaux : Ctrl+C (SIGINT) ou SIGTERM déclenche un arrêt propre ;
 *   - attente de la fin des clients (waitpid), puis arrêt de la banque.
 *
 * Ordre d'utilisation dans le main :
 *   installerSignaux();
 *   ... création des IPC et des comptes ...
 *   pid_t pidBanque = lancerProcessusBanque(ipc, comptes, nbComptes);
 *   int nb = lancerProcessusClients(clients, nbClients, ipc.idFile, comptes, nbComptes,
 *                                   mode, nbOperations, pids);
 *   attendreFinSimulation(pidBanque, pids, nb);
 *   ... affichage des soldes et nettoyage des IPC ...
 *
 * Les IPC ont été créés avec IPC_PRIVATE AVANT les fork() : les fils héritent
 * des identifiants et du segment de mémoire partagée déjà attaché.
 */

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

#include "../include/processus.h"
#include "../include/banque.h"

/* ------------------------------------------------------------------ */
/*                              SIGNAUX                                */
/* ------------------------------------------------------------------ */

/*
 * Drapeau mis à 1 par le gestionnaire de signal.
 * volatile sig_atomic_t : seul type qu'on peut modifier sans risque
 * dans un gestionnaire de signal.
 */
static volatile sig_atomic_t drapeauArret = 0;

/* Gestionnaire de SIGINT/SIGTERM : il se contente de lever le drapeau
 * (on ne fait rien de compliqué dans un gestionnaire : pas de printf, pas de malloc). */
static void gestionnaireArret(int sig)
{
    (void)sig;
    drapeauArret = 1;
}

/*
 * Installe le gestionnaire pour SIGINT (Ctrl+C) et SIGTERM.
 * Sans SA_RESTART : un waitpid() en cours est interrompu (errno = EINTR),
 * ce qui permet au main de réagir tout de suite à Ctrl+C.
 */
int installerSignaux(void)
{
    struct sigaction sa;
    sa.sa_handler = gestionnaireArret;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1 || sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("[MAIN] sigaction");
        return -1;
    }
    return 0;
}

int arretDemande(void)
{
    return drapeauArret;
}

/* ------------------------------------------------------------------ */
/*                       CRÉATION DES PROCESSUS                        */
/* ------------------------------------------------------------------ */

/*
 * Crée le processus banque. Le fils exécute lancerBanque() puis se termine.
 * Retourne le pid du fils au père, ou -1 en cas d'erreur.
 */
pid_t lancerProcessusBanque(IPC_t ipc, Compte_t *comptes, int nbComptes)
{
    fflush(stdout);              /* évite que le texte en attente soit affiché deux fois */
    pid_t pid = fork();

    if (pid == -1) {
        perror("[MAIN] fork banque");
        return -1;
    }
    if (pid == 0) {
        /* --- FILS : processus banque ---
         * lancerBanque bloque SIGINT/SIGTERM et les attend avec sigwait() :
         * l'arrêt est piloté par le main (SIGTERM). */
        int resultat = lancerBanque(ipc, comptes, nbComptes);
        exit(resultat == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    }
    return pid;                  /* --- PÈRE --- */
}

/*
 * Crée un processus par client. Chaque fils exécute lancerClient() puis se termine.
 * En mode scénario, chaque client fait toutes les étapes de son scénario.
 * Retourne le nombre de clients effectivement lancés (pids[] est rempli).
 */
int lancerProcessusClients(const Client_t *clients, int nbClients, int idFile,
                           const Compte_t *comptes, int nbComptes,
                           ModeClient_t mode, int nbOperations, pid_t *pids)
{
    int nbLances = 0;

    for (int i = 0; i < nbClients; i++) {
        int nbOps = (mode == MODE_SCENARIO) ? nombreEtapes(clients[i].idClient) : nbOperations;
        if (nbOps < 0) {
            fprintf(stderr, "[MAIN] pas de scénario pour le client %d\n", clients[i].idClient);
            continue;
        }

        fflush(stdout);
        pid_t pid = fork();

        if (pid == -1) {
            perror("[MAIN] fork client");
            break;
        }
        if (pid == 0) {
            /* --- FILS : processus client ---
             * Le client ignore Ctrl+C : c'est le main qui décide de l'arrêt
             * et qui lui envoie SIGTERM si besoin. */
            signal(SIGINT, SIG_IGN);
            signal(SIGTERM, SIG_DFL);
            srand(getpid());     /* hasard différent pour chaque client */
            setvbuf(stdout, NULL, _IOLBF, 0);

            int resultat = lancerClient(clients[i], idFile, comptes, nbComptes, mode, nbOps);
            exit(resultat == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
        }
        pids[nbLances++] = pid;  /* --- PÈRE --- */
    }
    return nbLances;
}

/* ------------------------------------------------------------------ */
/*                       ATTENTE ET ARRÊT                              */
/* ------------------------------------------------------------------ */

/* Envoie SIGTERM à tous les clients encore en vie */
static void arreterClients(pid_t *pids, int nbClients)
{
    for (int i = 0; i < nbClients; i++) {
        if (pids[i] > 0) {
            kill(pids[i], SIGTERM);
        }
    }
}

/* Marque un client comme terminé ; retourne 1 si pid était bien un client */
static int retirerClient(pid_t pid, pid_t *pids, int nbClients)
{
    for (int i = 0; i < nbClients; i++) {
        if (pids[i] == pid) {
            pids[i] = 0;
            return 1;
        }
    }
    return 0;
}

/*
 * Arrête la banque : SIGTERM, puis attente de sa fin.
 * La banque traite d'abord les requêtes encore en attente, puis s'arrête.
 */
int arreterBanque(pid_t pidBanque)
{
    if (pidBanque <= 0) {
        return -1;
    }
    kill(pidBanque, SIGTERM);

    int statut;
    while (waitpid(pidBanque, &statut, 0) == -1) {
        if (errno != EINTR) {
            return -1;           /* déjà terminée (ECHILD) */
        }
    }
    return (WIFEXITED(statut) && WEXITSTATUS(statut) == 0) ? 0 : -1;
}

/*
 * Attend la fin de tous les clients avec waitpid(-1, ...), puis arrête la banque.
 * Trois situations sont gérées :
 *   - cas normal : tous les clients ont fini -> on arrête la banque ;
 *   - Ctrl+C     : on arrête les clients (SIGTERM), puis la banque ;
 *   - la banque meurt avant la fin : les clients attendraient une réponse
 *     pour toujours -> on les arrête.
 * Retourne 0 si tout s'est terminé normalement, -1 sinon.
 */
int attendreFinSimulation(pid_t pidBanque, pid_t *pids, int nbClients)
{
    int clientsRestants = nbClients;
    int banqueVivante = 1;
    int arretForce = 0;
    int resultat = 0;

    while (clientsRestants > 0) {
        if (drapeauArret && !arretForce) {
            printf("\n[MAIN] Ctrl+C reçu : arrêt des clients...\n");
            fflush(stdout);
            arreterClients(pids, nbClients);
            arretForce = 1;
            resultat = -1;
        }

        int statut;
        pid_t pid = waitpid(-1, &statut, 0);   /* attend la fin de n'importe quel fils */

        if (pid == -1) {
            if (errno == EINTR) {
                continue;        /* interrompu par Ctrl+C : on revient en haut de la boucle */
            }
            break;               /* ECHILD : plus aucun fils */
        }

        if (pid == pidBanque) {
            /* La banque s'est arrêtée alors que des clients tournent encore.
             * Après Ctrl+C c'est normal (elle reçoit aussi SIGINT du terminal) ;
             * sinon c'est une panne : sans banque, les clients attendraient
             * leur réponse pour toujours. */
            if (!drapeauArret) {
                fprintf(stderr, "[MAIN] la banque s'est arrêtée prématurément : arrêt des clients\n");
            }
            banqueVivante = 0;
            arreterClients(pids, nbClients);
            arretForce = 1;
            resultat = -1;
            continue;
        }

        if (retirerClient(pid, pids, nbClients)) {
            clientsRestants--;
            if (!WIFEXITED(statut) || WEXITSTATUS(statut) != 0) {
                if (!arretForce) {
                    fprintf(stderr, "[MAIN] le client (pid %d) s'est terminé avec une erreur\n", (int)pid);
                }
                resultat = -1;
            }
        }
    }

    printf("[MAIN] tous les clients ont terminé\n");
    fflush(stdout);

    if (banqueVivante && arreterBanque(pidBanque) == -1) {
        resultat = -1;
    }
    return resultat;
}