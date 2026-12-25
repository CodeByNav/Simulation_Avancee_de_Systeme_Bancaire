#include "client.h"
#include <stdlib.h>

Client CreerClient(char* nom,char* prenom,int age,char* email,char* telephone,char* adresse,int codePostal,char* pays){
    Client client=(Client)malloc(sizeof(Client_t));
    if(client==NULL){
        perror("allocation n'est pas réussie");
        return EXIT_FAILURE;
    }
    client->nom=nom;
    client->prenom=prenom;
    client->age=age;
    client->email=email;
    client->telephone=telephone;
    client->adresse=adresse;
    client->codePostal=codePostal;
    client->pays=pays;


}
int estVideClient(Client client){
    if(client==NULL){
        return 1;//true
    }
    return 0; //fallse
}
void supprimerClient(Client client){
    if(estVideClient(client)==0){
        free(client);
    }
}



//changement
void changerNom(Client client, char* nouveauNom){
    client->nom=nouveauNom;
}
void changerPrenom(Client client, char* nouveauPrenom){
    client->prenom=nouveauPrenom;
}
void changerAge(Client client, int nouveauAge){
    client->age=nouveauAge;
}
void changerEmail(Client client, char* nouveauEmail){
    client->email=nouveauEmail;
}
void changerTelephone(Client client, char* nouveauTelephone){
    client->telephone=nouveauTelephone;
}
void changerAdresse(Client client, char* nouveauAdresse){
    client->adresse=nouveauAdresse;
}
void changerCodePostal(Client client, int nouveauCodePostal){
    client->codePostal=nouveauCodePostal;
}
void changerPays(Client client, char* nouveauPays){
    client->pays=nouveauPays;
}
