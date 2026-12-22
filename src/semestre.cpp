#include "uincampus/semestre.hpp"

#include <algorithm>
#include <format>
#include <stdexcept>
#include <utility>

namespace uin {

Semestre::Semestre(std::string code, std::string libelle, int annee)
    : code_(std::move(code)), libelle_(std::move(libelle)), annee_(annee) {}

void Semestre::ajouterUE(std::shared_ptr<const UE> ue) {
    if (!ue) {
        throw std::invalid_argument("UE nulle");
    }
    if (chercher(ue->code()) != nullptr) {
        throw std::invalid_argument(std::format(
            "L'UE {} figure déjà dans le semestre {}.", ue->code(), code_));
    }
    ues_.push_back(std::move(ue));
}

std::shared_ptr<const UE> Semestre::chercher(const std::string &code) const {
    auto it = std::find_if(ues_.begin(), ues_.end(),
                           [&code](const std::shared_ptr<const UE> &ue) {
                               return ue->code() == code;
                           });
    if (it == ues_.end()) {
        return nullptr;
    }
    return *it;
}

} // namespace uin
