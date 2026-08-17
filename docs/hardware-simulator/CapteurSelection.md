# `CapteurSelection.hpp` / `.cpp` — Capteur de sélection de destination

**Fichiers :** `hardware-simulator/include/CapteurSelection.hpp`, `hardware-simulator/src/CapteurSelection.cpp`
**Namespace :** `tvm::hardware`
**Hérite de :** `ICapteur`

## Rôle
Simule la sélection d'une destination/titre par l'usager, parmi une liste fixe.

```cpp
class CapteurSelection final : public ICapteur {
public:
    using ICapteur::ICapteur;
    std::string topic() const override;
    std::string genererPayload() override;
private:
    static const std::vector<std::string> destinationsPossibles_;
};
```

## `static const std::vector<std::string> destinationsPossibles_`
Membre statique : une seule instance partagée par toutes les instances de `CapteurSelection` (il n'y en a qu'une dans ce projet, mais la sémantique reste correcte pour plusieurs). `const` : la liste des destinations ne change jamais après son initialisation. Définie hors classe dans le `.cpp` :
```cpp
const std::vector<std::string> CapteurSelection::destinationsPossibles_ = {
    "Antananarivo-Tamatave", "Antananarivo-Fianarantsoa",
    "Antananarivo-Mahajanga", "Antananarivo-Antsirabe"
};
```
(règle C++ : un membre statique doit être défini — pas seulement déclaré — dans exactement une unité de compilation, sauf s'il est `inline` depuis C++17, ce qui n'est pas le cas ici).

## `std::string topic() const`
Retourne `"tvm/hardware/selection"`.

## `std::string genererPayload()`
```cpp
const auto& destination = destinationsPossibles_[std::rand() % destinationsPossibles_.size()];
// {"destination":"<destination>"}
```
Tire une destination au hasard dans la liste fixe et construit le JSON correspondant.

## Relations avec le reste du projet
- Instancié via `CapteurFactory::creer(TypeCapteur::Selection, ...)`.
- Testé dans `test_capteurs.cpp` (`CapteurSelection.PublieUneDestinationValide`).
- Côté `tvm-core`, déclenche `Evenement{TypeEvenement::Selection, destination=...}`, qui est le seul événement traité par `EtatIdle` pour transitionner vers `EtatSelectionDestination` (voir `EtatIdle.md`).
