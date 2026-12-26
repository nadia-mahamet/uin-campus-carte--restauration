#pragma once

#include <filesystem>
#include <vector>

#include <uincampus/restauration/carte.hpp>

namespace uin::restauration {

/// Chemins des deux fichiers CSV de la persistance.
///
/// Format : séparateur « ; » (lisible dans un tableur en français), une ligne
/// d'en-tête, puis une ligne par carte ou par opération.
struct FichiersCsv {
    std::filesystem::path cartes;      ///< une ligne par carte
    std::filesystem::path operations;  ///< une ligne par opération
};

/// Sauvegarde les cartes et leurs historiques dans deux fichiers CSV.
///
/// Les fichiers sont d'abord écrits sous un nom temporaire (".tmp") puis
/// renommés : un échec d'écriture ne détruit donc pas la sauvegarde précédente.
///
/// @throws DonneeInvalide si un champ contient « ; » ou un saut de ligne, ou si
///         un fichier ne peut pas être écrit.
void sauvegarder(const std::vector<Carte>& cartes, const FichiersCsv& fichiers);

/// Recharge les cartes sauvegardées par `sauvegarder`.
///
/// Chaque carte est recréée, puis son historique est rejoué avec `recharger` et
/// `payer` : les invariants de `Carte` (solde, plafonds, titulaire) sont donc
/// revérifiés. Un fichier invalide est refusé en entier : rien n'est retourné.
///
/// @throws DonneeInvalide avec le nom du fichier, le numéro de ligne et la cause.
[[nodiscard]] std::vector<Carte> charger(const FichiersCsv& fichiers);

}  // namespace uin::restauration
