// Application console du module restauration (niveau de base).
// Menu interactif ; les cartes restent en mémoire pendant l'exécution.
// Codes de retour : 0 succès, 1 erreur, 2 saisie interrompue (fin d'entrée).

#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <stdexcept>
#include <system_error>

#include <uincampus/matricule.hpp>
#include <uincampus/restauration/carte.hpp>
#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/stockage_csv.hpp>

#include "persistance_menu.hpp"

namespace {

using namespace uin::restauration;

/// Levée quand l'entrée est fermée (Ctrl+D) : permet de quitter proprement.
class SaisieInterrompue : public std::runtime_error {
public:
    SaisieInterrompue() : std::runtime_error{"fin de l'entrée"} {}
};

constexpr std::string_view versionApplication = "uin-restauration 0.1";
constexpr std::int64_t soldeMaxParDefaut = 50000;
constexpr int repasParJourParDefaut = 3;

/// État de l'application : les cartes et la grille de tarifs.
struct Etat {
    std::map<std::string, Carte> cartes;
    Tarif tarif{Montant{500}, Montant{1000}, Montant{1500}};
    FichiersCsv fichiers{fichiersAvecPrefixe("restauration")};
};

// ---------------------------------------------------------------- saisie

/// Lit une ligne. @throws SaisieInterrompue si l'entrée est fermée (Ctrl+D).
std::string lireLigne(std::string_view invite) {
    std::cout << invite << " : " << std::flush;
    std::string ligne;
    if (!std::getline(std::cin, ligne)) {
        throw SaisieInterrompue{};
    }
    return ligne;
}

std::string lireTexte(std::string_view invite) {
    while (true) {
        std::string texte = lireLigne(invite);
        if (!texte.empty()) {
            return texte;
        }
        std::cout << "  Cette valeur ne peut pas être vide.\n";
    }
}

/// Lit un entier compris entre `min` et `max`, en redemandant tant que la saisie est invalide.
std::int64_t lireEntier(std::string_view invite, std::int64_t min, std::int64_t max) {
    while (true) {
        const std::string ligne = lireLigne(invite);
        std::int64_t valeur = 0;
        const char* debut = ligne.data();
        const char* fin = debut + ligne.size();
        const auto [fini, erreur] = std::from_chars(debut, fin, valeur);
        if (erreur == std::errc{} && fini == fin && valeur >= min && valeur <= max) {
            return valeur;
        }
        std::cout << "  Entrez un nombre entier entre " << min << " et " << max << ".\n";
    }
}

// ---------------------------------------------------------------- affichage

std::string_view libelle(TypeOperation type) {
    switch (type) {
        case TypeOperation::Recharge: return "recharge";
        case TypeOperation::Paiement: return "paiement";
        case TypeOperation::Annulation: return "annulation";
    }
    return "inconnu";
}

void afficher(const Carte& carte) {
    std::cout << "\nCarte " << carte.id().valeur() << " (" << nom(carte.profil()) << ")";
    if (carte.titulaire()) {
        std::cout << ", titulaire " << carte.titulaire()->texte();
    }
    std::cout << (carte.estBloquee() ? ", BLOQUÉE" : "") << "\n";
    std::cout << "Solde : " << carte.solde() << "\n";
    if (carte.historique().empty()) {
        std::cout << "Aucune opération.\n";
        return;
    }
    std::cout << "Historique :\n";
    for (const Operation& op : carte.historique()) {
        const std::chrono::year_month_day jour{std::chrono::floor<std::chrono::days>(op.instant())};
        std::cout << "  " << static_cast<int>(jour.year()) << '-' << static_cast<unsigned>(jour.month()) << '-'
                  << static_cast<unsigned>(jour.day()) << "  " << libelle(op.type()) << "  " << op.montant();
        if (op.moyen()) {
            std::cout << "  (" << op.moyen()->nom();
            if (!op.moyen()->detail().empty()) {
                std::cout << ", " << op.moyen()->detail();
            }
            std::cout << ")";
        }
        std::cout << "\n";
    }
}

// ---------------------------------------------------------------- actions

Carte& carteExistante(Etat& etat, const std::string& id) {
    const auto trouvee = etat.cartes.find(id);
    if (trouvee == etat.cartes.end()) {
        throw DonneeInvalide("Carte inconnue : " + id);
    }
    return trouvee->second;
}

void creerCarte(Etat& etat) {
    const std::string id = lireTexte("Identifiant de la carte");
    if (etat.cartes.contains(id)) {
        throw DonneeInvalide("Cette carte existe déjà : " + id);
    }
    std::cout << "  1) Étudiant   2) Personnel   3) Visiteur\n";
    const auto choix = lireEntier("Profil", 1, 3);
    std::optional<uin::Matricule> titulaire;
    ProfilUsager profil = ProfilUsager::Visiteur;
    if (choix != 3) {
        profil = (choix == 1) ? ProfilUsager::Etudiant : ProfilUsager::Personnel;
        titulaire = uin::Matricule{lireTexte("Matricule (ex. UIN-2026-001)")};
    }
    etat.cartes.emplace(
        id, Carte{IdCarte{id}, profil, titulaire, Plafonds{Montant{soldeMaxParDefaut}, repasParJourParDefaut}});
    std::cout << "Carte créée.\n";
}

void recharger(Etat& etat) {
    Carte& carte = carteExistante(etat, lireTexte("Identifiant de la carte"));
    const Montant montant{lireEntier("Montant à recharger (FCFA)", 1, soldeMaxParDefaut)};
    std::cout << "  1) Espèces   2) Mobile money   3) Virement\n";
    const auto choix = lireEntier("Moyen de recharge", 1, 3);
    std::shared_ptr<const MoyenRecharge> moyen;
    if (choix == 1) {
        moyen = std::make_shared<const Especes>();
    } else if (choix == 2) {
        std::string operateur = lireTexte("Opérateur");
        std::string numero = lireTexte("Numéro");
        moyen = std::make_shared<const MobileMoney>(std::move(operateur), std::move(numero));
    } else {
        moyen = std::make_shared<const Virement>(lireTexte("Référence du virement"));
    }
    carte.recharger(montant, std::move(moyen), std::chrono::system_clock::now());
    std::cout << "Recharge effectuée. Nouveau solde : " << carte.solde() << "\n";
}

void payer(Etat& etat) {
    Carte& carte = carteExistante(etat, lireTexte("Identifiant de la carte"));
    const Montant prix = carte.payer(etat.tarif, std::chrono::system_clock::now());
    std::cout << "Repas payé : " << prix << ". Nouveau solde : " << carte.solde() << "\n";
}

void bloquerOuDebloquer(Etat& etat) {
    Carte& carte = carteExistante(etat, lireTexte("Identifiant de la carte"));
    std::cout << "  1) Bloquer   2) Débloquer\n";
    if (lireEntier("Action", 1, 2) == 1) {
        carte.bloquer();
        std::cout << "Carte bloquée.\n";
    } else {
        carte.debloquer();
        std::cout << "Carte débloquée.\n";
    }
}

void voirCarte(Etat& etat) {
    afficher(carteExistante(etat, lireTexte("Identifiant de la carte")));
}

void listerCartes(const Etat& etat) {
    if (etat.cartes.empty()) {
        std::cout << "Aucune carte.\n";
        return;
    }
    for (const auto& [id, carte] : etat.cartes) {
        std::cout << "  " << id << "  " << nom(carte.profil()) << "  solde " << carte.solde()
                  << (carte.estBloquee() ? "  BLOQUÉE" : "") << "\n";
    }
}

void afficherMenu() {
    std::cout << "\n=== Carte campus et restauration ===\n"
                 "  1) Créer une carte\n"
                 "  2) Recharger une carte\n"
                 "  3) Payer un repas\n"
                 "  4) Bloquer / débloquer une carte\n"
                 "  5) Voir une carte et son historique\n"
                 "  6) Lister les cartes\n"
                 "  7) Sauvegarder les cartes\n"
                 "  8) Charger les cartes\n"
                 "  9) Rapport des cartes\n"
                 " 10) Exporter pour un tableur\n"
                 "  0) Quitter\n";
}

void afficherAide() {
    std::cout << "Usage : uin-restauration [--aide] [--version] [--donnees PREFIXE]\n"
                 "Application de gestion de la carte campus du restaurant universitaire.\n"
                 "Les données sont conservées avec les choix 7 (sauvegarder) et 8 (charger).\n"
                 "Fichiers : PREFIXE_cartes.csv et PREFIXE_operations.csv (préfixe par défaut : restauration).\n"
                 "Choix 10 : export pour tableur (PREFIXE_export_cartes.csv et PREFIXE_export_operations.csv).\n";
}

}  // namespace

