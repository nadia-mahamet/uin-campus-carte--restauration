# Rapport final — Module Restauration (sujet 3)

**Projet intégrateur — Programmation orientée objet en C++ moderne**
**Université Islamique du Niger — Année universitaire 2026-2027**

**Équipe :** Issaka Boubakar Marafa Oummal-keir, Hamadou Seydou Nadiratou, Mahamet Habibou Hanounou Coulibaly Nadia
**Dépôt :** https://github.com/nadia-mahamet/uin-campus-carte--restauration
**Version livrée :** étiquette `v2.0`


## 1. Introduction

- **Contexte :** le projet UIN-Campus, système de gestion académique construit
  pendant le cours, et le rôle du module Restauration.
- **Objectifs :** gérer la carte campus rechargeable du restaurant universitaire
  (association à un usager, rechargement, paiement des repas, historique, plafonds).
- **Périmètre réalisé :** Le socle fonctionnel du sujet 3 (RES-01 à RES-05) est réalisé et utilisable
depuis une application console. Les exigences communes du niveau de base sont
traitées comme suit.

| Exigence | Réalisation |
|---|---|
| RES-01 à RES-05 | Classes du domaine (`Carte`, `Montant`, `Tarif`, `Plafonds`, `MoyenRecharge`...), testées par `uin-restauration-verif` (23 cas) |
| EF-C01, EF-C02 | Sauvegarde et chargement en CSV (deux fichiers), option `--donnees PREFIXE` |
| EF-C03 | Données invalides refusées avec le fichier, la ligne et la cause ; rien n'est chargé partiellement |
| EF-C05 | Menu interactif (choix 1 à 10) ; saisie invalide redemandée ; fin d'entrée gérée |
| EF-C06 | Export pour tableur (choix 10) : séparateur « ; », BOM UTF-8, montants entiers, dates lisibles |
| EF-C09 | Rapport affiché à l'écran (choix 9) et liste des cartes (choix 6) |
| EF-C10 | Options `--aide` et `--version` ; codes de retour 0 (succès), 1 (erreur), 2 (saisie interrompue) |

- **Règle d'or :** le socle n'a pas été modifié. Tout le code du modules se trouve dans 'modules/restauration/'.

## 2. Analyse

- **Acteurs :** agent de scolarité, agent de caisse, usager, responsable.
- **Cas d'utilisation principaux :** créer une carte, recharger, payer un repas,
  bloquer ou débloquer, consulter l'historique, exporter en CSV.
- **Règles métier :** montants en francs CFA entiers ; solde jamais négatif ;
  solde maximal ; nombre de repas par jour limité ; carte bloquée sans opération ;
  tarif selon le type d'usager (étudiant, personnel, visiteur).

## 3. Conception

### 3.1 Diagramme de classes

mermaid
classDiagram
    class Montant {
        -int64 fcfa_
        +fcfa() int64
        +operator+(Montant, Montant)
        +operator-(Montant, Montant)
    }
    class IdCarte {
        -string valeur_
        +valeur() string
    }
    class ProfilUsager {
        <<enum class>>
        Etudiant
        Personnel
        Visiteur
    }
    class Plafonds {
        -Montant soldeMax_
        -int repasParJour_
    }
    class Tarif {
        -Montant etudiant_
        -Montant personnel_
        -Montant visiteur_
        +prix(ProfilUsager) Montant
       }
    class MoyenRecharge {
        <<abstract>>
        +nom() string
        +detail() string
    }
    class Especes
    class MobileMoney {
        -string operateur_
        -string numero_
    }
    class Virement {
        -string reference_
    }
    class TypeOperation {
        <<enum class>>
        Recharge
        Paiement
        Annulation
    }
    class Operation {
        -TypeOperation type_
        -Montant montant_
        -Instant instant_
    }
    class Carte {
        -bool bloquee_
        +bloquer()
        +debloquer()
        +recharger(Montant, MoyenRecharge, Instant)
        +payer(Tarif, Instant) Montant
        +repasParJour(Instant) int
    }
    class ErreurRestauration {
        <<exception>>
     }
    MoyenRecharge <|-- Especes
    MoyenRecharge <|-- MobileMoney
    MoyenRecharge <|-- Virement
    Carte *-- Operation : historique
    Carte --> IdCarte
    Carte --> ProfilUsager
    Carte --> Plafonds
    Carte --> Montant : solde
    Operation --> Montant
    Operation --> TypeOperation
    Operation --> MoyenRecharge : shared_ptr const
    Tarif --> Montant
    ErreurRestauration <|-- SoldeInsuffisant
    ErreurRestauration <|-- CarteBloquee
    ErreurRestauration <|-- PlafondDepasse
    ErreurRestauration <|-- DonneeInvalide

