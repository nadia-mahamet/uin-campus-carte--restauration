// Programme de vérification du domaine (niveau de base) :
// chaque cas affiche OK ou ECHEC, le code de retour vaut 1 si un cas échoue.
// Il couvre le domaine ; l'aller-retour par fichier sera ajouté avec la persistance.

#include <chrono>
#include <cstdint>
#include <exception>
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

int main() try {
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

    // ------------------------------------------------------------------
    // Cas ajoutés par le responsable qualité (revue du 23 décembre 2026)
    // ------------------------------------------------------------------
    {
        Carte c{IdCarte{"C0004"}, ProfilUsager::Personnel, uin::Matricule{"UIN-2026-004"},
                Plafonds{Montant{10000}, 3}};
        c.recharger(Montant{3000}, especes, midi);
        const Montant debite = c.payer(tarif, midi);
        verifier("carte personnel : le repas est facturé au tarif personnel (1000 F)",
                 debite == Montant{1000} && c.solde() == Montant{2000});
    }
    {
        Carte c = carteEtudiant();
        c.recharger(Montant{1000}, especes, midi);
        verifier("payer renvoie le prix débité", c.payer(tarif, midi) == Montant{500});
    }
    {
        Carte c = carteEtudiant(5);
        c.recharger(Montant{3000}, especes, midi);
        c.recharger(Montant{2000}, std::make_shared<const MobileMoney>("operateurA", "90123456"), midi);
        c.recharger(Montant{1000}, std::make_shared<const Virement>("VIR-7"), midi);
        c.payer(tarif, midi);
        c.payer(tarif, midi);
        std::int64_t somme = 0;
        for (const Operation& op : c.historique()) {
            somme += (op.type() == TypeOperation::Recharge ? 1 : -1) * op.montant().fcfa();
        }
        verifier("historique : 3 recharges et 2 paiements enregistrés dans l'ordre",
                 c.historique().size() == 5 && c.historique()[0].type() == TypeOperation::Recharge
                     && c.historique()[3].type() == TypeOperation::Paiement);
        verifier("invariant : solde = somme des recharges - somme des paiements",
                 somme == c.solde().fcfa() && c.solde() == Montant{5000});
        verifier("les recharges mémorisent leur moyen, les paiements non",
                 c.historique()[1].moyen() != nullptr && !c.historique()[1].moyen()->nom().empty()
                     && c.historique()[4].moyen() == nullptr);
    }
    {
        Carte c = carteEtudiant();
        c.bloquer();
        c.recharger(Montant{700}, especes, midi);
        verifier("une carte bloquée peut être rechargée (comportement documenté)",
                 c.estBloquee() && c.solde() == Montant{700});
    }
    {
        Carte c = carteEtudiant();
        c.recharger(Montant{900}, especes, midi);
        const bool leve_ = leve<DonneeInvalide>([&] { c.recharger(Montant{100}, nullptr, midi); });
        verifier("recharge sans moyen de paiement : refus, carte inchangée",
                 leve_ && c.solde() == Montant{900} && c.historique().size() == 1);
    }
    verifier("identifiant de carte vide refusé", leve<DonneeInvalide>([] { const IdCarte id{""}; (void)id; }));
    verifier("carte visiteur avec titulaire refusée", leve<DonneeInvalide>([] {
                 const Carte c{IdCarte{"C0005"}, ProfilUsager::Visiteur, uin::Matricule{"UIN-2026-005"},
                               Plafonds{Montant{1000}, 1}};
             }));
    verifier("plafonds invalides refusés (solde maximal nul, zéro repas par jour)",
             leve<DonneeInvalide>([] { const Plafonds p{Montant{}, 1}; })
                 && leve<DonneeInvalide>([] { const Plafonds p{Montant{1000}, 0}; }));
    verifier("montants : addition correcte, soustraction négative refusée",
             Montant{100} + Montant{50} == Montant{150}
                 && leve<DonneeInvalide>([] { (void)(Montant{100} - Montant{200}); }));

    std::cout << (echecs == 0 ? "\nTous les cas passent.\n" : "\nDes cas échouent.\n");
    return echecs == 0 ? 0 : 1;
} catch (const std::exception& e) {
    // Ajout qualité : une exception inattendue est signalée au lieu d'arrêter brutalement le programme.
    std::cout << "ECHEC  exception inattendue : " << e.what() << '\n';
    return 1;
}
