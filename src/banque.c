/*
 * banque.c
 * --------
 * Processus BANQUE : reçoit les requêtes des clients par la file de messages,
 * exécute les opérations et renvoie une réponse à chaque client.
 *
 * Architecture :
 *   - le processus banque crée NB_WORKERS threads « guichetiers » (workers) ;
 *   - chaque worker boucle : msgrcv (requête la plus prioritaire) -> opération
 *     -> msgsnd (réponse adressée au client) ;
 *   - le thread principal de la banque attend un signal d'arrêt (SIGTERM ou
 *     SIGINT) avec sigwait(), puis arrête proprement les workers.
 *
 * Priorités : les requêtes ont un mtype = priorité (1 transfert, 2 dépôt/retrait,
 * 3 consultation). msgrcv(..., -PRIORITE_BASSE, ...) renvoie toujours le message
 * de plus petit mtype disponible : un transfert passe donc avant une consultation.
 * Les réponses ont un mtype = TYPE_REPONSE(pid) > 3 : un worker ne peut jamais
 * les prendre pour des requêtes.
 *
 * Arrêt propre : pour arrêter la banque, le main fait kill(pidBanque, SIGTERM)
 * puis waitpid(pidBanque). La banque envoie alors une « requête d'arrêt »
 * (pidClient = 0) par worker ; comme elle a la priorité la plus basse, les
 * workers traitent d'abord toutes les requêtes encore en attente.
 */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/msg.h>

#include "../include/banque.h"
#include "../include/operations.h"

/* 1 = affiche une ligne par requête traitée, 0 = silencieux (gros tests).
 * Modifiable à la compilation : gcc -DBANQUE_VERBEUX=0 ... */
#ifndef BANQUE_VERBEUX
#define BANQUE_VERBEUX 1
#endif

/* Requête spéciale envoyée par la banque à ses propres workers pour les arrêter */
#define PID_ARRET 0

/* ------------------------------------------------------------------ */
/*                 DONNÉES PARTAGÉES ENTRE LES THREADS                 */
/* ------------------------------------------------------------------ */

/* Ce dont chaque worker a besoin (identique pour tous) */
typedef struct {
    IPC_t ipc;
    Compte_t *comptes;
    int nbComptes;
} ContexteBanque_t;

/* Statistiques de la banque, protégées par un mutex (accès par plusieurs threads) */
typedef struct {
    long nbParOperation[4];   /* indexé par Operation_t : DEPOT, RETRAIT, TRANSFERT, CONSULTATION */
    long nbSucces;
    long nbEchecs;
} Statistiques_t;

/* Paramètre propre à chaque worker */
typedef struct {
    int numero;
    ContexteBanque_t *contexte;
} ArgWorker_t;

static Statistiques_t stats;
static pthread_mutex_t mutexStats = PTHREAD_MUTEX_INITIALIZER;

/* ------------------------------------------------------------------ */
/*                          OUTILS D'AFFICHAGE                         */
/* ------------------------------------------------------------------ */
#if BANQUE_VERBEUX

static const char *texteOperation(Operation_t op)
{
    switch (op) {
        case DEPOT:        return "DEPOT";
        case RETRAIT:      return "RETRAIT";
        case TRANSFERT:    return "TRANSFERT";
        case CONSULTATION: return "CONSULTATION";
        default:           return "INCONNUE";
    }
}

static const char *texteStatut(Statut_t statut)
{
    switch (statut) {
        case SUCCES:             return "SUCCES";
        case SOLDE_INSUFFISANT:  return "SOLDE_INSUFFISANT";
        case COMPTE_INEXISTANT:  return "COMPTE_INEXISTANT";
        case MONTANT_INVALIDE:   return "MONTANT_INVALIDE";
        case ACCES_REFUSE:       return "ACCES_REFUSE";
        case OPERATION_INVALIDE: return "OPERATION_INVALIDE";
        default:                 return "INCONNU";
    }
}
#endif

/* ------------------------------------------------------------------ */
/*                      TRAITEMENT D'UNE REQUÊTE                       */
/* ------------------------------------------------------------------ */

/*
 * Exécute l'opération demandée et remplit la réponse.
 */
static void traiterRequete(ContexteBanque_t *ctx, const Requete_t *req, Reponse_t *rep)
{
    long long solde = 0;
    Statut_t statut;

    switch (req->operation) {
        case DEPOT:
            statut = deposer(ctx->comptes, ctx->nbComptes, ctx->ipc.idSemaphores, req, &solde);
            break;
        case RETRAIT:
            statut = retirer(ctx->comptes, ctx->nbComptes, ctx->ipc.idSemaphores, req, &solde);
            break;
        case TRANSFERT:
            statut = transferer(ctx->comptes, ctx->nbComptes, ctx->ipc.idSemaphores, req, &solde);
            break;
        case CONSULTATION:
            statut = consulter(ctx->comptes, ctx->nbComptes, ctx->ipc.idSemaphores, req, &solde);
            break;
        default:
            statut = OPERATION_INVALIDE;
            break;
    }

    rep->mtype  = TYPE_REPONSE(req->pidClient);   /* adressée à CE client */
    rep->statut = statut;
    rep->solde  = solde;

    /* Mise à jour des statistiques (section critique entre threads) */
    pthread_mutex_lock(&mutexStats);
    if (req->operation >= DEPOT && req->operation <= CONSULTATION) {
        stats.nbParOperation[req->operation]++;
    }
    if (statut == SUCCES) {
        stats.nbSucces++;
    } else {
        stats.nbEchecs++;
    }
    pthread_mutex_unlock(&mutexStats);
}

