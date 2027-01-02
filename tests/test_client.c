#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/msg.h>
#include <sys/wait.h>
#include <errno.h>
#include <poll.h>

#include "../include/client.h"
#include "../include/comptes.h"


/* TEST 12 : communication avec deux clients */

int testerDeuxClients(void){

    int file = msgget(CLE_IPC, IPC_CREAT | DROITS_IPC);

    if(file == -1){
        perror("Erreur creation de la file");
        return 0;
    }

    pid_t fils[2];

    int comptesTest[] = {1, 3};
    long long soldes[] = {100000, 80000};

    int crees = 0;
    int ok = 1;

    Requete_t demandes[2];

    fflush(stdout);

    /* création des deux processus clients */
    for(int i = 0; i < 2; i++){

        fils[i] = fork();

        if(fils[i] == -1){
            perror("Erreur fork");
            ok = 0;
            break;
        }

        /* processus fils */
        if(fils[i] == 0){
            /*évite que le test reste bloqué si aucune réponse n'arrive*/
            alarm(5);

            Requete_t requete;
            Reponse_t reponse;

            /* construction d'une consultation */
            requete.mtype = PRIORITE_BASSE;
            requete.pidClient = getpid();
            requete.idClient = i + 1;
            requete.operation = CONSULTATION;
            requete.idCompteSource = comptesTest[i];
            requete.idCompteDestination = -1;
            requete.montant = 0;

            /* envoi de la requête */
            if(envoyerRequete(file, &requete) == -1){
                _exit(EXIT_FAILURE);
            }

            /* réception de la réponse */
            if(recevoirReponse(file, &reponse) == -1){
                _exit(EXIT_FAILURE);
            }

            printf("Client %d | PID %d | Solde %.2f euros\n",
                   i + 1, getpid(), reponse.solde / 100.0);

            fflush(stdout);

            /* vérification de la réponse */
            if(reponse.mtype == TYPE_REPONSE(getpid()) &&
               reponse.statut == SUCCES &&
               reponse.solde == soldes[i]){

                _exit(EXIT_SUCCESS);
            }

            _exit(EXIT_FAILURE);
        }

        crees++;
    }

    /* processus père : réception des requêtes */

    int recus = 0;

    for(int essai = 0; ok && recus < 2 && essai < 300; essai++){

        Requete_t *requete = &demandes[recus];

        ssize_t taille = msgrcv(
            file,
            requete,
            TAILLE_REQUETE,
            PRIORITE_BASSE,
            IPC_NOWAIT
        );

        if(taille == -1 && errno == ENOMSG){
            poll(NULL, 0, 10);
            continue;
        }

        if(taille != (ssize_t)TAILLE_REQUETE){
            ok = 0;
            break;
        }

        /* retrouver le client correspondant au PID */
        int i;

        if(requete->pidClient == fils[0]){
            i = 0;
        }
        else{
            i = 1;
        }

        /* vérification de la requête */
        if(requete->pidClient != fils[i] ||
           requete->idClient != i + 1 ||
           requete->operation != CONSULTATION ||
           requete->idCompteSource != comptesTest[i]){

            ok = 0;
            break;
        }

        /* vérifier que les deux clients sont différents */
        if(recus == 1 &&
           requete->pidClient == demandes[0].pidClient){

            ok = 0;
            break;
        }

        recus++;
    }

    if(recus != 2){
        ok = 0;
    }

    /*on envoie les réponses dans l'ordre inverse pour vérifier que chaque client récupère bien la sienne grâce à son PID*/
    for(int j = 1; ok && j >= 0; j--){

        int i = demandes[j].idClient - 1;

        Reponse_t reponse;

        reponse.mtype = TYPE_REPONSE(fils[i]);
        reponse.statut = SUCCES;
        reponse.solde = soldes[i];

        if(msgsnd(file, &reponse,
                  TAILLE_REPONSE, IPC_NOWAIT) == -1){

            perror("Erreur envoi de la reponse");
            ok = 0;
        }
    }

    /* attendre la terminaison des clients */
    for(int i = 0; i < crees; i++){

        int statut;

        if(waitpid(fils[i], &statut, 0) == -1 ||
           !WIFEXITED(statut) ||
           WEXITSTATUS(statut) != EXIT_SUCCESS){

            ok = 0;
        }
    }

    /* suppression de la file */
    if(msgctl(file, IPC_RMID, NULL) == -1){
        perror("Erreur suppression de la file");
        ok = 0;
    }

    return ok;
}

