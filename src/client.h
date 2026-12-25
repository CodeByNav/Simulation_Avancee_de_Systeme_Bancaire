#ifndef CLIENT_H

#include <stdio.h>
#include <stdlib.h>



typedef struct elt_client{
    char* nom;
    char* prenom;
    int age;
    char* email;
    char* telephone;
    char* adresse;
    int codePostal;
    char* pays;
    
}Client_t;

typedef Client_t* Client;

//création
Client CreerClient(char* nom,char* prenom,int age,char* email,char* telephone,char* adresse,int codePostal,char* pays);
int estVideClient(Client client);
void supprimerClient(Client client);



//changement
void changerNom(Client client, char* nouveauNom);
void changerPrenom(Client client, char* nouveauPrenom);
void changerAge(Client client, int nouveauAge);
void changerEmail(Client client, char* nouveauEmail);
void changerTelephone(Client client, char* nouveauTelephone);
void changerAdresse(Client client, char* nouveauAdresse);
void changerCodePostal(Client client, int nouveauCodePostal);
void changerPays(Client client, char* nouveauPays);




#endif