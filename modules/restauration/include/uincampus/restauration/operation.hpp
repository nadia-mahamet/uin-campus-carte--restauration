#pragma once

#include <chrono>
#include <memory>

#include <uincampus/restauration/montant.hpp>
#include <uincampus/restauration/moyen_recharge.hpp>

namespace uin::restauration {

/// Instant d'une opération.
using Instant = std::chrono::system_clock::time_point;

/// Nature d'une opération sur une carte.
enum class TypeOperation : unsigned char { Recharge, Paiement, Annulation };

/// Ligne de l'historique d'une carte. Ne change plus après sa construction.
///
/// Invariant : une recharge porte toujours un moyen de recharge ; un paiement
/// ou une annulation n'en porte jamais.
class Operation {
public:
    /// @throws DonneeInvalide si le moyen ne correspond pas au type (voir l'invariant).
    Operation(TypeOperation type, Montant montant, Instant instant,
              std::shared_ptr<const MoyenRecharge> moyen = nullptr);

    [[nodiscard]] TypeOperation type() const noexcept { return type_; }
    [[nodiscard]] Montant montant() const noexcept { return montant_; }
    [[nodiscard]] Instant instant() const noexcept { return instant_; }

    /// Moyen de recharge ; nul sauf pour une recharge.
    [[nodiscard]] const std::shared_ptr<const MoyenRecharge>& moyen() const noexcept { return moyen_; }

private:
    TypeOperation type_;
    Montant montant_;
    Instant instant_;
    std::shared_ptr<const MoyenRecharge> moyen_;
};

}  // namespace uin::restauration
