#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../include/client.h"
#include "../include/comptes.h"
#include "../include/banque.h"
#include "../include/ipc.h"
#include "../include/processus.h"



int main(int argc, char *argv[]){
    if (installerSignaux() == -1) {
        return EXIT_FAILURE;
    }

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
    /*On init comptes du scénario fixe et aléatoires*/
    int proprietaires[MAX_COMPTES];
    int nbComptes;

    if (mode == MODE_SCENARIO) {
        nbComptes = 3;
        proprietaires[0] = 1;/*premier compte d'Alice */
        proprietaires[1] = 1;/*deuxième compte d'Alice */
        proprietaires[2] = 2;/*premier compte d'Lucas */
    }
    else {
        nbComptes = 0;
        for (int idClient = 1; idClient <= nbClients; idClient++) {
            /*1er compte du client*/
            proprietaires[nbComptes] = idClient;
            nbComptes++;
        
            /*2e compte du même client*/
            proprietaires[nbComptes] = idClient;
            nbComptes++;
        }
    }

    IPC_t ipc;
    ipc.idFile = -1;
    ipc.idMemoire = -1;
    ipc.idSemaphores = -1;

    /*creation des ressources IPC */
    ipc.idFile = creerFileMessages();
    if (ipc.idFile == -1) {
        return EXIT_FAILURE;//si jamais file pas crée
    }

    ipc.idMemoire = creerMemoirePartagee(nbComptes);
    if (ipc.idMemoire == -1) {
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }

    ipc.idSemaphores = creerSemaphores(nbComptes);
    if (ipc.idSemaphores == -1) {
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }

    /* aattacher la mémoire pour accéder au tableau des comptes*/
    Compte_t *comptes = attacherMemoire(ipc.idMemoire);
    if (comptes == NULL) {
        nettoyerIPC(&ipc);
        return EXIT_FAILURE;
    }

    /*init et afficher les comptes*/
    if (initialiserComptes(comptes, nbComptes, proprietaires) == -1) {
        detacherMemoire(comptes);//en cas d'erreurs
        nettoyerIPC(&ipc);//en cas d'erreurs
        return EXIT_FAILURE;
    }

    afficherComptes(comptes, nbComptes);
    /* preparer clients */
    Client_t clients[MAX_CLIENTS];

    if (mode == MODE_SCENARIO) {
        clients[0] = creerClient(1, "Dupont", "Alice");
        clients[1] = creerClient(2, "Martin", "Lucas");
    } else {
        for (int i = 0; i < nbClients; i++) {
            clients[i] = creerClient(i + 1, "Client", "");
        }
    }

    /* lancer la banque */
    int resultat = EXIT_SUCCESS;
    pid_t pids[MAX_CLIENTS];
    pid_t pidBanque = lancerProcessusBanque(ipc, comptes, nbComptes);

    if (pidBanque == -1) {
        resultat = EXIT_FAILURE;
    } else {
        /*lancer les clients et mémoriser leurs PID dans pids*/
        int nbLances = lancerProcessusClients(clients, nbClients, ipc.idFile,comptes, nbComptes, mode,nbOperations, pids);
        if (nbLances != nbClients) {
            resultat = EXIT_FAILURE;
        }
        /*attendre les clients lancés, puis arrêter la banque */
        if (attendreFinSimulation(pidBanque, pids, nbLances) == -1) {
            resultat = EXIT_FAILURE;
        }
        if (resultat == EXIT_SUCCESS) {
            printf("\nSoldes finaux\n");
            afficherComptes(comptes, nbComptes);
        }
    }
    if (detacherMemoire(comptes) == -1) {
        resultat = EXIT_FAILURE;
    }
    if (nettoyerIPC(&ipc) == -1) {
        resultat = EXIT_FAILURE;
    }

    return resultat;
}