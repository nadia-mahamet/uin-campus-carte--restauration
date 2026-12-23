#include <uincampus/restauration/carte.hpp>

#include <algorithm>
#include <chrono>
#include <utility>

#include <uincampus/restauration/erreurs.hpp>

namespace uin::restauration {

IdCarte::IdCarte(std::string valeur) : valeur_{std::move(valeur)} {
    if (valeur_.empty()) {
        throw DonneeInvalide("Identifiant de carte vide");
    }
}

Carte::Carte(IdCarte id, ProfilUsager profil, std::optional<uin::Matricule> titulaire, Plafonds plafonds)
    : id_{std::move(id)},
      profil_{profil},
      titulaire_{std::move(titulaire)},
      plafonds_{plafonds} {
    const bool visiteur = profil_ == ProfilUsager::Visiteur;
    if (!visiteur && !titulaire_) {
        throw DonneeInvalide("Une carte étudiant ou personnel doit avoir un titulaire");
    }
    if (visiteur && titulaire_) {
        throw DonneeInvalide("Une carte visiteur n'a pas de titulaire");
    }
}

void Carte::recharger(Montant montant, std::shared_ptr<const MoyenRecharge> moyen, Instant instant) {
    if (!moyen) {
        throw DonneeInvalide("Une recharge doit indiquer son moyen de recharge");
    }
    // Toutes les vérifications précèdent la modification : garantie forte.
    const Montant nouveauSolde = solde_ + montant;
    if (nouveauSolde > plafonds_.soldeMax()) {
        throw PlafondDepasse("Solde maximal dépassé : " + std::to_string(nouveauSolde.fcfa()) + " FCFA pour un maximum de " +
                             std::to_string(plafonds_.soldeMax().fcfa()) + " FCFA");
    }
    historique_.emplace_back(TypeOperation::Recharge, montant, instant, std::move(moyen));
    solde_ = nouveauSolde;
}

Montant Carte::payer(const Tarif& tarif, Instant instant) {
    if (bloquee_) {
        throw CarteBloquee("Carte bloquée : paiement refusé");
    }
    if (repasDuJour(instant) >= plafonds_.repasParJour()) {
        throw PlafondDepasse("Nombre de repas par jour atteint : " + std::to_string(plafonds_.repasParJour()));
    }
    const Montant prix = tarif.prix(profil_);
    if (prix > solde_) {
        throw SoldeInsuffisant("Solde insuffisant : " + std::to_string(solde_.fcfa()) + " FCFA pour un repas à " +
                               std::to_string(prix.fcfa()) + " FCFA");
    }
    const Montant nouveauSolde = solde_ - prix;
    historique_.emplace_back(TypeOperation::Paiement, prix, instant);
    solde_ = nouveauSolde;
    return prix;
}

int Carte::repasDuJour(Instant instant) const {
    const auto jour = std::chrono::floor<std::chrono::days>(instant);
    const auto estRepasDuJour = [jour](const Operation& op) {
        return op.type() == TypeOperation::Paiement && std::chrono::floor<std::chrono::days>(op.instant()) == jour;
    };
    return static_cast<int>(std::ranges::count_if(historique_, estRepasDuJour));
}

}  // namespace uin::restauration
