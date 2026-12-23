#include <uincampus/restauration/moyen_recharge.hpp>

#include <algorithm>
#include <cctype>
#include <utility>

#include <uincampus/restauration/erreurs.hpp>

namespace uin::restauration {

std::string Especes::nom() const { return "especes"; }
std::string Especes::detail() const { return {}; }

MobileMoney::MobileMoney(std::string operateur, std::string numero)
    : operateur_{std::move(operateur)}, numero_{std::move(numero)} {
    if (operateur_.empty()) {
        throw DonneeInvalide("Opérateur mobile money vide");
    }
    const auto estChiffre = [](unsigned char c) { return std::isdigit(c) != 0; };
    if (numero_.empty() || !std::ranges::all_of(numero_, estChiffre)) {
        throw DonneeInvalide("Numéro mobile money invalide : « " + numero_ + " »");
    }
}

std::string MobileMoney::nom() const { return "mobile_money"; }
std::string MobileMoney::detail() const { return operateur_ + " " + numero_; }

Virement::Virement(std::string reference) : reference_{std::move(reference)} {
    if (reference_.empty()) {
        throw DonneeInvalide("Référence de virement vide");
    }
}

std::string Virement::nom() const { return "virement"; }
std::string Virement::detail() const { return reference_; }

}  // namespace uin::restauration