/* TEST 13 : vérification des scénarios fixes */

int testerScenariosFixes(void){

    int attenduAlice[] = {0, 1, 2, 5, 6, 7, 8, 9};
    int attenduLucas[] = {0, 3, 1, 6, 9};

    /* vérification du nombre d'étapes */
    if(nombreEtapes(1) != 8 || nombreEtapes(2) != 5){
        printf("[ERREUR] Nombre d'etapes incorrect\n");
        return 0;
    }

    /* scénario d'Alice */
    printf("--- Scenario Alice ---\n");

    for(int i = 0; i < 8; i++){

        int indice = indiceFixe(1, i);

        if(indice != attenduAlice[i]){
            printf("[ERREUR] Indice incorrect\n");
            return 0;
        }

        EtapeScenario_t etape = choisirOperation(indice);

        printf("Etape %d : %s | %.2f euros | %s\n",
               i + 1,
               nomOperation(etape.operation),
               etape.montant / 100.0,
               nomTypeTransfert(etape.typeTransfert));
    }

    /* scénario de Lucas */
    printf("\n--- Scenario Lucas ---\n");

    for(int i = 0; i < 5; i++){

        int indice = indiceFixe(2, i);

        if(indice != attenduLucas[i]){
            printf("[ERREUR] Indice incorrect\n");
            return 0;
        }

        EtapeScenario_t etape = choisirOperation(indice);

        printf("Etape %d : %s | %.2f euros | %s\n",
               i + 1,
               nomOperation(etape.operation),
               etape.montant / 100.0,
               nomTypeTransfert(etape.typeTransfert));
    }

    /* vérification des cas invalides */
    if(nombreEtapes(99) != -1 ||
       indiceFixe(1, 8) != -1 ||
       indiceFixe(2, 5) != -1 ||
       indiceFixe(1, -1) != -1){

        printf("[ERREUR] Gestion des indices invalides\n");
        return 0;
    }

    return 1;
}
/* TEST 14 : sélection aléatoire des opérations */

int testerModeAleatoire(const Compte_t *comptes,int nbComptes){
    /*on répète le tirage pour vérifier que les opérations choisies sont bien possibles*/
    int nbTirages = 1000;

    /* graine fixe pour reproduire les tests */
    srand(42);

    for(int idClient = 1; idClient <= 2; idClient++){

        int occurrences[10] = {0};

        printf("--- Client %d ---\n", idClient);

        for(int i = 0; i < nbTirages; i++){

            int indice = choisirIndiceAleatoire(
                comptes,
                nbComptes,
                idClient
            );

            /* vérification des bornes */
            if(indice < 0 || indice >= 10){
                printf("[ERREUR] Indice invalide\n");
                return 0;
            }

            EtapeScenario_t etape = choisirOperation(indice);

            /* Lucas possède un seul compte */
            if(idClient == 2 &&
               etape.typeTransfert == INTERNE){

                printf("[ERREUR] Transfert interne impossible\n");
                return 0;
            }

            /* vérifier la construction de la requête */
            Requete_t requete;

            if(construireRequeteScenario(&requete,
                                         idClient,
                                         comptes,
                                         nbComptes,
                                         indice) == -1){

                printf("[ERREUR] Construction impossible\n");
                return 0;
            }

            occurrences[indice]++;
        }

        /* affichage des statistiques */
        for(int j = 0; j < 10; j++){

            EtapeScenario_t etape = choisirOperation(j);

            printf("%s | %.2f euros | %s : %d fois\n",
                   nomOperation(etape.operation),
                   etape.montant / 100.0,
                   nomTypeTransfert(etape.typeTransfert),
                   occurrences[j]);
        }

        printf("\n");
    }

    /* client inexistant */
    if(choisirIndiceAleatoire(comptes, nbComptes, 99) != -1){
        printf("[ERREUR] Client inexistant accepte\n");
        return 0;
    }

    return 1;
}