/* ------------------------------------------------------------------ */
/*                           THREAD WORKER                             */
/* ------------------------------------------------------------------ */

/*
 * Boucle d'un worker : attend une requête, la traite, répond.
 * S'arrête à la réception d'une requête d'arrêt ou si la file est supprimée.
 */
static void *worker(void *arg)
{
    ArgWorker_t *a = (ArgWorker_t *)arg;
    ContexteBanque_t *ctx = a->contexte;

    while (1) {
        Requete_t req;

        /* -PRIORITE_BASSE : prend le message de plus petit mtype parmi 1..3 */
        ssize_t taille = msgrcv(ctx->ipc.idFile, &req, TAILLE_REQUETE, -PRIORITE_BASSE, 0);
        if (taille == -1) {
            if (errno == EINTR) {
                continue;                       /* interrompu par un signal : on recommence */
            }
            if (errno != EIDRM && errno != EINVAL) {
                perror("[BANQUE] msgrcv");      /* EIDRM/EINVAL : file supprimée, arrêt normal */
            }
            break;
        }

        if (req.pidClient == PID_ARRET) {       /* requête d'arrêt envoyée par la banque */
            break;
        }

        Reponse_t rep;
        traiterRequete(ctx, &req, &rep);

        while (msgsnd(ctx->ipc.idFile, &rep, TAILLE_REPONSE, 0) == -1) {
            if (errno != EINTR) {
                perror("[BANQUE] msgsnd");
                break;
            }
        }

#if BANQUE_VERBEUX
        printf("[BANQUE w%d] client %d (pid %d) : %-12s %8.2f EUR  compte %d -> %-17s solde %.2f EUR\n",
               a->numero, req.idClient, (int)req.pidClient, texteOperation(req.operation),
               req.montant / 100.0, req.idCompteSource, texteStatut(rep.statut), rep.solde / 100.0);
#endif
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
/*                        PROCESSUS BANQUE                             */
/* ------------------------------------------------------------------ */

/*
 * Envoie une requête d'arrêt par worker. Elles ont la priorité la plus basse :
 * les requêtes de clients encore en attente sont traitées avant.
 */
static void envoyerArrets(int idFile, int nbWorkers)
{
    Requete_t arret;
    memset(&arret, 0, sizeof(arret));
    arret.mtype = PRIORITE_BASSE;
    arret.pidClient = PID_ARRET;

    for (int i = 0; i < nbWorkers; i++) {
        while (msgsnd(idFile, &arret, TAILLE_REQUETE, 0) == -1) {
            if (errno != EINTR) {
                perror("[BANQUE] envoi requête d'arrêt");
                return;
            }
        }
    }
}

static void afficherStatistiques(void)
{
    printf("\n========== RAPPORT DE LA BANQUE ==========\n");
    printf("Depots        : %ld\n", stats.nbParOperation[DEPOT]);
    printf("Retraits      : %ld\n", stats.nbParOperation[RETRAIT]);
    printf("Transferts    : %ld\n", stats.nbParOperation[TRANSFERT]);
    printf("Consultations : %ld\n", stats.nbParOperation[CONSULTATION]);
    printf("Succes        : %ld\n", stats.nbSucces);
    printf("Echecs        : %ld\n", stats.nbEchecs);
    printf("==========================================\n");
    fflush(stdout);
}

/*
 * Point d'entrée du processus banque (appelé par le main dans le fils, après fork).
 * Crée les workers, attend SIGTERM ou SIGINT, puis arrête tout proprement.
 * Retourne 0 si tout s'est bien passé, -1 en cas d'erreur.
 */
int lancerBanque(IPC_t ipc, Compte_t *comptes, int nbComptes)
{
    if (comptes == NULL || nbComptes <= 0) {
        fprintf(stderr, "[BANQUE] paramètres invalides\n");
        return -1;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);   /* une ligne = un affichage, même avec plusieurs processus */

    /*
     * On bloque SIGTERM et SIGINT AVANT de créer les threads : les threads
     * héritent de ce masque, donc aucun worker n'est interrompu par ces signaux.
     * Seul le thread principal les récupère, avec sigwait().
     */
    sigset_t signauxArret;
    sigemptyset(&signauxArret);
    sigaddset(&signauxArret, SIGTERM);
    sigaddset(&signauxArret, SIGINT);
    pthread_sigmask(SIG_BLOCK, &signauxArret, NULL);

    ContexteBanque_t contexte = { ipc, comptes, nbComptes };
    pthread_t threads[NB_WORKERS];
    ArgWorker_t args[NB_WORKERS];
    int nbCrees = 0;

    for (int i = 0; i < NB_WORKERS; i++) {
        args[i].numero = i + 1;
        args[i].contexte = &contexte;
        if (pthread_create(&threads[i], NULL, worker, &args[i]) != 0) {
            fprintf(stderr, "[BANQUE] impossible de créer le worker %d\n", i + 1);
            break;
        }
        nbCrees++;
    }
    if (nbCrees == 0) {
        return -1;
    }
    printf("[BANQUE] ouverte (pid %d) avec %d guichetiers\n", (int)getpid(), nbCrees);

    /* Attente d'un signal d'arrêt */
    int sig;
    sigwait(&signauxArret, &sig);
    printf("[BANQUE] signal %s reçu : fermeture des guichets...\n",
           sig == SIGTERM ? "SIGTERM" : "SIGINT");

    envoyerArrets(ipc.idFile, nbCrees);
    for (int i = 0; i < nbCrees; i++) {
        pthread_join(threads[i], NULL);
    }

    afficherStatistiques();
    printf("[BANQUE] fermée\n");
    return 0;
}