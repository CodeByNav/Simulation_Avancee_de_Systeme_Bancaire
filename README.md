# SY40 - Simulation avancée de système bancaire

## Description

Projet réalisé dans le cadre de l'UE SY40 à l'UTBM.

L'objectif est de simuler un système bancaire permettant
à plusieurs clients d'effectuer des opérations concurrentes
tout en garantissant la cohérence des données.

## Technologies prévues

- Langage C
- Processus
- Threads POSIX
- Mémoire partagée
- Sémaphores
- Files de messages
- Signaux

## Compilation

```bash
make
```

## Exécution

Après avoir compilé le projet avec `make`, lancer les commandes depuis la racine du projet.

### Scénario fixe

```bash
./banque fixe
```

Alice effectue 8 demandes et Lucas en effectue 5. Les soldes sont affichés au début
et à la fin de la simulation. Le total attendu à la fin de ce scénario est de 3 100 €.

Pour lancer le même scénario et enregistrer la sortie dans `historique.txt` :

```bash
make run
```

### Mode aléatoire

```bash
./banque aleatoire 6 10
```

Le premier nombre indique le nombre de clients et le second le nombre d’opérations
par client. Dans cet exemple, 6 clients effectuent chacun 10 demandes, soit 60 au
total. Chaque client possède deux comptes de 1 000 € au départ.

Pendant une simulation, `Ctrl+C` permet de demander son arrêt. Le programme
principal arrête les clients et libère les ressources IPC avant de quitter.

## Tests de la partie client

```bash
make test
```

Cette commande lance les tests automatisés de la partie client. Ils vérifient
notamment le choix des comptes, la construction des requêtes, les priorités et
la réception des réponses. Le bilan s’affiche dans le terminal et la sortie
complète est enregistrée dans `historique_tests.txt`.

## Tests de la partie banque

```bash
make tests_banque
```

Cette commande compile et lance les quatre tests de la partie banque :

- `test_ipc` : plusieurs processus déposent en même temps sur un même compte protégé par un sémaphore ;
- `test_comptes` : initialisation, recherche et affichage des comptes ;
- `test_operations` : chaque opération et chaque cas d'erreur, puis des milliers de transferts croisés en parallèle (pas d'interblocage, total conservé) ;
- `test_banque` : la vraie banque et ses guichetiers reçoivent 6 000 demandes de 3 clients ; le total final des soldes est vérifié au centime près.

## Nettoyage

```bash
make clean
```

## Auteurs

- Navjit KAMAL JIT
- Fawziyya SEBOU