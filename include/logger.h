#ifndef LOGGER_H
#define LOGGER_H

#include "commun.h"

/* envoi d'une transaction au logger */
int envoyerAuLogger(int fdEcriture,const Requete_t *requete,const Reponse_t *reponse);

/* lancement du processus logger */
int lancerLogger(int fdLecture);

#endif