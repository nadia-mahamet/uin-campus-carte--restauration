# Dossier de conception — Module Restauration (sujet 3)

**Projet intégrateur — POO en C++ moderne — UIN, année 2026-2027**
**Équipe :** Nom 1, Nom 2, Nom 3
**Dépôt :** https://github.com/nadia-mahamet/uin-campus-carte--restauration

> Les passages marqués « à valider » sont des hypothèses à confirmer en équipe
> (montants, plafonds). Ils sont paramétrables dans le code.

## 1. Sujet et périmètre

Le restaurant universitaire fonctionne avec une carte campus rechargeable.
Le module permet d'associer une carte à un usager du socle (étudiant ou
personnel), de la recharger, de payer un repas selon le tarif de l'usager et de
consulter l'historique. Tous les montants sont des **entiers en francs CFA**
(jamais de `double`).

**Périmètre retenu (niveau de base, RES-01 à RES-05) :**

- RES-01 : associer une carte à un usager du socle, bloquer et débloquer.
- RES-02 : recharger (espèces, mobile money, virement).
- RES-03 : payer un repas selon le tarif ; refus si solde insuffisant ou carte bloquée.
- RES-04 : historique des opérations d'une carte.
- RES-05 : plafonds (solde maximal, nombre de repas par jour).

**Hors périmètre de base (approfondissement éventuel) :** caisses en parallèle,
rapprochement quotidien, tickets de menu, annulation d'un paiement.

**Règle d'or :** le socle UIN-Campus n'est pas modifié. Le module vit dans
`modules/restauration/`, espace de noms `uin::restauration`.

## 2. Cas d'utilisation

| Acteur | Scénario |
|---|---|
| Agent de scolarité | Crée une carte pour un usager, la bloque ou la débloque |
| Agent de caisse | Recharge une carte, enregistre un paiement de repas |
| Usager | Consulte le solde et l'historique de sa carte |
| Responsable | Affiche les rapports (liste des cartes, encaissements) et exporte en CSV |

## 3. Diagramme de classes

```mermaid
classDiagram
    class Montant {
        -long long francs
        +Montant(long long)
        +operator+, operator-, comparaisons
        +operator<<
    }
    class TypeUsager {
        <<enum class>>
        Etudiant
        Personnel
        Visiteur
    }
    class GrilleTarifaire {
        +prix(TypeUsager) Montant
    }
    class Plafonds {
        +soldeMax Montant
        +repasParJour int
    }
    class MoyenRechargement {
        <<abstract>>
        +description() string
        +~MoyenRechargement()
    }
    class Especes
    class MobileMoney {
        -operateur string
        -numero string
    }
    class Virement {
        -reference string
    }
    class Operation {
        -type
        -montant Montant
        -date string
        -libelle string
    }
    class Carte {
        -numero string
        -matricule string
        -usager TypeUsager
        -solde Montant
        -bloquee bool
        -historique vector~Operation~
        +recharger(Montant, MoyenRechargement)
        +payerRepas(GrilleTarifaire)
        +bloquer()
        +debloquer()
    }
    class RegistreCartes {
        +ajouter(Carte)
        +trouver(numero) optional
    }
    class StockageCsv {
        +sauvegarder(RegistreCartes)
        +charger() RegistreCartes
        +exporter(RegistreCartes)
    }
    class ErreurRestauration {
        <<exception>>
    }
    MoyenRechargement <|-- Especes
    MoyenRechargement <|-- MobileMoney
    MoyenRechargement <|-- Virement
    Carte *-- Operation
    Carte --> Montant
    Carte --> TypeUsager
    RegistreCartes o-- Carte
    GrilleTarifaire --> TypeUsager
    StockageCsv --> RegistreCartes
```

Le lien entre une carte et un usager du socle se fait **par matricule**
(`std::string`), pas par pointeur : le socle reste indépendant du module.

## 4. Classes principales