int main(void){
    

    int nbErreurs = 0;
int nbTests = 0;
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
        nbTests++;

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
    {DEPOT,        10000,  AUCUN},
    {RETRAIT,       5000,  AUCUN},
    {TRANSFERT,    10000,  INTERNE},
    {TRANSFERT,    10000,  EXTERNE},
    {TRANSFERT,    20000,  INTERNE},
    {TRANSFERT,    20000,  EXTERNE},
    {CONSULTATION,     0,  AUCUN},
    {RETRAIT,     500000,  AUCUN},
    {TRANSFERT,   500000,  INTERNE},
    {TRANSFERT,   500000,  EXTERNE}
};

int nbEtapes = sizeof(scenarioAttendu) / sizeof(scenarioAttendu[0]);

    for(int i = 0; i < nbEtapes; i++){
        EtapeScenario_t etape = choisirOperation(i);
        printf("Etape %d\n", i + 1);
        printf("Attendu : %s | %.2f euros | %s\n",nomOperation(scenarioAttendu[i].operation),scenarioAttendu[i].montant / 100.0,nomTypeTransfert(scenarioAttendu[i].typeTransfert));

printf("Obtenu  : %s | %.2f euros | %s\n",nomOperation(etape.operation),etape.montant / 100.0,nomTypeTransfert(etape.typeTransfert));
        if(etape.operation == scenarioAttendu[i].operation && etape.montant == scenarioAttendu[i].montant && etape.typeTransfert == scenarioAttendu[i].typeTransfert){

            printf("[OK] Test reussi\n\n");
        }
        else{
            printf("[ERREUR] Test echoue\n\n");
            nbErreurs++;
        }
        nbTests++;
    }

    /* TEST 5 : Selection du compte source */

printf("\n=== TEST 5 : SELECTION DU COMPTE SOURCE ===\n");

printf("Objectif : verifier que le compte selectionne "
       "appartient au client.\n\n");

int clientsTest[] = {1, 2, 99};
int comptesAttendus[] = {1, 3, -1};

for(int i = 0; i < 3; i++){

    int resultat = choisirCompteSource(comptes, 3, clientsTest[i]);

    printf("Client recherche : %d\n", clientsTest[i]);
    printf("Compte attendu : %d\n", comptesAttendus[i]);
    printf("Compte obtenu : %d\n", resultat);

    if(resultat == comptesAttendus[i]){
        printf("[OK] Test reussi\n\n");
    }
    else{
        printf("[ERREUR] Test echoue\n\n");
        nbErreurs++;
    }
    nbTests++;
}


/* TEST 6 : Selection du compte destination */

printf("\n=== TEST 6 : SELECTION DU COMPTE DESTINATION ===\n");

printf("Objectif : verifier la selection du compte "
       "destination selon le type de transfert.\n\n");

int clientsTransfert[] = {1, 1, 2, 2};

int comptesSource[] = {1, 1, 3, 3};

TypeTransfert_t typesTransfert[] = {
    INTERNE,
    EXTERNE,
    INTERNE,
    EXTERNE
};

int destinationsAttendues[] = {2, 3, -1, 1};

