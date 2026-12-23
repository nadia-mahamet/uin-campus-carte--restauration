#pragma once

#include <string_view>

namespace uin::restauration {

/// Catégorie d'usager, qui détermine le tarif d'un repas.
/// Invariant : seules les trois valeurs ci-dessous existent.
enum class ProfilUsager : unsigned char { Etudiant, Personnel, Visiteur };

/// Nom du profil, tel qu'il sera écrit dans les fichiers CSV.
[[nodiscard]] constexpr std::string_view nom(ProfilUsager profil) noexcept {
    switch (profil) {
        case ProfilUsager::Etudiant: return "etudiant";
        case ProfilUsager::Personnel: return "personnel";
        case ProfilUsager::Visiteur: return "visiteur";
    }
    return "inconnu";
}

}  // namespace uin::restauration
