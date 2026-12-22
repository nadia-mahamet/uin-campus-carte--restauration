# Rapport final — Module Restauration (sujet 3)

**Projet intégrateur — Programmation orientée objet en C++ moderne**
**Université Islamique du Niger — Année universitaire 2026-2027**

**Équipe :** Nom 1, Nom 2, Nom 3
**Dépôt :** https://github.com/nadia-mahamet/uin-campus-carte--restauration
**Version livrée :** étiquette `v2.0`

> Longueur attendue : 5 à 8 pages. Les passages entre crochets sont à remplir.
> Supprimer ces consignes avant la remise.

## 1. Introduction

- **Contexte :** le projet UIN-Campus, système de gestion académique construit
  pendant le cours, et le rôle du module Restauration.
- **Objectifs :** gérer la carte campus rechargeable du restaurant universitaire
  (association à un usager, rechargement, paiement des repas, historique, plafonds).
- **Périmètre réalisé :** [lister les exigences RES-01 à RES-05 réalisées, et les
  fonctionnalités avancées éventuelles].
- **Règle d'or :** le socle n'a pas été modifié [ou : voir l'annexe A].

## 2. Analyse

- **Acteurs :** agent de scolarité, agent de caisse, usager, responsable.
- **Cas d'utilisation principaux :** créer une carte, recharger, payer un repas,
  bloquer ou débloquer, consulter l'historique, exporter en CSV.
- **Règles métier :** montants en francs CFA entiers ; solde jamais négatif ;
  solde maximal ; nombre de repas par jour limité ; carte bloquée sans opération ;
  tarif selon le type d'usager (étudiant, personnel, visiteur).

## 3. Conception

### 3.1 Diagramme de classes

[Insérer le diagramme de `docs/conception.md`, mis à jour avec la version finale.]

### 3.2 Responsabilités et invariants

[Pour chaque classe principale : rôle et invariant. Reprendre le tableau du
dossier de conception et signaler les écarts.]

### 3.3 Relations et propriété

[Qui possède quoi : valeur, référence, identifiant. Lien carte-usager par
matricule. Justifier chaque choix.]

### 3.4 Hiérarchie de classes

[Hiérarchie `MoyenRechargement` : pourquoi une hiérarchie, pourquoi un
destructeur virtuel.]

### 3.5 Gestion des erreurs et garanties

[Exception(s) métier du module, `std::optional` pour l'absence. Garantie forte :
un paiement refusé ne modifie rien.]

### 3.6 Persistance

[Format CSV des cartes et des opérations, validation au chargement, refus d'un
fichier invalide en entier.]

## 4. Réalisation

- **Organisation du code :** `modules/restauration/{include,src,app,tests,donnees}`,
  espace de noms `uin::restauration`.
- **Points techniques remarquables :** [par exemple : type fort `Montant`,
  surcharge de `operator<<`, aller-retour par fichier].
- **Difficultés rencontrées et solutions :** [au moins deux, par exemple :
  organisation du dépôt Git et des branches, gestion des erreurs sans modifier
  l'état de la carte].

## 5. Qualité

- **Programme de vérification :** [liste des cas exécutés, dont au moins deux cas
  d'erreur et un aller-retour par fichier, et le résultat de chacun].
- **Compilation :** sans avertissement avec `-Wall -Wextra` [vérifié sur GCC / Clang].
- **Règles respectées :** pas de `new` ni de `delete`, pas de `using namespace`
  dans un en-tête, pas de variable globale modifiable.
- **Organisation du travail :** branches courtes, pull requests relues par un
  autre membre, journal de bord (`JOURNAL.md`).

## 6. Bilan

- **Écarts avec le dossier de conception et leurs raisons :** [à remplir].
- **Limites :** [fonctionnalités non réalisées, cas non couverts].
- **Perspectives :** [par exemple : plusieurs caisses en parallèle, rapprochement
  quotidien, annulation d'un paiement].

## 7. Annexes

### Annexe A — Demandes de modification du socle

Aucune. [ou lister chaque demande avec le modèle de l'annexe D du cahier des charges.]

### Annexe B — Déclaration d'usage d'outils d'assistance

| Élément | Déclaration |
|---|---|
| Outil | Claude (assistant conversationnel, Anthropic) |
| Usage | Aide à l'organisation du dépôt Git et des branches ; explication des commandes Git ; production de brouillons de documents (README, journal de bord, dossier de conception, squelette du rapport) |
| Parties concernées | [Dépôt Git, README, JOURNAL.md, docs/conception.md, docs/rapport.md. Ajouter ici toute partie du code qui aurait été réalisée avec une aide.] |
| Responsabilité | Les brouillons ont été relus, adaptés et validés par l'équipe. Chaque membre peut expliquer et modifier n'importe quelle partie du module. |

> Compléter la ligne « Parties concernées » avec exactitude : chaque membre doit
> déclarer l'aide qu'il a utilisée pour sa propre partie.

### Annexe C — Sources citées

[Code, bibliothèque ou exemple en ligne repris, avec sa licence. Sinon : « Aucune
source externe, hormis le socle fourni par l'enseignant. »]