for(int i = 0; i < 4; i++){

    int resultat = choisirCompteDestination(
        comptes,
        3,
        clientsTransfert[i],
        comptesSource[i],
        typesTransfert[i]
    );

    printf("Client : %d\n", clientsTransfert[i]);
    printf("Compte source : %d\n", comptesSource[i]);

    printf("Type de transfert : %s\n",nomTypeTransfert(typesTransfert[i]));
    printf("Destination attendue : %d\n",destinationsAttendues[i]);

    printf("Destination obtenue : %d\n", resultat);

    if(resultat == destinationsAttendues[i]){
        printf("[OK] Test reussi\n\n");
    }
    else{
        printf("[ERREUR] Test echoue\n\n");
        nbErreurs++;
    }
    nbTests++;
}

/* TEST 7 : Construction des requetes */

printf("\n=== TEST 7 : CONSTRUCTION DES REQUETES ===\n");

printf("Objectif : verifier les requetes du client Alice.\n\n");

int destinationsScenario[] = {
    -1, // depot
    -1, // retrait
     2, // transfert interne 100
     3, // transfert externe 100
     2, // transfert interne 200
     3, // transfert externe 200
    -1, // consultation
    -1, // retrait 5000
     2, // transfert interne 5000
     3  // transfert externe 5000
};
for(int i = 0;i< nbEtapes; i++){
 nbTests++;

    Requete_t requete;
    int resultat = construireRequeteScenario(
        &requete,
        client1.idClient,
        comptes,
        3,
        i
    );

    printf("Etape %d\n", i + 1);

    if(resultat == -1){
        printf("[ERREUR] Construction impossible\n\n");
        nbErreurs++;
        continue;
    }

    printf("PID du client : %d\n", requete.pidClient);
    printf("Identifiant client : %d\n", requete.idClient);
    printf("Operation : %s\n", nomOperation(requete.operation));
    printf("Montant : %.2f euros\n", requete.montant / 100.0);
    printf("Compte source : %d\n", requete.idCompteSource);
    printf("Compte destination : %d\n", requete.idCompteDestination);
    printf("Priorite : %ld\n", requete.mtype);

    if(requete.pidClient == getpid() &&
       requete.idClient == client1.idClient &&
       requete.operation == scenarioAttendu[i].operation &&
       requete.montant == scenarioAttendu[i].montant &&
       requete.idCompteSource == 1 &&
       requete.idCompteDestination == destinationsScenario[i] &&
       requete.mtype == prioriteOperation(scenarioAttendu[i].operation)){

        printf("[OK] Requete correctement construite\n\n");
    }
    else{
        printf("[ERREUR] Requete incorrecte\n\n");
        nbErreurs++;
    }
}

/* TEST 8 : Envoi d'une requête */

printf("\n=== TEST 8 : ENVOI D'UNE REQUETE ===\n");
printf("Objectif : verifier la transmission d'une requete "
       "dans une file de messages.\n\n");

nbTests++;

/* création d'une file temporaire */
int idFile = msgget(CLE_IPC, IPC_CREAT | DROITS_IPC);

if(idFile == -1){
    perror("Erreur creation de la file");
    return EXIT_FAILURE;
}

Requete_t requeteEnvoyee;
Requete_t requeteRecue;

/* construction de la requête */
int resultat = construireRequeteScenario(
    &requeteEnvoyee,
    client1.idClient,
    comptes,
    3,
    2
);

