#include <stdio.h>
#include <stdlib.h>

#include "../include/client.h"
#include "../include/comptes.h"

int main(void){

    int nbErreurs = 0;
    /* TEST 1 : Création des clients */
    printf("=== TEST 1 : CREATION DES CLIENTS ===\n\n");

    Client_t client1 = creerClient(1, "Dupont", "Alice");
    Client_t client2 = creerClient(2, "Martin", "Lucas");

    printf("Client %d : %s %s\n",client1.idClient, client1.nom, client1.prenom);
    printf("Client %d : %s %s\n",client2.idClient, client2.nom, client2.prenom);


    
    printf("\n=== TEST 2 : CREATION DES COMPTES ===\n\n");
    Compte_t comptes[MAX_COMPTES];
    comptes[0] = creerCompte(1, client1.idClient, SOLDE_INITIAL);
    comptes[1] = creerCompte(2, client1.idClient, 50000);
    comptes[2] = creerCompte(3, client2.idClient, 80000);

    for(int i = 0; i < 3; i++){

        printf("Compte %d | Client %d | Solde : %.2f euros\n",comptes[i].idCompte,comptes[i].idClient,comptes[i].solde / 100.0);
    }
    /* TEST 3 : Attribution des priorités */
    printf("\n=== TEST 3 : ATTRIBUTION DES PRIORITES ===\n");
    printf("Objectif : verifier la priorite de chaque operation.\n\n");

    Operation_t operations[] = {
        DEPOT,
        RETRAIT,
        TRANSFERT,
        CONSULTATION
    };

    Priorite_t prioritesAttendues[] = {
        PRIORITE_MOYENNE,
        PRIORITE_MOYENNE,
        PRIORITE_HAUTE,
        PRIORITE_BASSE
    };

    for(int i = 0; i < 4; i++){

        Priorite_t resultat = prioriteOperation(operations[i]);

        printf("Operation : %s\n", nomOperation(operations[i]));
        printf("Priorite attendue : %s\n",nomPriorite(prioritesAttendues[i]));
        printf("Priorite obtenue : %s\n",nomPriorite(resultat));

        if(resultat == prioritesAttendues[i]){
            printf("[OK] Test reussi\n\n");
        }
        else{
            printf("[ERREUR] Test echoue\n\n");
            nbErreurs++;
        }
    }
    /* TEST 4 : Opérations prédéfinies */
    printf("\n=== TEST 4 : OPERATIONS PREDEFINIES ===\n");
    printf("Objectif : verifier l'ordre des operations ""et les montants associes.\n\n");

    EtapeScenario_t scenarioAttendu[] = {
        {DEPOT,        10000},
        {RETRAIT,       5000},
        {TRANSFERT,    10000},
        {TRANSFERT,    20000},
        {CONSULTATION,     0},
        {RETRAIT,     500000},
        {TRANSFERT,   500000}
    };

    for(int i = 0; i < 7; i++){
        EtapeScenario_t etape = choisirOperation(i);
        printf("Etape %d\n", i + 1);
        printf("Attendu : %s | %.2f euros\n",nomOperation(scenarioAttendu[i].operation),scenarioAttendu[i].montant / 100.0);

        printf("Obtenu  : %s | %.2f euros\n",nomOperation(etape.operation),etape.montant / 100.0);

        if(etape.operation == scenarioAttendu[i].operation &&etape.montant == scenarioAttendu[i].montant){

            printf("[OK] Test reussi\n\n");
        }
        else{
            printf("[ERREUR] Test echoue\n\n");
            nbErreurs++;
        }
    }


    /* Bilan des vérifications automatiques */
    printf("\n=== BILAN DES TESTS AUTOMATIQUES ===\n");
    printf("Nombre de tests : 11\n");
    printf("Tests reussis : %d\n", 11 - nbErreurs);
    printf("Tests echoues : %d\n", nbErreurs);

    if(nbErreurs == 0){
        return EXIT_SUCCESS;
    }

    return EXIT_FAILURE;
}