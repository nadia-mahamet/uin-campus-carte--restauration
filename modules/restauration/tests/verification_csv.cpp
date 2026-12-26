// Vérification de la persistance CSV : aller-retour par fichier et fichiers invalides.
// Chaque cas affiche OK ou ECHEC ; le code de retour vaut 0 si tous les cas passent.

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <uincampus/matricule.hpp>
#include <uincampus/restauration/carte.hpp>
#include <uincampus/restauration/stockage_csv.hpp>

using namespace uin::restauration;

namespace {

/// Compte les cas réussis et échoués, et affiche le résultat de chacun.
class Bilan {
public:
    void verifier(bool condition, const std::string& description) {
        std::cout << (condition ? "OK     " : "ECHEC  ") << description << '\n';
        if (!condition) {
            ++echecs_;
        }
    }
    [[nodiscard]] int echecs() const noexcept { return echecs_; }

private:
    int echecs_{0};
};

void ecrireTexte(const std::filesystem::path& chemin, const std::string& texte) {
    std::ofstream flux{chemin, std::ios::binary | std::ios::trunc};
    flux << texte;
}

bool memeOperation(const Operation& a, const Operation& b) {
    const auto nomMoyen = [](const Operation& o) {
        return o.moyen() ? o.moyen()->nom() : std::string{};
    };
    const auto detailMoyen = [](const Operation& o) {
        return o.moyen() ? o.moyen()->detail() : std::string{};
    };
    return a.type() == b.type() && a.montant() == b.montant() && a.instant() == b.instant() &&
           nomMoyen(a) == nomMoyen(b) && detailMoyen(a) == detailMoyen(b);
}

bool memeCarte(const Carte& a, const Carte& b) {
    if (!(a.id() == b.id()) || a.profil() != b.profil() || a.titulaire() != b.titulaire() ||
        a.solde() != b.solde() || a.estBloquee() != b.estBloquee() ||
        a.plafonds().soldeMax() != b.plafonds().soldeMax() ||
        a.plafonds().repasParJour() != b.plafonds().repasParJour() ||
        a.historique().size() != b.historique().size()) {
        return false;
    }
    return std::ranges::equal(a.historique(), b.historique(), memeOperation);
}

std::vector<Carte> creerCartes() {
    uin::Matricule::Generateur generateur{2026};
    const Tarif tarif{Montant{100}, Montant{500}, Montant{1000}};
    const Instant debut{std::chrono::seconds{1'800'000'000}};
    const Plafonds plafonds{Montant{50'000}, 3};

    std::vector<Carte> cartes;
    cartes.emplace_back(IdCarte{"C001"}, ProfilUsager::Etudiant, generateur.suivant(), plafonds);
    cartes.emplace_back(IdCarte{"C002"}, ProfilUsager::Personnel, generateur.suivant(), plafonds);
    cartes.emplace_back(IdCarte{"C003"}, ProfilUsager::Visiteur, std::nullopt, plafonds);

    cartes[0].recharger(Montant{5'000}, std::make_shared<MobileMoney>("Airtel", "96000000"),
                        debut + std::chrono::milliseconds{123});
    cartes[0].recharger(Montant{2'000}, std::make_shared<Especes>(),
                        debut + std::chrono::minutes{5});
    static_cast<void>(cartes[0].payer(tarif, debut + std::chrono::minutes{10}));

    cartes[1].recharger(Montant{10'000}, std::make_shared<Virement>("VIR-2026-0042"), debut);
    static_cast<void>(cartes[1].payer(tarif, debut + std::chrono::hours{1}));

    cartes[2].recharger(Montant{1'500}, std::make_shared<Especes>(), debut);
    cartes[2].bloquer();
    return cartes;
}

/// Vrai si le chargement est refusé avec un message qui contient `extrait`.
bool refuse(const FichiersCsv& fichiers, const std::string& extrait) {
    try {
        static_cast<void>(charger(fichiers));
    } catch (const DonneeInvalide& erreur) {
        return std::string{erreur.what()}.find(extrait) != std::string::npos;
    }
    return false;
}

constexpr const char* enteteCartes = "id;profil;titulaire;solde_max;repas_par_jour;bloquee\n";
constexpr const char* enteteOperations = "id_carte;instant;type;montant;moyen;detail\n";
constexpr const char* carteVisiteur = "C001;visiteur;;50000;3;0\n";

}  // namespace

int main() {
    Bilan bilan;
    const auto dossier = std::filesystem::temp_directory_path() / "uin_restauration_csv";
    std::filesystem::create_directories(dossier);
    const FichiersCsv fichiers{dossier / "cartes.csv", dossier / "operations.csv"};

    // Cas 1 : aller-retour par fichier.
    try {
        const std::vector<Carte> cartes = creerCartes();
        sauvegarder(cartes, fichiers);
        const std::vector<Carte> relues = charger(fichiers);
        bool identique = relues.size() == cartes.size();
        for (std::size_t i = 0; identique && i < cartes.size(); ++i) {
            identique = memeCarte(cartes[i], relues[i]);
        }
        bilan.verifier(identique,
                       "aller-retour : cartes, soldes, historiques, moyens et instants identiques");
    } catch (const std::exception& erreur) {
        bilan.verifier(false, std::string{"aller-retour : exception inattendue : "} + erreur.what());
    }

    // Cas 2 : la sauvegarde remplace une sauvegarde précédente.
    try {
        sauvegarder({}, fichiers);
        bilan.verifier(charger(fichiers).empty(), "sauvegarde d'une liste vide puis rechargement");
    } catch (const std::exception& erreur) {
        bilan.verifier(false, std::string{"liste vide : exception inattendue : "} + erreur.what());
    }

    // Cas d'erreur : des fichiers invalides, chacun refusé avec son numéro de ligne.
    ecrireTexte(fichiers.cartes, std::string{enteteCartes} + carteVisiteur);

    ecrireTexte(fichiers.operations,
                std::string{enteteOperations} + "C001;1000;recharge;abc;especes;\n");
    bilan.verifier(refuse(fichiers, "ligne 2"), "montant non numérique : fichier refusé, ligne indiquée");

    ecrireTexte(fichiers.operations,
                std::string{enteteOperations} + "C999;1000;recharge;500;especes;\n");
    bilan.verifier(refuse(fichiers, "Carte inconnue"), "opération sur une carte inconnue refusée");

    ecrireTexte(fichiers.operations, std::string{enteteOperations} + "C001;1000;paiement;500;;\n");
    bilan.verifier(refuse(fichiers, "ligne 2"), "paiement sans solde suffisant refusé (donnée incohérente)");

    ecrireTexte(fichiers.operations,
                std::string{enteteOperations} + "C001;1000;recharge;500;cheque;\n");
    bilan.verifier(refuse(fichiers, "Moyen de recharge inconnu"), "moyen de recharge inconnu refusé");

    ecrireTexte(fichiers.operations,
                std::string{enteteOperations} + "C001;1000;recharge;99999999;especes;\n");
    bilan.verifier(refuse(fichiers, "ligne 2"), "recharge au-delà du solde maximal refusée");

    ecrireTexte(fichiers.operations, std::string{enteteOperations} + "C001;1000;recharge;500\n");
    bilan.verifier(refuse(fichiers, "nombre de colonnes"), "ligne avec colonnes manquantes refusée");

    ecrireTexte(fichiers.operations, "mauvais;en-tete\n");
    bilan.verifier(refuse(fichiers, "en-tête"), "en-tête incorrect refusé");

    ecrireTexte(fichiers.operations, std::string{enteteOperations});
    ecrireTexte(fichiers.cartes,
                std::string{enteteCartes} + carteVisiteur + "C001;visiteur;;50000;3;0\n");
    bilan.verifier(refuse(fichiers, "ligne 3"), "identifiant de carte en double refusé");

    ecrireTexte(fichiers.cartes, std::string{enteteCartes} + "C001;etudiant;;50000;3;0\n");
    bilan.verifier(refuse(fichiers, "ligne 2"), "carte étudiant sans titulaire refusée");

    ecrireTexte(fichiers.cartes, std::string{enteteCartes} + "C001;invite;;50000;3;0\n");
    bilan.verifier(refuse(fichiers, "Profil inconnu"), "profil inconnu refusé");

    const FichiersCsv absents{dossier / "absent_cartes.csv", dossier / "absent_operations.csv"};
    bilan.verifier(refuse(absents, "Impossible d'ouvrir"), "fichier absent refusé avec un message clair");

    std::filesystem::remove_all(dossier);
    std::cout << (bilan.echecs() == 0 ? "Tous les cas passent." : "Des cas échouent.") << '\n';
    return bilan.echecs() == 0 ? 0 : 1;
}
