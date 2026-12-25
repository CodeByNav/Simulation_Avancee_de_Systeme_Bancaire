#ifndef OPERATIONS_H
#define OPERATIONS_H

#include "commun.h"

Statut_t deposer(Compte_t *comptes, int nbComptes,int idSemaphores,const Requete_t *requete,long long *solde);

Statut_t retirer(Compte_t *comptes, int nbComptes,int idSemaphores,const Requete_t *requete,long long *solde);

Statut_t transferer(Compte_t *comptes, int nbComptes,int idSemaphores,const Requete_t *requete,long long *solde);

Statut_t consulter(Compte_t *comptes, int nbComptes,int idSemaphores,const Requete_t *requete,long long *solde);

#endif