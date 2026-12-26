#include <uincampus/restauration/stockage_csv.hpp>

#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <uincampus/restauration/erreurs.hpp>

namespace uin::restauration {

namespace {

constexpr char separateur = ';';
constexpr std::string_view enteteCartes = "id;profil;titulaire;solde_max;repas_par_jour;bloquee";
constexpr std::string_view enteteOperations = "id_carte;instant;type;montant;moyen;detail";

/// Une ligne lue dans un fichier, avec son numéro (la première ligne est la 1).
struct LigneCsv {
    std::size_t numero;
    std::vector<std::string> champs;
};

[[noreturn]] void refuser(const std::filesystem::path& fichier, std::size_t ligne,
                          const std::string& cause) {
    throw DonneeInvalide(fichier.string() + ", ligne " + std::to_string(ligne) + " : " + cause);
}

std::vector<std::string> decouper(const std::string& ligne) {
    std::vector<std::string> champs;
    std::string courant;
    for (const char c : ligne) {
        if (c == separateur) {
            champs.push_back(courant);
            courant.clear();
        } else {
            courant.push_back(c);
        }
    }
    champs.push_back(courant);
    return champs;
}

template <typename Entier>
Entier lireEntier(const std::string& texte, const char* nomChamp) {
    Entier valeur{};
    const char* debut = texte.data();
    const char* fin = debut + texte.size();
    const auto [position, erreur] = std::from_chars(debut, fin, valeur);
    if (texte.empty() || erreur != std::errc{} || position != fin) {
        throw DonneeInvalide(std::string{"Entier invalide pour « "} + nomChamp + " » : « " + texte +
                             " »");
    }
    return valeur;
}

std::string nomType(TypeOperation type) {
    switch (type) {
        case TypeOperation::Recharge: return "recharge";
        case TypeOperation::Paiement: return "paiement";
        case TypeOperation::Annulation: return "annulation";
    }
    return "inconnu";
}

ProfilUsager lireProfil(const std::string& texte) {
    for (const ProfilUsager profil :
         {ProfilUsager::Etudiant, ProfilUsager::Personnel, ProfilUsager::Visiteur}) {
        if (nom(profil) == texte) {
            return profil;
        }
    }
    throw DonneeInvalide("Profil inconnu : « " + texte + " »");
}

std::shared_ptr<const MoyenRecharge> creerMoyen(const std::string& nomMoyen,
                                                const std::string& detailMoyen) {
    if (nomMoyen == "especes") {
        return std::make_shared<Especes>();
    }
    if (nomMoyen == "virement") {
        return std::make_shared<Virement>(detailMoyen);
    }
    if (nomMoyen == "mobile_money") {
        // Le détail s'écrit « opérateur numéro » : le numéro suit le dernier espace.
        const auto espace = detailMoyen.rfind(' ');
        if (espace == std::string::npos) {
            throw DonneeInvalide("Détail de mobile money invalide : « " + detailMoyen + " »");
        }
        return std::make_shared<MobileMoney>(detailMoyen.substr(0, espace),
                                             detailMoyen.substr(espace + 1));
    }
    throw DonneeInvalide("Moyen de recharge inconnu : « " + nomMoyen + " »");
}

void ajouterLigne(std::string& texte, const std::vector<std::string>& champs) {
    bool premier = true;
    for (const std::string& champ : champs) {
        if (champ.find_first_of(";\r\n") != std::string::npos) {
            throw DonneeInvalide("Champ incompatible avec le format CSV : « " + champ + " »");
        }
        if (!premier) {
            texte += separateur;
        }
        texte += champ;
        premier = false;
    }
    texte += '\n';
}

void ecrire(const std::filesystem::path& chemin, const std::string& texte) {
    std::ofstream flux{chemin, std::ios::binary | std::ios::trunc};
    flux << texte;
    flux.close();
    if (!flux) {
        throw DonneeInvalide("Écriture impossible : " + chemin.string());
    }
}

std::vector<LigneCsv> lireFichier(const std::filesystem::path& fichier, std::string_view entete,
                                  std::size_t nbChamps) {
    std::ifstream flux{fichier};
    if (!flux) {
        throw DonneeInvalide("Impossible d'ouvrir le fichier : " + fichier.string());
    }
    std::vector<LigneCsv> lignes;
    std::string ligne;
    std::size_t numero = 0;
    while (std::getline(flux, ligne)) {
        ++numero;
        if (!ligne.empty() && ligne.back() == '\r') {
            ligne.pop_back();
        }
        if (numero == 1) {
            if (ligne != entete) {
                refuser(fichier, numero, "en-tête incorrect (attendu : " + std::string{entete} + ")");
            }
            continue;
        }
        if (ligne.empty()) {
            continue;
        }
        std::vector<std::string> champs = decouper(ligne);
        if (champs.size() != nbChamps) {
            refuser(fichier, numero,
                    "nombre de colonnes incorrect (" + std::to_string(champs.size()) +
                        " au lieu de " + std::to_string(nbChamps) + ")");
        }
        lignes.push_back(LigneCsv{numero, std::move(champs)});
    }
    if (numero == 0) {
        refuser(fichier, 1, "fichier vide");
    }
    return lignes;
}

}  // namespace

void sauvegarder(const std::vector<Carte>& cartes, const FichiersCsv& fichiers) {
    std::string texteCartes{enteteCartes};
    texteCartes += '\n';
    std::string texteOperations{enteteOperations};
    texteOperations += '\n';

    for (const Carte& carte : cartes) {
        ajouterLigne(texteCartes,
                     {carte.id().valeur(), std::string{nom(carte.profil())},
                      carte.titulaire() ? carte.titulaire()->texte() : std::string{},
                      std::to_string(carte.plafonds().soldeMax().fcfa()),
                      std::to_string(carte.plafonds().repasParJour()),
                      carte.estBloquee() ? "1" : "0"});

        for (const Operation& operation : carte.historique()) {
            const auto& moyen = operation.moyen();
            // L'instant est enregistré en nombre de ticks de l'horloge : l'aller-retour est exact.
            ajouterLigne(texteOperations,
                         {carte.id().valeur(),
                          std::to_string(operation.instant().time_since_epoch().count()),
                          nomType(operation.type()), std::to_string(operation.montant().fcfa()),
                          moyen ? moyen->nom() : std::string{},
                          moyen ? moyen->detail() : std::string{}});
        }
    }

    auto temporaireCartes = fichiers.cartes;
    temporaireCartes += ".tmp";
    auto temporaireOperations = fichiers.operations;
    temporaireOperations += ".tmp";

    ecrire(temporaireCartes, texteCartes);
    ecrire(temporaireOperations, texteOperations);
    std::filesystem::rename(temporaireCartes, fichiers.cartes);
    std::filesystem::rename(temporaireOperations, fichiers.operations);
}

std::vector<Carte> charger(const FichiersCsv& fichiers) {
    std::vector<Carte> cartes;
    std::vector<bool> bloquees;
    std::map<std::string, std::size_t> index;

    // 1. Les cartes.
    for (const LigneCsv& ligne : lireFichier(fichiers.cartes, enteteCartes, 6)) {
        try {
            const std::vector<std::string>& c = ligne.champs;
            if (index.contains(c[0])) {
                throw DonneeInvalide("Identifiant de carte en double : « " + c[0] + " »");
            }
            std::optional<uin::Matricule> titulaire;
            if (!c[2].empty()) {
                titulaire = uin::Matricule{c[2]};
            }
            const Plafonds plafonds{Montant{lireEntier<std::int64_t>(c[3], "solde_max")},
                                    lireEntier<int>(c[4], "repas_par_jour")};
            const int bloquee = lireEntier<int>(c[5], "bloquee");
            if (bloquee != 0 && bloquee != 1) {
                throw DonneeInvalide("La colonne « bloquee » doit valoir 0 ou 1");
            }
            index[c[0]] = cartes.size();
            cartes.emplace_back(IdCarte{c[0]}, lireProfil(c[1]), std::move(titulaire), plafonds);
            bloquees.push_back(bloquee == 1);
        } catch (const std::exception& erreur) {
            refuser(fichiers.cartes, ligne.numero, erreur.what());
        }
    }

    // 2. Les opérations, rejouées dans l'ordre du fichier.
    for (const LigneCsv& ligne : lireFichier(fichiers.operations, enteteOperations, 6)) {
        try {
            const std::vector<std::string>& c = ligne.champs;
            const auto trouvee = index.find(c[0]);
            if (trouvee == index.end()) {
                throw DonneeInvalide("Carte inconnue : « " + c[0] + " »");
            }
            Carte& carte = cartes[trouvee->second];
            const Instant instant{Instant::duration{lireEntier<Instant::duration::rep>(c[1], "instant")}};
            const Montant montant{lireEntier<std::int64_t>(c[3], "montant")};

            if (c[2] == "recharge") {
                carte.recharger(montant, creerMoyen(c[4], c[5]), instant);
            } else if (c[2] == "paiement") {
                // Le prix payé est celui de l'opération sauvegardée, quel que soit le profil.
                const Tarif prixPaye{montant, montant, montant};
                static_cast<void>(carte.payer(prixPaye, instant));
            } else if (c[2] == "annulation") {
                throw DonneeInvalide("Les annulations ne sont pas prises en charge");
            } else {
                throw DonneeInvalide("Type d'opération inconnu : « " + c[2] + " »");
            }
        } catch (const std::exception& erreur) {
            refuser(fichiers.operations, ligne.numero, erreur.what());
        }
    }

    // 3. L'état bloqué est appliqué en dernier : une carte bloquée refuserait de rejouer ses paiements.
    for (std::size_t i = 0; i < cartes.size(); ++i) {
        if (bloquees[i]) {
            cartes[i].bloquer();
        }
    }
    return cartes;
}

}  // namespace uin::restauration
