#pragma once

#include <uincampus/erreurs.hpp>

namespace uin::restauration {

/// Erreur de base du module restauration.
/// Rôle : regrouper toutes les erreurs métier du module sous uin::ErreurUIN (socle).
class ErreurRestauration : public uin::ErreurUIN {
public:
    using uin::ErreurUIN::ErreurUIN;
};

/// Le solde de la carte ne couvre pas le prix du repas.
class SoldeInsuffisant : public ErreurRestauration {
public:
    using ErreurRestauration::ErreurRestauration;
};

/// L'opération est refusée parce que la carte est bloquée.
class CarteBloquee : public ErreurRestauration {
public:
    using ErreurRestauration::ErreurRestauration;
};

/// Un plafond est dépassé (solde maximal ou nombre de repas par jour).
class PlafondDepasse : public ErreurRestauration {
public:
    using ErreurRestauration::ErreurRestauration;
};

/// Une donnée est invalide ou incohérente (montant négatif, champ vide...).
class DonneeInvalide : public ErreurRestauration {
public:
    using ErreurRestauration::ErreurRestauration;
};

}  // namespace uin::restauration
