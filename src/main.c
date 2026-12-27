#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../include/client.h"
#include "../include/comptes.h"
#include "../include/banque.h"
#include "../include/ipc.h"

int main(int argc, char *argv[]){

    /* params par defaut*/
    ModeClient_t mode = MODE_SCENARIO;
    int nbClients = 2;
    int nbOperations = 0;

    if(argc == 1){
        mode = MODE_SCENARIO;
    }
    else if(argc == 2 && strcmp(argv[1], "fixe") == 0){
        mode = MODE_SCENARIO;
    }
    else if(argc == 4 && strcmp(argv[1], "aleatoire") == 0){
        mode = MODE_ALEATOIRE;
        char *fin;
        long clients = strtol(argv[2], &fin, 10);
        if(*fin !='\0'||clients<1||clients>MAX_CLIENTS){
            printf("erreur : nombre de clients non valide\n");
            return EXIT_FAILURE;
        }
        long operations = strtol(argv[3], &fin, 10);
        if(*fin != '\0' || operations < 1 || operations > 10000){
            printf("Erreur : nombre d'operations invalide\n");
            return EXIT_FAILURE;
        }
        nbClients = (int)clients;
        nbOperations = (int)operations;
    }
    else{
        printf("Utilisation :\n");
        printf("./banque fixe\n");
        printf("./banque aleatoire nbClients nbOperations\n");
        return EXIT_FAILURE;
    }
    printf("----------------- SIMULATION BANCAIRE ------------------\n\n");
    if(mode == MODE_SCENARIO){
        printf("Mode : SCENARIO FIXE\n");
        printf("Nombre de clients : %d\n", nbClients);
        printf("Nombre d'operations Alice : %d\n",nombreEtapes(1));
        printf("Nombre d'operations Lucas : %d\n",nombreEtapes(2));
    }
    else{
        printf("Mode : ALEATOIRE\n");
        printf("Nombre de clients : %d\n", nbClients);
        printf("Nombre d'operations par client : %d\n",nbOperations);
    }
    return EXIT_SUCCESS;
}