# UIN-Campus — Module Restauration

Gestion de la carte campus du restaurant universitaire (sujet 3) : association d'une
carte à un usager, rechargement (espèces, mobile money, virement), paiement des
repas selon le tarif, historique, plafonds, sauvegarde en CSV, export pour tableur.
Les montants sont des entiers en francs CFA. Le module étend le socle UIN-Campus sans
le modifier ; son espace de noms est `uin::restauration`.

## Équipe

- Mahamet Habibou Hanounou Coulibaly Nadia — responsable de livraison
- Hamadou Seydou Nadiratou — [rôle]
- Issaka Boubakar Marafa Oummal-keir — [rôle]

## Prérequis

- CMake 3.28 ou plus récent
- GCC 14 ou plus récent (l'application du socle utilise `<print>`, C++23)

## Construction et vérification

```
cmake -S . -B build -DCMAKE_CXX_COMPILER=g++-14
cmake --build build
./build/modules/restauration/uin-restauration-verif
./build/modules/restauration/uin-restauration-verif-csv
```

Chaque programme de vérification affiche le résultat de chaque cas (`OK` ou `ECHEC`)
et rend 0 si tous passent.

## Utilisation

```
./build/modules/restauration/uin-restauration [--aide] [--version] [--donnees PREFIXE]
```

| Option | Effet |
|---|---|
| `--aide` | affiche l'aide |
| `--version` | affiche la version |
| `--donnees PREFIXE` | charge `PREFIXE_cartes.csv` et `PREFIXE_operations.csv` au démarrage (s'ils existent) ; ils sont aussi utilisés par les choix 7 et 8 |

Menu :

| Choix | Action |
|---|---|
| 1 | Créer une carte |
| 2 | Recharger une carte |
| 3 | Payer un repas |
| 4 | Bloquer ou débloquer une carte |
| 5 | Voir une carte et son historique |
| 6 | Lister les cartes |
| 7 | Sauvegarder les cartes |
| 8 | Charger les cartes |
| 9 | Rapport des cartes |
| 10 | Exporter pour un tableur |
| 0 | Quitter |

Codes de retour : `0` succès, `1` erreur (option inconnue, fichier invalide), `2` saisie
interrompue (fin d'entrée, Ctrl+D).

## Fichiers de données

- `PREFIXE_cartes.csv` et `PREFIXE_operations.csv` : sauvegarde (séparateur « ; »).
  Un fichier invalide est refusé en entier, avec le fichier, la ligne et la cause.
- `PREFIXE_export_cartes.csv` et `PREFIXE_export_operations.csv` : export lisible dans
  un tableur (BOM UTF-8, dates lisibles en UTC).

Les jeux de données d'exemple se trouvent dans `modules/restauration/donnees/`
(données fictives uniquement).

## Organisation du code

```
modules/restauration/
  include/uincampus/restauration/   en-têtes publics (Montant, Carte, Tarif, stockage_csv...)
  src/                              implémentation
  app/main.cpp                      application console (menu)
  app/persistance_menu.hpp          sauvegarde, chargement, rapport et export du menu
  tests/verification.cpp            23 cas sur le domaine
  tests/verification_csv.cpp        13 cas sur la persistance (aller-retour, fichiers invalides)
  donnees/                          jeux de données d'exemple
```

## État du projet

Réalisé : domaine complet, menu, persistance CSV, export tableur, rapport à l'écran,
options et codes de retour. Limites : annulation d'un paiement non réalisée ; pas de
fonctionnalité avancée. Détails dans `docs/rapport.md`.
