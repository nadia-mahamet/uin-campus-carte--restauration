#pragma once

#include <cstdint>
#include <iosfwd>
#include <limits>

#include <uincampus/restauration/erreurs.hpp>

namespace uin::restauration {

/// Somme d'argent en francs CFA, représentée par un entier (jamais un double).
///
/// Invariant : la valeur est toujours >= 0 et ne déborde jamais.
/// Le constructeur et les opérateurs le garantissent en levant DonneeInvalide.
class Montant {
public:
    /// Montant nul.
    constexpr Montant() noexcept = default;

    /// @throws DonneeInvalide si fcfa < 0.
    explicit Montant(std::int64_t fcfa);

    [[nodiscard]] constexpr std::int64_t fcfa() const noexcept { return fcfa_; }

    /// @throws DonneeInvalide en cas de débordement.
    [[nodiscard]] friend Montant operator+(Montant a, Montant b) {
        if (a.fcfa_ > std::numeric_limits<std::int64_t>::max() - b.fcfa_) {
            throw DonneeInvalide("Débordement lors de l'addition de montants");
        }
        return Montant{a.fcfa_ + b.fcfa_};
    }

    /// @throws DonneeInvalide si b > a (le résultat serait négatif).
    [[nodiscard]] friend Montant operator-(Montant a, Montant b) {
        if (b.fcfa_ > a.fcfa_) {
            throw DonneeInvalide("Soustraction impossible : le résultat serait négatif");
        }
        return Montant{a.fcfa_ - b.fcfa_};
    }

    friend bool operator==(Montant, Montant) = default;
    friend auto operator<=>(Montant, Montant) = default;

    /// Affiche par exemple « 4500 FCFA ».
    friend std::ostream& operator<<(std::ostream& os, Montant m);

private:
    std::int64_t fcfa_{0};
};

}  // namespace uin::restauration
