#pragma once

#include <string>

namespace uin::restauration {

/// Moyen utilisé pour recharger une carte (classe de base abstraite).
///
/// Rôle : donner une interface commune aux moyens de recharge, afin d'en ajouter
/// un nouveau sans modifier le code existant.
/// Invariant : un moyen a toujours un nom ; les classes dérivées garantissent
/// en plus que leurs informations propres ne sont jamais vides.
class MoyenRecharge {
public:
    virtual ~MoyenRecharge() = default;

    /// Nom du moyen, tel qu'il sera écrit dans les fichiers CSV.
    [[nodiscard]] virtual std::string nom() const = 0;

    /// Informations propres au moyen (opérateur et numéro, référence...).
    /// Chaîne vide si le moyen n'en a pas.
    [[nodiscard]] virtual std::string detail() const = 0;

protected:
    // Copie réservée aux classes dérivées : évite le découpage (slicing).
    MoyenRecharge() = default;
    MoyenRecharge(const MoyenRecharge&) = default;
    MoyenRecharge& operator=(const MoyenRecharge&) = default;
    MoyenRecharge(MoyenRecharge&&) = default;
    MoyenRecharge& operator=(MoyenRecharge&&) = default;
};

/// Recharge en espèces à la caisse.
/// Invariant : aucun, la classe ne contient pas de données.
class Especes final : public MoyenRecharge {
public:
    [[nodiscard]] std::string nom() const override;
    [[nodiscard]] std::string detail() const override;
};

/// Recharge par mobile money.
/// Invariant : l'opérateur n'est pas vide ; le numéro est non vide et composé de chiffres.
class MobileMoney final : public MoyenRecharge {
public:
    /// @throws DonneeInvalide si l'opérateur est vide, ou si le numéro est vide ou non numérique.
    MobileMoney(std::string operateur, std::string numero);

    [[nodiscard]] std::string nom() const override;
    [[nodiscard]] std::string detail() const override;

private:
    std::string operateur_;
    std::string numero_;
};

/// Recharge par virement bancaire.
/// Invariant : la référence du virement n'est pas vide.
class Virement final : public MoyenRecharge {
public:
    /// @throws DonneeInvalide si la référence est vide.
    explicit Virement(std::string reference);

    [[nodiscard]] std::string nom() const override;
    [[nodiscard]] std::string detail() const override;

private:
    std::string reference_;
};

}  // namespace uin::restauration