| Classe | Type | Responsabilité | Invariants |
|---|---|---|---|
| `Montant` | objet valeur | Somme en FCFA entiers | Valeur ≥ 0 ; une soustraction qui donnerait un résultat négatif lève une exception |
| `TypeUsager` | `enum class` | Étudiant, personnel, visiteur | — |
| `GrilleTarifaire` | objet valeur | Prix d'un repas par type d'usager (à valider : 100 / 500 / 1000 FCFA) | Un prix défini pour chaque type |
| `Plafonds` | objet valeur | Solde maximal et repas par jour (à valider : 50 000 FCFA, 3 repas) | Valeurs > 0 |
| `MoyenRechargement` | hiérarchie abstraite | Décrit le moyen de rechargement | Destructeur virtuel ; `MobileMoney` a un opérateur et un numéro non vides ; `Virement` a une référence non vide |
| `Operation` | objet valeur | Une ligne d'historique (recharge ou paiement) | Montant > 0 ; date valide (AAAA-MM-JJ) |
| `Carte` | entité | Solde, état, historique d'un usager | 0 ≤ solde ≤ plafond ; repas du jour ≤ plafond ; carte bloquée : ni recharge, ni paiement ; le solde est la somme des opérations |
| `RegistreCartes` | service | Conserve les cartes | Numéro de carte unique ; un matricule a au plus une carte |
| `StockageCsv` | service | Sauvegarde, chargement, export | Un fichier invalide est refusé en entier |

## 5. Propriété et relations

- `Carte` possède ses opérations par **valeur** (`std::vector<Operation>`).
- `Carte` désigne l'usager par **identifiant** (matricule), vérifié auprès du socle à la création.
- `RegistreCartes` possède les cartes par valeur (`std::map<std::string, Carte>`).
- Un moyen de rechargement est passé en **référence constante** pour la durée de l'opération. Seule sa description est copiée dans l'historique.
- Aucun `new`, aucun `delete`, aucun pointeur brut possédant.

## 6. Hiérarchie et gestion des erreurs

**Hiérarchie :** `MoyenRechargement` est une classe de base abstraite avec
destructeur virtuel. Ses dérivées `Especes`, `MobileMoney` et `Virement` portent
des données différentes (opérateur et numéro, référence), ce qui justifie une
hiérarchie plutôt qu'un simple `enum`.

**Erreurs :** une exception métier `ErreurRestauration`, avec les cas
`SoldeInsuffisant`, `CarteBloquee`, `PlafondDepasse` et `DonneeInvalide`.
`std::optional` est utilisé quand un résultat peut manquer (carte introuvable).

**Garantie forte :** un paiement ou un rechargement refusé ne modifie ni le
solde ni l'historique. Les contrôles se font avant toute modification.

## 7. Persistance (CSV)

Fichier des cartes (`cartes.csv`), une ligne par carte :

```
numero;matricule;usager;solde;bloquee;repas_du_jour
C001;E2024-017;Etudiant;4500;0;1
```

Fichier des opérations (`operations.csv`) :

```
numero_carte;date;type;montant;libelle
C001;2026-12-15;Recharge;5000;Mobile money Airtel 96000000
C001;2026-12-15;Paiement;100;Repas
```

Au chargement, toute ligne invalide est refusée avec le fichier, le numéro de
ligne et la cause (matricule inconnu, montant négatif, doublon). Un fichier
invalide n'est jamais chargé partiellement. L'export pour tableur utilise le
point-virgule comme séparateur.

## 8. Stratégie de test (programme de vérification)

Une fonction exécute au moins cinq cas et affiche le résultat de chacun :

1. Paiement avec un solde exactement égal au prix : accepté, solde nul.
2. Paiement avec un solde insuffisant : refusé, solde inchangé (**erreur**).
3. Paiement avec une carte bloquée : refusé, solde inchangé (**erreur**).
4. Rechargement qui dépasse le solde maximal : refusé.
5. Aller-retour par fichier : sauvegarder puis recharger, résultat identique.

## 9. Planning et rôles

| Rôle | Membre | Parties |
|---|---|---|
| Responsable de livraison | Nadia | Dépôt, README, journal, rapport, tags `v1.1` et `v2.0` |
| Responsable de conception | Nom 2 | `Montant`, `Carte`, `Operation`, règles métier |
| Responsable qualité | Nom 3 | Persistance CSV, export, programme de vérification |

| Moment | Livrable |
|---|---|
| Séance 12 | Ce dossier de conception |
| Séance 13 | Version intermédiaire qui compile, première fonctionnalité complète (tag `v1.1`) |
| Veille de la séance 14 | Livraison finale (tag `v2.0`), rapport de 5 à 8 pages |
| Séances 14 et 15 | Soutenance |

Branches prévues : `feature/montant`, `feature/persistance`, `feature/menu`.
Chaque fusion dans `main` passe par une pull request relue par un autre membre.
