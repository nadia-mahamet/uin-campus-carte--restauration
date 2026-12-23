#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <uincampus/matricule.hpp>
#include <uincampus/restauration/montant.hpp>
#include <uincampus/restauration/moyen_recharge.hpp>
#include <uincampus/restauration/operation.hpp>
#include <uincampus/restauration/plafonds.hpp>
#include <uincampus/restauration/profil_usager.hpp>
#include <uincampus/restauration/tarif.hpp>

namespace uin::restauration {

/// Identifiant d'une carte campus.
/// Invariant : la valeur n'est jamais vide.
class IdCarte {
public:
    /// @throws DonneeInvalide si la valeur est vide.
    explicit IdCarte(std::string valeur);

    [[nodiscard]] const std::string& valeur() const noexcept { return valeur_; }

    friend bool operator==(const IdCarte&, const IdCarte&) = default;
    friend auto operator<=>(const IdCarte&, const IdCarte&) = default;

private:
    std::string valeur_;
};

/// Carte campus rechargeable du restaurant universitaire.
///
/// Invariants, établis par le constructeur et préservés par chaque méthode :
///  - 0 <= solde <= solde maximal des plafonds ;
///  - le solde égale la somme des recharges moins la somme des paiements de l'historique ;
///  - une carte Etudiant ou Personnel a un titulaire (matricule du socle) ;
///    une carte Visiteur n'en a pas.
///
/// Garantie des méthodes qui modifient la carte (recharger, payer) : garantie forte.
/// Si elles lèvent une exception, le solde et l'historique sont inchangés.
class Carte {
public:
    /// @throws DonneeInvalide si le titulaire ne correspond pas au profil (voir l'invariant).
    Carte(IdCarte id, ProfilUsager profil, std::optional<uin::Matricule> titulaire, Plafonds plafonds);

    [[nodiscard]] const IdCarte& id() const noexcept { return id_; }
    [[nodiscard]] ProfilUsager profil() const noexcept { return profil_; }
    [[nodiscard]] const std::optional<uin::Matricule>& titulaire() const noexcept { return titulaire_; }
    [[nodiscard]] const Plafonds& plafonds() const noexcept { return plafonds_; }
    [[nodiscard]] Montant solde() const noexcept { return solde_; }
    [[nodiscard]] bool estBloquee() const noexcept { return bloquee_; }
    [[nodiscard]] const std::vector<Operation>& historique() const noexcept { return historique_; }

    /// Bloque la carte : elle ne peut plus payer. Sans effet si elle est déjà bloquée.
    void bloquer() noexcept { bloquee_ = true; }

    /// Débloque la carte. Sans effet si elle n'est pas bloquée.
    void debloquer() noexcept { bloquee_ = false; }

    /// Ajoute `montant` au solde. Une carte bloquée peut être rechargée.
    /// @pre `moyen` n'est pas nul.
    /// @throws DonneeInvalide si `moyen` est nul.
    /// @throws PlafondDepasse si le nouveau solde dépasserait le solde maximal.
    void recharger(Montant montant, std::shared_ptr<const MoyenRecharge> moyen, Instant instant);

    /// Paie un repas au prix du tarif pour le profil de la carte. Renvoie le prix débité.
    /// @throws CarteBloquee si la carte est bloquée.
    /// @throws PlafondDepasse si le nombre de repas du jour est déjà atteint.
    /// @throws SoldeInsuffisant si le solde ne couvre pas le prix.
    Montant payer(const Tarif& tarif, Instant instant);

    /// Nombre de repas payés le jour de `instant`.
    [[nodiscard]] int repasDuJour(Instant instant) const;

private:
    IdCarte id_;
    ProfilUsager profil_;
    std::optional<uin::Matricule> titulaire_;
    Plafonds plafonds_;
    Montant solde_;
    bool bloquee_{false};
    std::vector<Operation> historique_;
};

}  // namespace uin::restauration
