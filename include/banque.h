#ifndef BANQUE_H
#define BANQUE_H

#include "commun.h"

int lancerBanque(IPC_t ipc, Compte_t *comptes, int nbComptes, int fdEcriture);

#endif