/* envoi de la requête */
if(resultat == -1){
    printf("[ERREUR] Construction impossible\n");
    nbErreurs++;
}
else if(envoyerRequete(idFile, &requeteEnvoyee) == -1){
    printf("[ERREUR] Envoi impossible\n");
    nbErreurs++;
}
else{
    /* simulation de la réception par la banque */
    ssize_t taille = msgrcv(
        idFile,
        &requeteRecue,
        TAILLE_REQUETE,
        PRIORITE_HAUTE,
        IPC_NOWAIT
    );

    if(taille == -1){
        perror("Erreur reception de la requete");
        nbErreurs++;
    }
    else if(taille != (ssize_t)TAILLE_REQUETE){
        printf("[ERREUR] Taille incorrecte\n");
        nbErreurs++;
    }
    else{
        printf("Operation envoyee : %s\n",nomOperation(requeteEnvoyee.operation));

        printf("Operation recue : %s\n",nomOperation(requeteRecue.operation));

        printf("Montant envoye : %.2f euros\n",requeteEnvoyee.montant / 100.0);

        printf("Montant recu : %.2f euros\n",requeteRecue.montant / 100.0);

        if(requeteEnvoyee.pidClient == requeteRecue.pidClient &&
           requeteEnvoyee.idClient == requeteRecue.idClient &&
           requeteEnvoyee.operation == requeteRecue.operation &&
           requeteEnvoyee.montant == requeteRecue.montant &&
           requeteEnvoyee.idCompteSource == requeteRecue.idCompteSource &&
           requeteEnvoyee.idCompteDestination == requeteRecue.idCompteDestination &&
           requeteEnvoyee.mtype == requeteRecue.mtype){

            printf("[OK] Requete correctement transmise\n\n");
        }
        else{
            printf("[ERREUR] Donnees differentes\n\n");
            nbErreurs++;
        }
    }
}

/* suppression de la file temporaire */
if(msgctl(idFile, IPC_RMID, NULL) == -1){
    perror("Erreur suppression de la file");
    return EXIT_FAILURE;
}
/* TEST 9 : Reception d'une reponse */

printf("\n=== TEST 9 : RECEPTION D'UNE REPONSE ===\n");
printf("Objectif : verifier la reception de la bonne reponse.\n\n");

nbTests++;

/* création d'une file temporaire */
idFile = msgget(CLE_IPC, IPC_CREAT | DROITS_IPC);

if(idFile == -1){
    perror("Erreur creation de la file");
    return EXIT_FAILURE;
}

/* réponse destinée à un autre client */
Reponse_t autreReponse;

autreReponse.mtype = TYPE_REPONSE(getpid()) + 1;
autreReponse.statut = SOLDE_INSUFFISANT;
autreReponse.solde = 80000;

/* réponse destinée au client actuel */
Reponse_t reponseEnvoyee;

reponseEnvoyee.mtype = TYPE_REPONSE(getpid());
reponseEnvoyee.statut = SUCCES;
reponseEnvoyee.solde = 90000;

Reponse_t reponseRecue;

/* simulation de la banque */
if(msgsnd(idFile, &autreReponse, TAILLE_REPONSE, 0) == -1){
    perror("Erreur envoi autre reponse");
    nbErreurs++;
}
else if(msgsnd(idFile, &reponseEnvoyee, TAILLE_REPONSE, 0) == -1){
    perror("Erreur envoi reponse");
    nbErreurs++;
}
else if(recevoirReponse(idFile, &reponseRecue) == -1){
    printf("[ERREUR] Reception impossible\n");
    nbErreurs++;
}
else{
    printf("PID du client : %d\n", getpid());

    printf("Type attendu : %ld\n", reponseEnvoyee.mtype);
    printf("Type obtenu : %ld\n", reponseRecue.mtype);

    printf("Statut attendu : %d\n", reponseEnvoyee.statut);
    printf("Statut obtenu : %d\n", reponseRecue.statut);

    printf("Solde attendu : %.2f euros\n",
           reponseEnvoyee.solde / 100.0);

    printf("Solde obtenu : %.2f euros\n",
           reponseRecue.solde / 100.0);

    if(reponseRecue.mtype == reponseEnvoyee.mtype &&
       reponseRecue.statut == reponseEnvoyee.statut &&
       reponseRecue.solde == reponseEnvoyee.solde){

        printf("[OK] Reponse correctement recue\n\n");
    }
    else{
        printf("[ERREUR] Reponse incorrecte\n\n");
        nbErreurs++;
    }
}

/* suppression de la file temporaire */
if(msgctl(idFile, IPC_RMID, NULL) == -1){
    perror("Erreur suppression de la file");
    return EXIT_FAILURE;
}

/* TEST 10 : Communication entre deux processus */

