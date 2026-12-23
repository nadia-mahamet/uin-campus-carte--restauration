#pragma once

#include <uincampus/restauration/erreurs.hpp>
#include <uincampus/restauration/montant.hpp>
#include <uincampus/restauration/profil_usager.hpp>

namespace uin::restauration {

/// Grille de prix d'un repas selon le profil de l'usager.
///
/// Invariant : un prix est défini pour chacun des trois profils, jamais négatif
/// (garanti par le type Montant).
class Tarif {
public:
    Tarif(Montant etudiant, Montant personnel, Montant visiteur) noexcept
        : etudiant_{etudiant}, personnel_{personnel}, visiteur_{visiteur} {}

    /// Prix d'un repas pour ce profil.
    /// @throws DonneeInvalide si le profil est inconnu.
    [[nodiscard]] Montant prix(ProfilUsager profil) const {
        switch (profil) {
            case ProfilUsager::Etudiant: return etudiant_;
            case ProfilUsager::Personnel: return personnel_;
            case ProfilUsager::Visiteur: return visiteur_;
        }
        throw DonneeInvalide("Profil d'usager inconnu");
    }

private:
    Montant etudiant_;
    Montant personnel_;
    Montant visiteur_;
};

}  // namespace uin::restauration
