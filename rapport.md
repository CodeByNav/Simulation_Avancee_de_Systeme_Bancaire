
# Deux modes de simulation
Afin de vérifier le fonctionnement du système bancaire, nous avons défini un scénario qu'on a appellé "sécnario" fixe qui faitintervenir deux clients et trois comptes bancaires. Chaque client exécute une suite d'opérations comprenant des dépôts, des retraits, des consultations et des transferts.

Des transferts croisés (par ex trasnfert) entre les deux clients ont été intégrés afin de solliciter les mécanismes de synchronisation et de mettre en évidence d'éventuels problèmes d'interblocage. Des opérations dont le montant dépasse le solde disponible permettent également de vérifier la gestion des refus de transaction.

Les montants ont été choisis de manière à pouvoir déterminer à l'avance les soldes finaux attendus, indépendamment de l'ordre d'exécution des transactions concurrentes. Cette propriété nous permet de vérifier facilement la cohérence des données.

Nous avnos également mis en placeun second mode de simulation qur'on a appellé "mode aléatoir". Ce mode repose sur la sélection aléatoire d'opérations parmi un ensemble de dix possibilités qu'on a déifini au préalable. Il permet de diversifier les situations rencontrées et d'étudier le comportement du système lorsque le nombre de clients et de transactions augmente.