printf("\n=== TEST 10 : COMMUNICATION CLIENT BANQUE ===\n");
printf("Objectif : verifier la communication entre " "le processus client et le processus banque.\n\n");

nbTests++;

/* création de la file */
idFile = msgget(CLE_IPC, IPC_CREAT | DROITS_IPC);

if(idFile == -1){
    perror("Erreur creation de la file");
    return EXIT_FAILURE;
}

/* vider le tampon d'affichage avant fork */
fflush(stdout);

/* création du processus client */
pid_t pid = fork();

if(pid == -1){
    perror("Erreur fork");
    msgctl(idFile, IPC_RMID, NULL);
    return EXIT_FAILURE;
}

/* processus fils : client */
if(pid == 0){

    /* protection contre un blocage du test */
    alarm(5);

    printf("CLIENT : PID = %d\n", getpid());

    int resultatClient = lancerClient(client1,idFile,comptes,3,MODE_SCENARIO,1
    );

    fflush(stdout);

    if(resultatClient == -1){
        _exit(EXIT_FAILURE);
    }

    _exit(EXIT_SUCCESS);
}

/* processus père : simulation de la banque */

printf("BANQUE : PID = %d\n", getpid());

Requete_t demande;
ssize_t taille = -1;

/* attendre la requête pendant environ 3 secondes maximum */
for(int essai = 0; essai < 300; essai++){

    taille = msgrcv(idFile, &demande,TAILLE_REQUETE,-PRIORITE_BASSE,IPC_NOWAIT);

    if(taille != -1 || errno != ENOMSG){
        break;
    }

    poll(NULL, 0, 10);
}

/* vérification de la requête */
int ok = 0;

if(taille == (ssize_t)TAILLE_REQUETE &&
   demande.pidClient == pid &&
   demande.idClient == client1.idClient &&
   demande.operation == DEPOT &&
   demande.montant == 10000 &&
   demande.idCompteSource == 1 &&
   demande.idCompteDestination == -1 &&
   demande.mtype == PRIORITE_MOYENNE){

    printf("BANQUE : Requete correctement recue\n");
    printf("Operation : %s\n", nomOperation(demande.operation));
    printf("Montant : %.2f euros\n", demande.montant / 100.0);

    /* simulation de la réponse bancaire */
    Reponse_t reponse;

    reponse.mtype = TYPE_REPONSE(demande.pidClient);
    reponse.statut = SUCCES;
    reponse.solde = 110000;

    if(msgsnd(idFile, &reponse,TAILLE_REPONSE, IPC_NOWAIT) == -1){

        perror("Erreur envoi de la reponse");
    }
    else{
        ok = 1;
    }
}
else{
    printf("[ERREUR] Requete incorrecte ou absente\n");
}

/* attendre la terminaison du fils */
int statut;

if(waitpid(pid, &statut, 0) == -1 ||
   !WIFEXITED(statut) ||
   WEXITSTATUS(statut) != EXIT_SUCCESS){

    ok = 0;
}

/* vérification du test */
if(ok){
    printf("[OK] Communication client banque reussie\n\n");
}
else{
    printf("[ERREUR] Communication echouee\n\n");
    nbErreurs++;
}

/* suppression de la file */
if(msgctl(idFile, IPC_RMID, NULL) == -1){
    perror("Erreur suppression de la file");
    return EXIT_FAILURE;
}

/* TEST 11 : Respect des priorités */

printf("\n=== TEST 11 : RESPECT DES PRIORITES ===\n");
printf("Objectif : verifier l'ordre de reception "
       "des requetes selon leur priorite.\n\n");

nbTests++;

idFile = msgget(CLE_IPC, IPC_CREAT | DROITS_IPC);

if(idFile == -1){
    perror("Erreur creation de la file");
    return EXIT_FAILURE;
}

/* indices des opérations dans le scénario */
int ordreEnvoi[] = {6, 0, 2, 1};

Operation_t ordreAttendu[] = {
    TRANSFERT,
    DEPOT,
    RETRAIT,
    CONSULTATION
};

