#ifndef COMPTES_H
#define COMPTES_H

#include "commun.h"

/* création d'un compte */
Compte_t creerCompte(int idCompte, int idClient,long long solde);

/* initialisation des comptes */
int initialiserComptes(Compte_t *comptes, int nbComptes,const int *proprietaires);

/* recherche d'un compte */
Compte_t *rechercherCompte(Compte_t *comptes,int nbComptes, int idCompte);

/* somme de tous les soldes (pour le test de cohérence) */
long long soldeTotal(const Compte_t *comptes, int nbComptes);

/* affichage des comptes */
void afficherComptes(const Compte_t *comptes,int nbComptes);

#endif