#include "../include/comptes.h"

Compte_t creerCompte(int idCompte, int idClient, long long solde){
    Compte_t compte;
    compte.idCompte = idCompte;
    compte.idClient = idClient;
    compte.solde = solde;
    return compte;
}