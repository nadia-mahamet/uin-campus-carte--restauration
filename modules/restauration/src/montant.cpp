#include <uincampus/restauration/montant.hpp>

#include <ostream>
#include <string>

namespace uin::restauration {

Montant::Montant(std::int64_t fcfa) : fcfa_{fcfa} {
    if (fcfa < 0) {
        throw DonneeInvalide("Montant négatif : " + std::to_string(fcfa));
    }
}

std::ostream& operator<<(std::ostream& os, Montant m) {
    return os << m.fcfa_ << " FCFA";
}

}  // namespace uin::restauration
