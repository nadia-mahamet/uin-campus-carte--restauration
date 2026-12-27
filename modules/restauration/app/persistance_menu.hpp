#pragma once

// Fonctions du menu console liées à la persistance CSV et au rapport.
// Ce fichier est inclus uniquement par app/main.cpp.

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <uincampus/restauration/carte.hpp>
#include <uincampus/restauration/stockage_csv.hpp>

namespace uin::restauration {

/// Fichiers « PREFIXE_cartes.csv » et « PREFIXE_operations.csv ».
inline FichiersCsv fichiersAvecPrefixe(const std::string& prefixe) {
    return FichiersCsv{prefixe + "_cartes.csv", prefixe + "_operations.csv"};
}

/// Sauvegarde toutes les cartes (choix 7 du menu).
/// @throws DonneeInvalide si l'écriture échoue.
inline void sauvegarderEtat(const std::map<std::string, Carte>& cartes, const FichiersCsv& fichiers) {
    std::vector<Carte> liste;
    liste.reserve(cartes.size());
    for (const auto& entree : cartes) {
        liste.push_back(entree.second);
    }
    sauvegarder(liste, fichiers);
    std::cout << "Sauvegarde effectuée : " << liste.size() << " carte(s) dans "
              << fichiers.cartes.string() << " et " << fichiers.operations.string() << ".\n";
}

/// Remplace les cartes en mémoire par celles des fichiers (choix 8 du menu).
/// Si les fichiers sont invalides, une exception est levée et les cartes en
/// mémoire restent inchangées.
/// @throws DonneeInvalide avec le fichier, la ligne et la cause.
inline void chargerEtat(std::map<std::string, Carte>& cartes, const FichiersCsv& fichiers) {
    std::vector<Carte> liste = charger(fichiers);
    std::map<std::string, Carte> nouvelles;
    for (Carte& carte : liste) {
        const std::string id = carte.id().valeur();
        nouvelles.emplace(id, std::move(carte));
    }
    cartes = std::move(nouvelles);
    std::cout << "Chargement effectué : " << cartes.size() << " carte(s) lue(s) dans "
              << fichiers.cartes.string() << " et " << fichiers.operations.string() << ".\n";
}

/// Charge les fichiers au démarrage s'ils existent.
/// @return faux si aucun des deux fichiers n'existe (on démarre avec une base vide).
/// @throws DonneeInvalide si les fichiers existent mais sont invalides.
inline bool chargerSiPresents(std::map<std::string, Carte>& cartes, const FichiersCsv& fichiers) {
    if (!std::filesystem::exists(fichiers.cartes) && !std::filesystem::exists(fichiers.operations)) {
        return false;
    }
    chargerEtat(cartes, fichiers);
    return true;
}

/// Rapport affiché à l'écran (choix 9 du menu) : effectifs, cartes bloquées, soldes.
inline void afficherRapport(const std::map<std::string, Carte>& cartes) {
    if (cartes.empty()) {
        std::cout << "Aucune carte : rien à rapporter.\n";
        return;
    }
    std::array<int, 3> parProfil{};
    int bloquees = 0;
    Montant total;
    for (const auto& entree : cartes) {
        const Carte& carte = entree.second;
        ++parProfil[static_cast<std::size_t>(carte.profil())];
        if (carte.estBloquee()) {
            ++bloquees;
        }
        total = total + carte.solde();
    }
    const auto plusRiche = std::ranges::max_element(
        cartes, {}, [](const auto& entree) { return entree.second.solde(); });

    std::cout << "\n=== Rapport des cartes ===\n"
              << "Nombre de cartes : " << cartes.size() << " (dont " << bloquees << " bloquée(s))\n"
              << "  étudiants : " << parProfil[static_cast<std::size_t>(ProfilUsager::Etudiant)] << '\n'
              << "  personnel : " << parProfil[static_cast<std::size_t>(ProfilUsager::Personnel)] << '\n'
              << "  visiteurs : " << parProfil[static_cast<std::size_t>(ProfilUsager::Visiteur)] << '\n'
              << "Solde total : " << total << '\n'
              << "Solde le plus élevé : " << plusRiche->first << " (" << plusRiche->second.solde()
              << ")\n";
}

}  // namespace uin::restauration
