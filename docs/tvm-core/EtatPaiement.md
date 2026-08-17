# `EtatPaiement.hpp` / `.cpp`

**Fichiers :** `tvm-core/include/EtatPaiement.hpp`, `tvm-core/src/EtatPaiement.cpp`
**Namespace :** `tvm::core`
**Implémente :** `IEtat`

## Rôle
Accumule le montant inséré (pièces successives) jusqu'à atteindre le seuil requis, ou accepte un paiement par carte considéré comme immédiatement complet. C'est l'état où la règle métier centrale du cahier des charges ("montant suffisant avant impression") est appliquée.

```cpp
class EtatPaiement final : public IEtat {
public:
    std::string nom() const override { return "Paiement"; }
    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine, const Evenement& evenement) override;
};
```
Aucun membre : le montant accumulé est stocké dans `MachineEtats` (pas dans l'état lui-même), car il doit survivre à plusieurs insertions successives de pièces, chacune traitée par une invocation *différente* de `traiterEvenement` sur la *même* instance d'`EtatPaiement` — mais aussi car, conceptuellement, "combien d'argent a été inséré" est une propriété de la transaction en cours, pas de l'état de la state machine.

## `traiterEvenement`

```cpp
case TypeEvenement::Piece:
    machine.accumulerMontant(evenement.montant);
    if (machine.montantAccumule() >= ConfigManager::instance().montantMinimumRequis()) {
        return std::make_unique<EtatImpression>();
    }
    return nullptr; // montant encore insuffisant : on reste en Paiement

case TypeEvenement::Carte:
    return std::make_unique<EtatImpression>(); // paiement carte = couvert immédiatement

case TypeEvenement::Panne:
    if (...) return std::make_unique<EtatErreur>(evenement.typePanne);
    return nullptr;

case TypeEvenement::TimeoutInactivite:
    machine.reinitialiserMontant();
    return std::make_unique<EtatIdle>(); // abandon en cours de paiement
```

- **Pièce** : accumule, puis compare au seuil consulté dynamiquement dans le Singleton `ConfigManager` (pas une constante figée) — permet en théorie de changer le tarif à chaud sans recompiler. Si le seuil n'est pas atteint, retourne `nullptr` : la machine reste en `Paiement`, prête à recevoir la prochaine pièce (c'est le seul état du projet où un même type d'événement peut être reçu plusieurs fois consécutivement sans changer d'état).
- **Carte** : simplification volontaire pour cette démo — un paiement par carte est traité comme intégralement couvert dès réception, sans vérification de montant (dans un vrai système, il y aurait un échange avec un terminal de paiement pour confirmer le montant exact prélevé).
- **Panne** : peut survenir pendant le paiement (ex. lecteur de carte défaillant) — transition vers `Erreur`.
- **Timeout** : contrairement à ce qu'on pourrait attendre (`Erreur`), le choix ici est un retour direct à `Idle`, cohérent avec l'exigence explicite du cahier des charges sur le timeout d'inactivité, et avec le comportement identique de `EtatSelectionDestination` face au même événement. `machine.reinitialiserMontant()` : l'argent "virtuellement" inséré est remis à zéro — dans un vrai TVM, ce moment correspondrait au remboursement physique des pièces insérées, hors périmètre de cette simulation.

## Relations avec le reste du projet
Construit par `EtatSelectionDestination::traiterEvenement` (sur `Piece` ou `Carte`). Consulte `ConfigManager::instance().montantMinimumRequis()`. Testé explicitement dans `test_machine_etats.cpp` (`ParcoursCompletJusquaTermineEtRetourIdle`, qui vérifie l'accumulation sur plusieurs pièces successives avant le franchissement du seuil).
