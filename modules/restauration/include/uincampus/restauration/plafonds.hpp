#pragma once

#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/montant.hpp>

namespace uin::restauration {

/// Limites appliquées à une carte : solde maximal et nombre de repas par jour.
///
/// Invariant : le solde maximal est strictement positif et le nombre de repas
/// par jour est supérieur ou égal à 1.
class Plafonds {
public:
    /// @throws DonneeInvalide si une des deux limites n'est pas strictement positive.
    Plafonds(Montant soldeMax, int repasParJour) : soldeMax_{soldeMax}, repasParJour_{repasParJour} {
        if (soldeMax_ == Montant{}) {
            throw DonneeInvalide("Le solde maximal doit être strictement positif");
        }
        if (repasParJour_ < 1) {
            throw DonneeInvalide("Le nombre de repas par jour doit être au moins 1");
        }
    }

    [[nodiscard]] Montant soldeMax() const noexcept { return soldeMax_; }
    [[nodiscard]] int repasParJour() const noexcept { return repasParJour_; }

private:
    Montant soldeMax_;
    int repasParJour_;
};

}  // namespace uin::restauration
