#include <stdio.h>
#include <stdlib.h>

#include "../include/client.h"
#include "../include/comptes.h"

int main(void){
    //clients
    Client_t client1 = creerClient(1, "Dupont", "Alice");
    Client_t client2 = creerClient(2, "Martin", "Lucas");

    //comptes
    Compte_t comptes[MAX_COMPTES];

    comptes[0] = creerCompte(1, client1.idClient, SOLDE_INITIAL);
    comptes[1] = creerCompte(2, client1.idClient, 50000);
    comptes[2] = creerCompte(3, client2.idClient, 80000);

   
    printf("CLIENTS :\n");

    printf("%d : %s %s\n",client1.idClient, client1.nom, client1.prenom);

    printf("%d : %s %s\n",client2.idClient, client2.nom, client2.prenom);

    // Affichage des comptes
    printf("\nCOMPTES : \n");

    for(int i = 0; i < 3; i++){
        printf("Compte %d | Client %d | Solde : %.2f euros\n",comptes[i].idCompte,comptes[i].idClient,comptes[i].solde / 100.0);
    }

    printf("\n=== TEST DES PRIORITES ===\n");

    printf("Depot : %d\n", prioriteOperation(DEPOT));
    printf("Retrait : %d\n", prioriteOperation(RETRAIT));
    printf("Transfert : %d\n", prioriteOperation(TRANSFERT));
    printf("Consultation : %d\n", prioriteOperation(CONSULTATION));
    return EXIT_SUCCESS;
}