int testPriorite = 1;

/* envoi des quatre requêtes */
printf("--- Ordre d'envoi ---\n");

for(int i = 0; i < 4; i++){

    Requete_t requete;

    if(construireRequeteScenario(&requete,
                                 client1.idClient,
                                 comptes,
                                 3,
                                 ordreEnvoi[i]) == -1){

        printf("[ERREUR] Construction impossible\n");
        testPriorite = 0;
        break;
    }

    if(envoyerRequete(idFile, &requete) == -1){
        testPriorite = 0;
        break;
    }

    printf("%d. %s | Priorite : %ld\n",
           i + 1,
           nomOperation(requete.operation),
           requete.mtype);
}

/* réception selon les priorités */
printf("\n--- Ordre de reception ---\n");

if(testPriorite){

    for(int i = 0; i < 4; i++){

        Requete_t requete;

        ssize_t tailleRecue = msgrcv(
            idFile,
            &requete,
            TAILLE_REQUETE,
            -PRIORITE_BASSE,
            IPC_NOWAIT
        );

        if(tailleRecue == -1){
            perror("Erreur reception");
            testPriorite = 0;
            break;
        }

        if(tailleRecue != (ssize_t)TAILLE_REQUETE){
            printf("[ERREUR] Taille incorrecte\n");
            testPriorite = 0;
            break;
        }

        printf("Etape %d\n", i + 1);

        printf("Attendu : %s\n",
               nomOperation(ordreAttendu[i]));

        printf("Obtenu : %s\n",
               nomOperation(requete.operation));

        printf("Priorite : %ld\n\n", requete.mtype);

        if(requete.operation != ordreAttendu[i]){
            testPriorite = 0;
        }
    }
}

if(testPriorite){
    printf("[OK] Priorites respectees\n\n");
}
else{
    printf("[ERREUR] Priorites non respectees\n\n");
    nbErreurs++;
}

/* suppression de la file */
if(msgctl(idFile, IPC_RMID, NULL) == -1){
    perror("Erreur suppression de la file");
    return EXIT_FAILURE;
}


/* TEST 12 : Plusieurs clients simultanes */

printf("\n=== TEST 12 : PLUSIEURS CLIENTS SIMULTANES ===\n");

printf("Objectif : verifier que chaque client "
       "recoit sa propre reponse.\n\n");

nbTests++;

if(testerDeuxClients()){
    printf("[OK] Chaque client a recu sa propre reponse\n\n");
}
else{
    printf("[ERREUR] Communication incorrecte\n\n");
    nbErreurs++;
}

/* TEST 13 : Scénarios fixes */

printf("\n=== TEST 13 : SCENARIOS FIXES ===\n");

printf("Objectif : verifier les scenarios "
       "predefinis des deux clients.\n\n");

nbTests++;

if(testerScenariosFixes()){
    printf("\n[OK] Scenarios fixes corrects\n\n");
}
else{
    printf("[ERREUR] Scenarios incorrects\n\n");
    nbErreurs++;
}


/* TEST 14 : Mode aléatoire */

printf("\n=== TEST 14 : MODE ALEATOIRE ===\n");

printf("Objectif : verifier les operations possibles "
       "pour chaque client sur 1000 tirages.\n\n");

nbTests++;

if(testerModeAleatoire(comptes, 3)){
    printf("[OK] Selection aleatoire correcte\n\n");
}
else{
    printf("[ERREUR] Selection aleatoire incorrecte\n\n");
    nbErreurs++;
}







    /* Bilan des vérifications automatiques */
    printf("\n=== BILAN DES TESTS AUTOMATIQUES ===\n");
    printf("Nombre de tests : %d\n", nbTests);
    printf("Tests reussis : %d\n", nbTests - nbErreurs);
    printf("Tests echoues : %d\n", nbErreurs);
    if(nbErreurs == 0){
        return EXIT_SUCCESS;
    }

    return EXIT_FAILURE;
}