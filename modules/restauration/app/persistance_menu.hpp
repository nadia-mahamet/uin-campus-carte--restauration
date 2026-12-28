#pragma once

// Fonctions du menu console liées à la persistance CSV et au rapport.
// Ce fichier est inclus uniquement par app/main.cpp.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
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

// ------------------------------------------------------------------ export

/// Met un champ entre guillemets s'il contient « ; », un guillemet ou un saut de ligne.
inline std::string champCsv(const std::string& valeur) {
    if (valeur.find_first_of(";\"\r\n") == std::string::npos) {
        return valeur;
    }
    std::string resultat{'"'};
    for (const char c : valeur) {
        if (c == '"') {
            resultat += '"';
        }
        resultat += c;
    }
    resultat += '"';
    return resultat;
}

inline std::string ligneCsv(const std::vector<std::string>& champs) {
    std::string ligne;
    for (std::size_t i = 0; i < champs.size(); ++i) {
        if (i > 0) {
            ligne += ';';
        }
        ligne += champCsv(champs[i]);
    }
    ligne += '\n';
    return ligne;
}

inline void ecrireExport(const std::filesystem::path& chemin, const std::string& texte) {
    // Le BOM UTF-8 permet aux tableurs de reconnaître l'encodage.
    constexpr std::string_view bom = "\xEF\xBB\xBF";
    std::ofstream flux{chemin, std::ios::binary | std::ios::trunc};
    flux << bom << texte;
    flux.close();
    if (!flux) {
        throw DonneeInvalide("Écriture impossible : " + chemin.string());
    }
}

/// Exporte deux fichiers lisibles dans un tableur (choix 10 du menu) :
///   PREFIXE_export_cartes.csv      une ligne par carte (profil, titulaire, état, solde)
///   PREFIXE_export_operations.csv  une ligne par opération, avec une date lisible (UTC)
/// Séparateur « ; », montants entiers en FCFA (pas de virgule décimale).
/// @throws DonneeInvalide si un fichier ne peut pas être écrit.
inline void exporterTableur(const std::map<std::string, Carte>& cartes, const std::string& prefixe) {
    const std::filesystem::path fichierCartes = prefixe + "_export_cartes.csv";
    const std::filesystem::path fichierOperations = prefixe + "_export_operations.csv";

    std::string texteCartes = ligneCsv({"carte", "profil", "titulaire", "etat", "solde_fcfa", "nb_operations"});
    std::string texteOperations =
        ligneCsv({"carte", "date_heure_utc", "type", "montant_fcfa", "moyen", "detail"});
    std::size_t nbOperations = 0;

    for (const auto& entree : cartes) {
        const Carte& carte = entree.second;
        texteCartes += ligneCsv({carte.id().valeur(), std::string{nom(carte.profil())},
                                 carte.titulaire() ? carte.titulaire()->texte() : std::string{},
                                 carte.estBloquee() ? "bloquee" : "active",
                                 std::to_string(carte.solde().fcfa()),
                                 std::to_string(carte.historique().size())});
        for (const Operation& operation : carte.historique()) {
            const auto date = std::chrono::floor<std::chrono::seconds>(operation.instant());
            const auto& moyen = operation.moyen();
            std::string type;
            switch (operation.type()) {
                case TypeOperation::Recharge: type = "recharge"; break;
                case TypeOperation::Paiement: type = "paiement"; break;
                case TypeOperation::Annulation: type = "annulation"; break;
            }
            texteOperations += ligneCsv({carte.id().valeur(), std::format("{:%Y-%m-%d %H:%M:%S}", date), type,
                                         std::to_string(operation.montant().fcfa()),
                                         moyen ? moyen->nom() : std::string{},
                                         moyen ? moyen->detail() : std::string{}});
            ++nbOperations;
        }
    }

    ecrireExport(fichierCartes, texteCartes);
    ecrireExport(fichierOperations, texteOperations);
    std::cout << "Export effectué : " << cartes.size() << " carte(s) dans " << fichierCartes.string() << ", "
              << nbOperations << " opération(s) dans " << fichierOperations.string() << ".\n";
}

}  // namespace uin::restauration
