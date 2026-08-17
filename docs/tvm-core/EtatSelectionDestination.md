# `EtatSelectionDestination.hpp` / `.cpp`

**Fichiers :** `tvm-core/include/EtatSelectionDestination.hpp`, `tvm-core/src/EtatSelectionDestination.cpp`
**Namespace :** `tvm::core`
**Implémente :** `IEtat`

## Rôle
Une destination a été choisie ; la machine attend le début du paiement (première pièce ou carte insérée).

```cpp
class EtatSelectionDestination final : public IEtat {
public:
    explicit EtatSelectionDestination(std::string destination) : destination_(std::move(destination)) {}
    std::string nom() const override { return "SelectionDestination"; }
    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine, const Evenement& evenement) override;
private:
    std::string destination_;
};
```

## Constructeur

```cpp
explicit EtatSelectionDestination(std::string destination) : destination_(std::move(destination))
```
- `std::string destination` pris **par valeur** (pas par référence constante) : permet d'utiliser `std::move()` dans la liste d'initialisation pour transférer la chaîne dans `destination_` sans copie supplémentaire — pattern idiomatique "sink parameter" en C++ moderne, préférable à `const std::string&` suivi d'une copie interne lorsque la valeur est de toute façon destinée à être stockée.
- `explicit` : interdit une conversion implicite depuis un simple `std::string` (ou une chaîne littérale) vers `EtatSelectionDestination` dans un contexte inattendu (ex. passage accidentel à une fonction attendant ce type).

## `destination_` — donnée propre à cet état

C'est le seul état concret du projet à porter une donnée métier persistante entre deux appels à `traiterEvenement` (mémorisée le temps que la machine reste dans cet état). Elle n'est actuellement lue par aucune méthode (pas de log ni de publication de la destination choisie) — une amélioration possible serait de l'exposer via un accesseur pour l'inclure dans le message publié sur `tvm/core/etat`.

## `traiterEvenement`

```cpp
switch (evenement.type) {
    case TypeEvenement::Piece:
    case TypeEvenement::Carte:
        machine.reinitialiserMontant();
        if (evenement.type == TypeEvenement::Piece) machine.accumulerMontant(evenement.montant);
        return std::make_unique<EtatPaiement>();
    case TypeEvenement::Panne:
        if (...) return std::make_unique<EtatErreur>(evenement.typePanne);
        return nullptr;
    case TypeEvenement::TimeoutInactivite:
        return std::make_unique<EtatIdle>();
    default:
        return nullptr;
}
```
- `Piece` et `Carte` sont regroupés dans le même `case` (fallthrough intentionnel en C++, syntaxe standard des `switch`) : les deux moyens de paiement déclenchent la même transition vers `EtatPaiement`, avec une nuance — seul `Piece` a un `montant` exploitable immédiatement (`Carte` sera traité comme paiement complet directement dans `EtatPaiement`, voir `EtatPaiement.md`).
- `machine.reinitialiserMontant()` avant d'accumuler : garantit qu'aucun résidu d'une transaction précédente ne pollue le nouveau paiement (défense en profondeur, même si `EtatTermine`/`EtatErreur` réinitialisent déjà le montant à la sortie de la transaction précédente).
- Timeout : retour direct à `Idle`, conformément à l'exigence du cahier des charges ("timeout d'inactivité (retour à Idle après X secondes)").

## Relations avec le reste du projet
Construit exclusivement par `EtatIdle::traiterEvenement` sur réception d'un `TypeEvenement::Selection`.
