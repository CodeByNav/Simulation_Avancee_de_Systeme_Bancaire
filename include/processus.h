#ifndef PROCESSUS_H
#define PROCESSUS_H

#include "commun.h"
#include "client.h"

/* installe le gestionnaire de SIGINT/SIGTERM du main (arrêt propre par Ctrl+C) */
int installerSignaux(void);

/* indique si un arrêt a été demandé (Ctrl+C) */
int arretDemande(void);

/* crée le processus banque ; retourne son pid, ou -1 */
pid_t lancerProcessusBanque(IPC_t ipc, Compte_t *comptes, int nbComptes);

/* crée un processus par client ; remplit pids[] ; retourne le nb de clients lancés */
int lancerProcessusClients(const Client_t *clients, int nbClients, int idFile,
                           const Compte_t *comptes, int nbComptes,
                           ModeClient_t mode, int nbOperations, pid_t *pids);

/* attend la fin des clients (ou Ctrl+C, ou panne de la banque), puis arrête la banque */
int attendreFinSimulation(pid_t pidBanque, pid_t *pids, int nbClients);

/* arrête la banque (SIGTERM) et attend sa fin */
int arreterBanque(pid_t pidBanque);

#endif