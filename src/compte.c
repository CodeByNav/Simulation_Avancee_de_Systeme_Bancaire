#include "compte.h"

Compte creerCompte(Client client, double solde, char* iban, int rib, char* bic){
    Compte compte=(Compte)malloc(sizeof(Compte_t));
    compte->client=client;
    compte->iban=iban;
    compte->rib=rib;
    compte->bic=bic;
    compte->solde=solde;
    return compte;
};

void supprimerCompte(Compte compte, int rib){
    Compte tempo=compte;
    if(estVideCompte(compte)==1){
        return;
    }
    while(tempo!=NULL && tempo->rib !=rib){
        tempo=tempo->
    }
}
int estVideCompte(Compte compte);