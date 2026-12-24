# Qualité du module restauration (sujet 3)

Responsable qualité : Hamadou Seydou Nadiratou. Niveau visé : **base** (section 0 du cahier des charges).
Revue du 23 décembre 2026, faite sur la branche `main` (commit « Merge pull request #3 »).

## 1. Ce qui est vérifié

Le programme `modules/restauration/tests/verification.cpp` exécute **23 cas** et renvoie 0 si tous passent.

| Famille | Cas |
|---|---|
| Paiement (RES-03) | solde égal au prix, solde insuffisant (solde et historique inchangés), carte bloquée puis débloquée, tarifs étudiant, personnel et visiteur, `payer` renvoie le prix débité |
| Plafonds (RES-05) | solde maximal atteint exactement puis dépassé d'un franc, 3e repas du jour refusé, quota remis à zéro le lendemain, plafonds invalides |
| Recharge (RES-02) | espèces, mobile money, virement ; numéro de mobile non numérique refusé ; recharge sans moyen de paiement refusée ; carte bloquée rechargeable |
| Historique (RES-04) | opérations enregistrées dans l'ordre ; invariant « solde = recharges − paiements » ; moyen mémorisé pour les recharges |
| Invariants des types | montant négatif refusé, soustraction négative refusée, identifiant vide refusé, carte étudiant sans titulaire refusée, carte visiteur avec titulaire refusée |

Une exception inattendue dans un cas est maintenant signalée (`ECHEC  exception inattendue`) et le code de retour vaut 1, au lieu d'arrêter le programme brutalement.

## 2. Résultats de la revue

Compilation du module avec `-Wall -Wextra -Wpedantic -Wshadow -Wconversion` et ASan + UBSan (GCC 13) : **aucun avertissement, aucun rapport de sanitizer**, 23 cas sur 23. Contrôle par mutation : trois défauts introduits volontairement dans `carte.cpp` (plafond de solde, quota de repas, carte bloquée) sont tous détectés.

## 3. Points bloquants à traiter

1. **`uincampus/erreurs.hpp` est absent du dépôt.** Le module (`erreurs.hpp`, `app/main.cpp`) inclut ce fichier pour `uin::ErreurUIN` et `uin::SaisieInterrompue`, mais `include/uincampus/` ne le contient pas : le module ne compile pas à partir du dépôt. À vérifier avec la personne qui a écrit le module : le fichier est peut-être présent sur son ordinateur sans avoir été ajouté (`git status`). Si c'est un fichier du socle de l'enseignant, il doit être recopié tel quel ; sinon, demande de modification du socle (annexe D).
2. **Le module n'est pas dans le CMake racine.** Il manque `add_subdirectory(modules/restauration)` à la fin de `CMakeLists.txt` (prévu par la section 6.1 du cahier des charges). Sans cette ligne, les cibles `uin-restauration` et `uin-restauration-verif` ne sont jamais construites.

## 4. Reste à faire

- **Aller-retour par fichier** (ET-31, EF-C02, EF-C03) : le cas sera ajouté dès que la persistance existe. Il doit vérifier qu'une écriture suivie d'une relecture donne une carte identique (solde, historique) et qu'un fichier corrompu est refusé sans être modifié.
- **Export CSV** (EF-C06) et **rapport affiché** (EF-C09) : à vérifier quand ils seront écrits.
- **Compiler avec le compilateur de l'équipe** (GCC 14 ou plus) : la revue a été faite avec GCC 13 ; `app/main.cpp` du socle y signale deux avertissements (conversion dans une accolade ligne 31, paramètres `argc` et `argv` inutilisés). À signaler à l'enseignant ou à déclarer, car le socle ne se modifie pas sans demande.

## 5. Checklist avant chaque jalon (niveau base)

- [ ] Le dépôt compile depuis zéro, sans avertissement (`-Wall -Wextra`).
- [ ] `uin-restauration-verif` : tous les cas passent, code de retour 0.
- [ ] Au moins 5 cas dont 2 cas d'erreur et 1 aller-retour par fichier.
- [ ] Un commentaire au-dessus de chaque classe : rôle et invariant.
- [ ] Aucun `new` / `delete`, aucun pointeur brut possédant, aucun `using namespace` dans un en-tête.
- [ ] Le socle n'est pas modifié (sinon demande déclarée).
- [ ] Les montants sont des entiers (jamais de `double`).
- [ ] L'historique Git montre la contribution de chaque membre.
- [ ] `README.md` et `JOURNAL.md` à jour.