int main(int argc, char** argv) {
    Etat etat;
    bool donneesDemandees = false;
    const std::span<char*> arguments{argv, static_cast<std::size_t>(argc)};
    for (std::size_t i = 1; i < arguments.size(); ++i) {
        const std::string_view option{arguments[i]};
        if (option == "--aide") {
            afficherAide();
            return 0;
        }
        if (option == "--version") {
            std::cout << versionApplication << "\n";
            return 0;
        }
        if (option == "--donnees") {
            if (i + 1 >= arguments.size()) {
                std::cerr << "L'option --donnees attend un préfixe de fichier (essayez --aide)\n";
                return 1;
            }
            ++i;
            etat.fichiers = fichiersAvecPrefixe(arguments[i]);
            donneesDemandees = true;
            continue;
        }
        std::cerr << "Option inconnue : " << option << " (essayez --aide)\n";
        return 1;
    }
    if (donneesDemandees) {
        try {
            if (!chargerSiPresents(etat.cartes, etat.fichiers)) {
                std::cout << "Aucun fichier existant : démarrage avec une base vide.\n";
            }
        } catch (const std::exception& erreur) {
            std::cerr << "Erreur : " << erreur.what() << "\n";
            return 1;
        }
    }
    try {
        while (true) {
            afficherMenu();
            const auto choix = lireEntier("Votre choix", 0, 10);
            if (choix == 0) {
                return 0;
            }
            try {
                switch (choix) {
                    case 1: creerCarte(etat); break;
                    case 2: recharger(etat); break;
                    case 3: payer(etat); break;
                    case 4: bloquerOuDebloquer(etat); break;
                    case 5: voirCarte(etat); break;
                    case 6: listerCartes(etat); break;
                    case 7: sauvegarderEtat(etat.cartes, etat.fichiers); break;
                    case 8: chargerEtat(etat.cartes, etat.fichiers); break;
                    case 9: afficherRapport(etat.cartes); break;
                    case 10: exporterTableur(etat.cartes, lireTexte("Préfixe des fichiers d'export")); break;
                    default: break;
                }
            } catch (const SaisieInterrompue&) {
                throw;
            } catch (const std::exception& erreur) {
                std::cout << "Erreur : " << erreur.what() << "\n";
            }
        }
    } catch (const SaisieInterrompue&) {
        std::cerr << "\nSaisie interrompue : fin de l'entrée.\n";
        return 2;
    }
}