`

Le titulaire d'une carte est un std::optional<uin::Matricule> du socle : le
lien se fait par identifiant, sans dépendance du socle vers le module.

### 3.2 Responsabilités et invariants

#### Montant (objet valeur)

**Rôle.** `Montant` représente une somme d'argent en francs CFA. Il est
stocké dans un entier 64 bits (`std::int64_t`), jamais dans un `double`,
pour éviter les erreurs d'arrondi.

**Invariant.** La valeur est toujours supérieure ou égale à 0 et ne déborde
jamais. L'invariant est documenté au-dessus de la classe et garanti par le
constructeur et par les opérateurs, qui lèvent l'exception `DonneeInvalide`
dès qu'il serait violé.

**Garanties du code.**

- Le constructeur à un argument est `explicit` : un entier ne devient pas un
  montant par accident. Il lève `DonneeInvalide` si la valeur est négative.
- Le constructeur par défaut crée un montant nul, `constexpr` et `noexcept`.
- L'accesseur `fcfa()` est `[[nodiscard]]`, `constexpr`, `noexcept` et `const`.
- `operator+` lève `DonneeInvalide` en cas de débordement.
- `operator-` lève `DonneeInvalide` si le résultat serait négatif.
- Les comparaisons `==` et `<=>` sont générées par le compilateur
  (`= default`), ce qui donne les six comparaisons.
- `operator<<` affiche un montant sous la forme « 4500 FCFA ».

#### IdCarte (type fort)

**Rôle.** Identifiant d'une carte campus, qui enveloppe une `std::string`.

**Invariant.** La valeur n'est jamais vide. Le constructeur, `explicit`, lève
`DonneeInvalide` si elle l'est. Les comparaisons `==` et `<=>` sont générées
par le compilateur.

**Choix de conception.** Un type fort évite de confondre l'identifiant d'une
carte avec une autre chaîne (matricule, nom).

#### Carte (entité)

**Rôle.** Carte campus rechargeable : elle porte un solde, un état
(bloquée ou non) et l'historique de ses opérations.

**Invariants** (documentés au-dessus de la classe, établis par le constructeur
et préservés par chaque méthode) :

- 0 <= solde <= solde maximal des plafonds ;
- le solde égale la somme des recharges moins la somme des paiements de
  l'historique ;
- une carte Étudiant ou Personnel a un titulaire (matricule du socle), une
  carte Visiteur n'en a pas.

**Constructeur.** Il reçoit un `IdCarte`, un `ProfilUsager`, un
`std::optional<uin::Matricule>` et des `Plafonds`. Il lève `DonneeInvalide` si
le titulaire ne correspond pas au profil.

**Opérations.**

- `bloquer()` et `debloquer()` sont `noexcept` et sans effet si la carte est
  déjà dans cet état. Une carte bloquée ne peut plus payer, mais elle peut être
  rechargée.
- `recharger(montant, moyen, instant)` ajoute le montant au solde. Elle lève
  `DonneeInvalide` si le moyen est nul et `PlafondDepasse` si le nouveau solde
  dépasserait le solde maximal.
- `payer(tarif, instant)` débite le prix du repas pour le profil de la carte
  et renvoie le prix débité. Elle lève `CarteBloquee`, `PlafondDepasse` (nombre
  de repas du jour atteint) ou `SoldeInsuffisant`.
- `repasDuJour(instant)` donne le nombre de repas payés le jour indiqué.
- Les accesseurs sont `[[nodiscard]]`, `const` et `noexcept`.

**Garantie.** `recharger` et `payer` offrent la garantie forte : si elles
lèvent une exception, le solde et l'historique sont inchangés.

**Choix de conception.** `Montant` est immuable : les opérateurs retournent
un nouveau montant au lieu de modifier l'existant. Une opération qui échoue
ne laisse donc aucun état à moitié modifié (garantie forte). Le type est
passé par valeur, car il ne contient qu'un entier.

#### Operation (objet valeur)

**Rôle.** Ligne de l'historique d'une carte. Elle ne change plus après sa
construction. Son type est une `enum class TypeOperation` (Recharge, Paiement,
Annulation) et son instant est un `std::chrono::system_clock::time_point`
(alias `Instant`), donc les dates utilisent `<chrono>`.

**Invariant.** Une recharge porte toujours un moyen de recharge ; un paiement
ou une annulation n'en porte jamais. Le constructeur lève `DonneeInvalide` si
le moyen ne correspond pas au type.

#### Tarif

**Rôle.** Grille de prix d'un repas selon le profil de l'usager (étudiant,
personnel, visiteur).

**Invariant.** Un prix est défini pour chacun des trois profils et n'est
jamais négatif, ce que garantit le type `Montant`. La méthode `prix(profil)`
lève `DonneeInvalide` si le profil est inconnu.

#### Plafonds

**Rôle.** Limites appliquées à une carte : solde maximal et nombre de repas
par jour.

**Invariant.** Le solde maximal est strictement positif et le nombre de repas
par jour est supérieur ou égal à 1. Le constructeur lève `DonneeInvalide` si
l'une des deux limites n'est pas strictement positive.

#### ProfilUsager

**Rôle.** Catégorie d'usager, qui détermine le tarif d'un repas. C'est une
`enum class ProfilUsager : unsigned char` avec trois valeurs : Etudiant,
Personnel, Visiteur. La fonction `nom(profil)`, `constexpr` et `noexcept`,
donne le nom écrit dans les fichiers CSV.

### 3.3 Relations et propriété

- **Lien avec le socle :** une carte désigne son titulaire par un
  `std::optional<uin::Matricule>`, donc par identifiant et non par pointeur. Le
  module dépend du socle, jamais l'inverse. L'`optional` exprime le cas du
  visiteur, qui n'a pas de titulaire.
- **Historique :** la carte possède ses opérations par valeur, dans un
  `std::vector<Operation>`. Elles sont copiées avec la carte, sans `new` ni
  `delete`.
- **Moyen de rechargement :** il est reçu par `std::shared_ptr<const
  MoyenRecharge>`, c'est-à-dire en lecture seule et partageable. Chaque `Operation` de type Recharge conserve un `std::shared_ptr<const
  MoyenRecharge>`. Pour les autres types, ce pointeur est nul.
- **Montant, plafonds, profil :** objets valeur, copiés.

### 3.4 Hiérarchie de classes

`MoyenRecharge` est une classe de base abstraite. Elle a un destructeur
virtuel et deux méthodes virtuelles pures : `nom()`, le nom écrit dans les
fichiers CSV, et `detail()`, les informations propres au moyen (chaîne vide
s'il n'en a pas).

Trois classes dérivées, toutes `final` :

- `Especes` ne contient aucune donnée ;
- `MobileMoney` contient un opérateur non vide et un numéro non vide composé de
  chiffres ;
- `Virement` contient une référence non vide.

**Pourquoi une hiérarchie.** Les moyens portent des données différentes mais
s'utilisent de la même façon. On peut ajouter un nouveau moyen sans modifier
`Carte` ni `Operation`.

**Prévention du découpage (slicing).** Les constructeurs de copie et de
déplacement de la base sont `protected`, donc seules les classes dérivées
peuvent copier un moyen.

**Propriété.** Les moyens sont partagés en lecture seule par
`std::shared_ptr<const MoyenRecharge>` : la carte et l'opération de l'historique
désignent le même objet, sans copie ni `new`.

### 3.5 Gestion des erreurs et garanties

**Hiérarchie des erreurs.** Toutes les erreurs métier du module dérivent d'une
classe de base `ErreurRestauration`, elle-même dérivée de `uin::ErreurUIN`.
Quatre classes en dérivent, chacune avec les constructeurs hérités :

| Exception | Quand elle est levée |
|---|---|
| `DonneeInvalide` | donnée invalide ou incohérente (montant négatif, champ vide, profil inconnu, moyen qui ne correspond pas au type d'opération) |
| `SoldeInsuffisant` | le solde ne couvre pas le prix du repas |
| `CarteBloquee` | un paiement est demandé sur une carte bloquée |
| `PlafondDepasse` | le solde maximal ou le nombre de repas par jour serait dépassé |

**Absence de résultat.** `std::optional` exprime une valeur qui peut manquer :
une carte Visiteur n'a pas de titulaire (`std::optional<uin::Matricule>`).

**Garanties de sûreté.** `Carte::recharger` et `Carte::payer` offrent la
garantie forte : si elles lèvent une exception, le solde et l'historique sont
inchangés. `bloquer`, `debloquer` et les accesseurs sont `noexcept`. Chaque
exception possible est documentée par `@throws` au-dessus de la méthode.

### 3.6 Persistance

La persistance en fichier n'est pas réalisée dans la version livrée : les
données restent en mémoire pendant l'exécution de l'application. La conception
prévoyait deux fichiers CSV (cartes et opérations), avec validation à chaque
ligne au chargement et refus du fichier entier en cas d'erreur, avec le nom du
fichier, le numéro de ligne et la cause. Les classes du domaine sont déjà
prêtes pour cela : ProfilUsager et MoyenRecharge fournissent un nom()
destiné aux fichiers CSV.
**Deux fichiers CSV**, séparateur « ; », une ligne d'en-tête :

```
cartes.csv       id;profil;titulaire;solde_max;repas_par_jour;bloquee
operations.csv   id_carte;instant;type;montant;moyen;detail
```

Exemple d'opérations :

```
C003;1798408375020090212;recharge;5000;mobile_money;Airtel 95494990
C003;1798408395261368778;paiement;500;;
```

**Sauvegarde.** `sauvegarder` écrit d'abord deux fichiers temporaires (« .tmp »)
puis les renomme : un échec d'écriture ne détruit pas la sauvegarde précédente.
L'instant est enregistré en nombre de ticks de l'horloge : l'aller-retour est
exact. Un champ qui contiendrait « ; » ou un saut de ligne est refusé.

**Chargement.** `charger` recrée chaque carte, puis **rejoue son historique** avec
`recharger` et `payer`. Ce choix est dû à la conception de `Carte` : sa classe ne
permet pas d'imposer un solde de l'extérieur, ce qui protège ses invariants.
Rejouer l'historique revérifie donc automatiquement le solde, le solde maximal,
le quota de repas par jour et la cohérence du titulaire. L'état « bloquée » est
appliqué en dernier, car une carte bloquée refuserait de rejouer ses paiements.

**Erreurs.** Un fichier invalide est refusé **en entier** (aucune carte n'est
retournée) par une `DonneeInvalide` qui indique le fichier, la ligne et la cause :

```
Erreur : /tmp/essai_operations.csv, ligne 2 : Entier invalide pour « montant » : « abc »
```

Les cas refusés sont : en-tête incorrect, nombre de colonnes incorrect, entier
invalide, carte inconnue, identifiant en double, profil ou moyen inconnu, titulaire
incompatible avec le profil, paiement sans solde suffisant, solde maximal dépassé,
fichier absent.

**Dans l'application.** Avec `--donnees PREFIXE`, les fichiers `PREFIXE_cartes.csv`
et `PREFIXE_operations.csv` sont chargés au démarrage ; un fichier corrompu donne un
message et le code de retour 1. Le choix 7 sauvegarde et le choix 8 recharge ; si
le fichier est invalide, les cartes en mémoire restent inchangées.

**Limites.** Les annulations ne sont pas prises en charge (la classe `Carte` n'a pas
cette opération). Quitter ne sauvegarde pas automatiquement.


## 4. Réalisation

- **Organisation du code :** `modules/restauration/{include,src,app,tests,donnees}`,
  espace de noms `uin::restauration`.
- **Points techniques remarquables :** - *Types forts.* Montant (entier 64 bits en FCFA, jamais de double) et
  IdCarte empêchent de confondre une somme ou un identifiant avec un entier
  ou une chaîne quelconque. Leurs constructeurs sont explicit, leurs
  invariants sont vérifiés à la construction.
- *Comparaisons gratuites.* operator== et operator<=> sont générés avec
  = default, ce qui donne les six comparaisons sans code.
- *Immuabilité.* Les opérateurs de Montant retournent un nouveau montant ;
  Operation ne change plus après sa construction.
- *<chrono>.* L'instant d'une opération est un
  std::chrono::system_clock::time_point ; le quota de repas se calcule par jour.
- *API précise.* Accesseurs [[nodiscard]], const et noexcept ;
  hiérarchie MoyenRecharge à classes dérivées final et copie protégée
  contre le découpage (slicing).
- *Documentation.* Chaque classe a un commentaire /// avec son rôle et son
  invariant ; chaque méthode qui peut échouer documente ses @throws.
- *Aucune allocation manuelle* dans les en-têtes : conteneurs et pointeurs
  intelligents seulement.
- **Rejeu de l'historique** pour reconstruire une carte sans contourner ses
  invariants (voir 3.6).
- **Lecture d'entiers sûre** avec `std::from_chars` : une valeur incomplète
  (« 12abc ») ou hors limites est refusée.
- **Sauvegarde sans perte** : écriture dans un fichier temporaire puis
  `std::filesystem::rename`.
- **Export pour tableur** : BOM UTF-8, champs mis entre guillemets s'ils
  contiennent « ; », dates formatées avec `std::format` et `<chrono>`.


- **Difficultés rencontrées et solutions :**
 **Reconstruire une carte depuis un fichier.** `Carte` n'expose aucune méthode
   pour imposer un solde. Solution : rejouer les opérations avec la même API que
   le menu, ce qui revérifie aussi les données.
 **Deux structures pour les cartes.** Le menu garde ses cartes dans une
   `std::map`, la persistance travaille sur un `std::vector<Carte>`. Solution :
   convertir dans des fonctions de l'application, sans modifier `Carte`.


## 5. Qualité

*Programme de vérification.* Deux programmes de vérification, chacun affichant le résultat de chaque cas et
rendant 0 si tous passent :

- `uin-restauration-verif` : **23 cas** sur le domaine (limites, refus sans effet
  de bord, données invalides, quotas, historique, invariant du solde) ;
- `uin-restauration-verif-csv` : **13 cas** sur la persistance, dont un
  **aller-retour par fichier** et **11 cas d'erreur** (montant non numérique, carte
  inconnue, solde insuffisant, moyen inconnu, solde maximal dépassé, colonnes
  manquantes, en-tête incorrect, identifiant en double, étudiant sans titulaire,
  profil inconnu, fichier absent).

Vérifications manuelles de l'application :

- sauvegarde puis relance avec `--donnees` : les cartes reviennent à l'identique ;
- fichier modifié à la main (`abc` à la place d'un montant) : message avec fichier
  et ligne, code de retour **1**, fichier inchangé ;
- fin d'entrée (Ctrl+D) : code de retour **2** .

**Compilation.** Le module compile avec GCC 14.2 (C++23) sans aucun avertissement.
Les trois avertissements affichés viennent de `app/main.cpp` du socle, que le module
ne modifie pas.



*Revue de qualité.* et lis docs/qualite.md 

*Limites de la vérification.* Un seul compilateur a été essayé (GCC 14.2).
 << Clang n'a pas été essayé pas de tests GoogleTest >>;

*Compilation.* Le module compile avec GCC 14.2 (-std=c++23) sans aucun
avertissement. Les trois avertissements affichés viennent de app/main.cpp
du socle, que le module ne modifie pas.
- **Compilation :** sans avertissement avec `-Wall -Wextra` vérifié sur GCC .
- **Règles respectées :** pas de `new` ni de `delete`, pas de `using namespace`
  dans un en-tête, pas de variable globale modifiable.
- **Organisation du travail :** branches courtes, pull requests relues par un
  autre membre, journal de bord (`JOURNAL.md`).

## 6. Bilan

- **Écarts avec le dossier de conception et leurs raisons :** 
- Noms réels des classes : MoyenRecharge (et non MoyenRechargement) et
  ProfilUsager (et non TypeUsager).
- Ajout d'un type fort IdCarte et d'un type TypeOperation avec la valeur
  Annulation.
- Les dates sont des std::chrono::time_point, plus sûrs qu'une chaîne
  AAAA-MM-JJ.
- Les exceptions du module dérivent de l'exception de base du socle
  (uin::ErreurUIN), comme le demande le cahier des charges.
- **Limites :** 
- Les annulations ne sont pas réalisées : `TypeOperation::Annulation` existe mais
  `Carte` n'offre pas l'opération << n'est pas réaliséé >> .
- Quitter ne sauvegarde pas automatiquement ; le choix 8 remplace toutes les cartes
  en mémoire.
- Le matricule d'un titulaire est saisi librement : il n'est pas confronté aux
  étudiants du socle.
- Un seul compilateur essayé (GCC 14.2) ; pas de tests GoogleTest, ni d'intégration
  continue, ni d'analyse statique (approfondissement).

- Les avertissements de compilation viennent de app/main.cpp du socle, que le
  module ne modifie pas.
- **Perspectives :** 
-Plusieurs caisses en parallèle (avec synchronisation des
cartes), rapprochement quotidien des encaissements, annulation d'un paiement
par un superviseur, formateur std::formatter pour Montant.

## 7. Annexes

### Annexe A — Demandes de modification du socle

Aucune modification du socle. Seul le `CMakeLists.txt` racine reçoit la ligne
`add_subdirectory(modules/restauration)`, prévue par le cahier des charges
(section 6.1).

### Annexe B — Déclaration d'usage d'outils d'assistance

- Outil utilisé : assistant IA conversationnel (Claude).
-Usage : explication de commandes, diagnostic d'erreurs de compilation, brouillons de documents.
-Parties concernées : dépôt Git, README, journal.

### Annexe C — Sources citées
 
Aucune source externe, hormis le socle UIN-campus fourni par l'enseignant. 
### Annexe B  -Responsable de conception
Outil utilisé : IA. Usage : conception et code du module restauration,dossier de conception,tests de vérification.
