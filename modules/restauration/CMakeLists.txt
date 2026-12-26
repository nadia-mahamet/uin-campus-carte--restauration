# Module restauration : carte campus et restaurant universitaire.

add_library(uincampus_restauration
    src/montant.cpp
    src/moyen_recharge.cpp
    src/operation.cpp
    src/carte.cpp
    src/stockage_csv.cpp)
add_library(uin::restauration ALIAS uincampus_restauration)

target_include_directories(uincampus_restauration PUBLIC include)
target_link_libraries(uincampus_restauration
    PUBLIC  uincampus_core
    PRIVATE uincampus_options)

# Application console : menu interactif.
add_executable(uin-restauration app/main.cpp)
target_link_libraries(uin-restauration
    PRIVATE uincampus_restauration uincampus_options)

# Programme de vérification du domaine (voir tests/verification.cpp).
add_executable(uin-restauration-verif tests/verification.cpp)
target_link_libraries(uin-restauration-verif
    PRIVATE uincampus_restauration uincampus_options)
# Verification de la persistance CSV (aller-retour par fichier et fichiers invalides).
add_executable(uin-restauration-verif-csv tests/verification_csv.cpp)
target_link_libraries(uin-restauration-verif-csv
    PRIVATE uincampus_restauration uincampus_options)
