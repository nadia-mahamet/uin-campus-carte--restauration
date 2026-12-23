#include <uincampus/restauration/operation.hpp>

#include <utility>

#include <uincampus/restauration/erreurs.hpp>

namespace uin::restauration {

Operation::Operation(TypeOperation type, Montant montant, Instant instant,
                     std::shared_ptr<const MoyenRecharge> moyen)
    : type_{type}, montant_{montant}, instant_{instant}, moyen_{std::move(moyen)} {
    const bool estRecharge = type_ == TypeOperation::Recharge;
    if (estRecharge && !moyen_) {
        throw DonneeInvalide("Une recharge doit indiquer son moyen de recharge");
    }
    if (!estRecharge && moyen_) {
        throw DonneeInvalide("Seule une recharge porte un moyen de recharge");
    }
}

}  // namespace uin::restauration
