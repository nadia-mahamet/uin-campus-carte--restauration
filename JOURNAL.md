# Journal de bord - Module Carte Campus et Restauration (sujet 3)

Equipe : Issa Boubakar Marafa Oummal-keir, Hamadou Seydou Nadiratou, Mahamet Habibou Hanounou Coulibaly Nadia

## Seance 11 - Constitution de l'equipe
- Travail realise : sujet 3 choisi, depot cree, collaboratrices invitees.
- Decisions : le socle n'est pas modifie, branches courtes, pull requests relues.
- Difficultes :
- A faire : dossier de conception.

## Suivi - 22 decembre 2026 (Nadia Mahamet Habibou Hanounou Coulibaly, responsable de livraison)
- Travail realise : depot GitHub cree (uin-campus-carte--restauration), socle
  UIN-Campus recopie sans modification, structure du module creee dans
  modules/restauration/, README du module et journal ajoutes, squelette du
  rapport prepare, collaboratrices invitees.
- Decisions : le depot d'origine melangeait le socle et un autre travail, donc
  un nouveau depot propre a ete cree a partir du socle. Une branche par tache
  (feature/montant, feature/persistance, feature/menu), pull request relue avant
  chaque fusion dans main. Le socle n'est pas modifie.
- Difficultes : authentification GitHub (il faut un token au lieu du mot de
  passe), melange initial entre le TP et le projet.
- A faire : dossier de conception a deposer par la responsable de conception
  avant la seance 12, fixer une date limite aux coequipieres pour la premiere version (seance 13).

## Seance 12 - Jalon 1 : dossier de conception
## suivi - Oummal-keir (responsable de conception)
- Travail realise : dossier de conception du module restauration,puis module code et verifie(12cas)
- Decisions : montants en  entiers FCFA,garantie forte en cas d'erreur,regle de zero,tout le code dans module/restauration sans toucher au socle
- Difficultes : prise en main de GIT en Github (token, branches,pull request),erreur de complitation sur erreurs.hpp corrigee.

## Seance 13 - Jalon 2 : version intermediaire
## Suivi - 26 décembre 2026 (Hamadou Seydou Nadiratou, responsable qualité)
- Travail réalisé : revue du module restauration ; 11 cas ajoutés au programme de vérification (23 au total) ; rapport docs/qualite.md ; compilation et exécution des 23 cas sur WSL Ubuntu avec GCC 15, sans erreur.
- Décisions : une exception inattendue est signalée comme un échec au lieu d'arrêter le programme ; l'aller-retour par fichier sera ajouté quand la persistance existera.
- Difficultés : fichier erreurs.hpp absent du dépôt et module absent du CMake racine (corrigés par l'équipe).

## Suivi du 27 décembre 2026 (Nadia Mahamet Habibou Hanounou Coulibaly, responsable de livraison)
- **Travail réalisé :**
  - Persistance CSV (sauvegarde et chargement) et programme `uin-restauration-verif-csv`
    (13 cas, dont l'aller-retour par fichier), fusionnée dans `main`.
  - Menu : sauvegarder, charger, rapport à l'écran, export pour tableur ; option
    `--donnees PREFIXE`.
  - Essais manuels : sauvegarde puis rechargement, fichier corrompu refusé avec le
    fichier et la ligne (code de retour 1).
- **Décisions :**
  - Recharger une carte en rejouant son historique, pour ne pas contourner les
    invariants de `Carte`.
  - Ne pas modifier le socle (les trois avertissements de compilation viennent de
    `app/main.cpp` du socle).
- **Difficultés :** `Carte` n'a pas de méthode pour imposer un solde ; options de la
  ligne de commande mal tapées (espaces).
- **À faire :** jeu de données d'exemple, `docs/conception.md`, rapport final, tag `v2.0`,.

## Avant la seance 14 - Jalon 3 : livraison finale
- Travail realise :  module restauration livre (classes Montant, IDCarte, Carte, MoyenRecharge, erreurs ), 23 cas de verification qui passent, rapport, journal et revue qualite ( docs/qualite.md).
- Difficultes : erreurs.hpp absent du socle (corrige avec std::runtime_error ), module absent du CMake racine ( ajoute par Nadia ), conflit Git sur JOURNAL.md

## Suivi du 27 décembre 2026

- **Travail réalisé :**
  - Persistance CSV (sauvegarde et chargement) et programme `uin-restauration-verif-csv`
    (13 cas, dont l'aller-retour par fichier), fusionnée dans `main`.
  - Menu : sauvegarder, charger, rapport à l'écran, export pour tableur ; option
    `--donnees PREFIXE`.
  - Essais manuels : sauvegarde puis rechargement, fichier corrompu refusé avec le
    fichier et la ligne (code de retour 1).
- **Décisions :**
  - Recharger une carte en rejouant son historique, pour ne pas contourner les
    invariants de `Carte`.
  - Ne pas modifier le socle (les trois avertissements de compilation viennent de
    `app/main.cpp` du socle).
- **Difficultés :** `Carte` n'a pas de méthode pour imposer un solde ; options de la
  ligne de commande mal tapées (espaces).
- **À faire :** jeu de données d'exemple, `docs/conception.md`, rapport final, tag `v2.0`,
  passage du dépôt en privé, invitation de l'enseignant.
