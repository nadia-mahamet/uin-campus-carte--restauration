#pragma once

#include <memory>
#include <string>
#include <vector>

#include "uincampus/ue.hpp"

namespace uin {

class Semestre {
  public:
    Semestre(std::string code, std::string libelle, int annee);

    const std::string &code() const noexcept { return code_; }
    const std::string &libelle() const noexcept { return libelle_; }
    int annee() const noexcept { return annee_; }
    const std::vector<std::shared_ptr<const UE>> &ues() const noexcept {
        return ues_;
    }

    void ajouterUE(std::shared_ptr<const UE> ue);
    std::shared_ptr<const UE> chercher(const std::string &code) const;

  private:
    std::string code_;
    std::string libelle_;
    int annee_;
    std::vector<std::shared_ptr<const UE>> ues_;
};

} // namespace uin
