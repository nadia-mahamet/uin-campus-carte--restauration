// Programme de vérification du domaine (niveau de base) :
// chaque cas affiche OK ou ECHEC, le code de retour vaut 1 si un cas échoue.
// Il couvre le domaine ; l'aller-retour par fichier sera ajouté avec la persistance.

#include <chrono>
#include <functional>
#include <iostream>
#include <memory>
#include <string>

#include <uincampus/restauration/carte.hpp>
#include <uincampus/restauration/erreurs.hpp>

using namespace uin::restauration;

namespace {

int echecs = 0;

void verifier(const std::string& cas, bool condition) {
    std::cout << (condition ? "OK     " : "ECHEC  ") << cas << '\n';
    if (!condition) {
        ++echecs;
    }
}

template <typename Erreur>
bool leve(const std::function<void()>& action) {
    try {
        action();
    } catch (const Erreur&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

const Instant midi = std::chrono::sys_days{std::chrono::year{2026} / 12 / 1} + std::chrono::hours{12};
const Instant lendemain = midi + std::chrono::hours{24};
const Tarif tarif{Montant{500}, Montant{1000}, Montant{1500}};

Carte carteEtudiant(int repasParJour = 2) {
    return Carte{IdCarte{"C0001"}, ProfilUsager::Etudiant, uin::Matricule{"UIN-2026-001"},
                 Plafonds{Montant{10000}, repasParJour}};
}

}  // namespace

int main() {
    const auto especes = std::make_shared<const Especes>();

    {
        Carte c = carteEtudiant();
        c.recharger(Montant{500}, especes, midi);
        c.payer(tarif, midi);
        verifier("paiement avec un solde égal au prix : solde à zéro", c.solde() == Montant{});
    }
    {
        Carte c = carteEtudiant();
        c.recharger(Montant{400}, especes, midi);
        const bool leve_ = leve<SoldeInsuffisant>([&] { c.payer(tarif, midi); });
        verifier("solde insuffisant : refus, solde et historique inchangés",
                 leve_ && c.solde() == Montant{400} && c.historique().size() == 1);
    }
    {
        Carte c = carteEtudiant();
        c.recharger(Montant{2000}, especes, midi);
        c.bloquer();
        const bool leve_ = leve<CarteBloquee>([&] { c.payer(tarif, midi); });
        verifier("carte bloquée : paiement refusé, solde inchangé", leve_ && c.solde() == Montant{2000});
        c.debloquer();
        c.payer(tarif, midi);
        verifier("carte débloquée : le paiement réussit", c.solde() == Montant{1500});
    }
    {
        Carte c = carteEtudiant();
        c.recharger(Montant{10000}, especes, midi);
        verifier("recharge atteignant exactement le solde maximal", c.solde() == Montant{10000});
        const bool leve_ = leve<PlafondDepasse>([&] { c.recharger(Montant{1}, especes, midi); });
        verifier("recharge dépassant le solde maximal : refus, solde inchangé", leve_ && c.solde() == Montant{10000});
    }
    {
        Carte c = carteEtudiant(2);
        c.recharger(Montant{5000}, especes, midi);
        c.payer(tarif, midi);
        c.payer(tarif, midi);
        const bool leve_ = leve<PlafondDepasse>([&] { c.payer(tarif, midi); });
        verifier("troisième repas du jour refusé (plafond de 2)", leve_ && c.repasDuJour(midi) == 2);
        c.payer(tarif, lendemain);
        verifier("le lendemain, le quota est remis à zéro", c.repasDuJour(lendemain) == 1);
    }
    verifier("montant négatif refusé", leve<DonneeInvalide>([] { const Montant m{-1}; (void)m; }));
    verifier("carte étudiant sans titulaire refusée", leve<DonneeInvalide>([] {
                 const Carte c{IdCarte{"C0002"}, ProfilUsager::Etudiant, std::nullopt, Plafonds{Montant{1000}, 1}};
             }));
    verifier("recharge mobile money avec numéro non numérique refusée",
             leve<DonneeInvalide>([] { const MobileMoney m{"operateurA", "9x00"}; }));
    {
        Carte visiteur{IdCarte{"C0003"}, ProfilUsager::Visiteur, std::nullopt, Plafonds{Montant{5000}, 1}};
        visiteur.recharger(Montant{3000}, std::make_shared<const Virement>("VIR-42"), midi);
        visiteur.payer(tarif, midi);
        verifier("carte visiteur : le repas est facturé au tarif visiteur", visiteur.solde() == Montant{1500});
    }

    std::cout << (echecs == 0 ? "\nTous les cas passent.\n" : "\nDes cas échouent.\n");
    return echecs == 0 ? 0 : 1;
}
