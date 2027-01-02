#ifndef BANQUE_H
#define BANQUE_H

#include "commun.h"

/*
 * Point d'entrée du processus banque (appelé dans le fils créé par fork).
 * Crée NB_WORKERS threads guichetiers qui lisent les requêtes par priorité,
 * exécutent les opérations et répondent aux clients.
 * S'arrête proprement à la réception de SIGTERM ou SIGINT.
 * Retourne 0 si tout s'est bien passé, -1 en cas d'erreur.
 */
int lancerBanque(IPC_t ipc, Compte_t *comptes, int nbComptes);

#endif