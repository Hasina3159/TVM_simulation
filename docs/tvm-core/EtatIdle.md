# `EtatIdle.hpp` / `.cpp` — État initial de la state machine

**Fichiers :** `tvm-core/include/EtatIdle.hpp`, `tvm-core/src/EtatIdle.cpp`
**Namespace :** `tvm::core`
**Implémente :** `IEtat`

## Rôle
État initial et état de repos : la machine attend qu'un usager sélectionne une destination. Correspond au point de départ (et d'arrivée, en boucle) du diagramme du cahier des charges.

```cpp
class EtatIdle final : public IEtat {
public:
    std::string nom() const override { return "Idle"; }
    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine, const Evenement& evenement) override;
};
```
Aucun membre : `EtatIdle` n'a besoin d'aucune donnée propre (contrairement à `EtatSelectionDestination`, qui mémorise la destination choisie).

## `traiterEvenement`

```cpp
std::unique_ptr<IEtat> EtatIdle::traiterEvenement(MachineEtats&, const Evenement& evenement) {
    switch (evenement.type) {
        case TypeEvenement::Selection:
            return std::make_unique<EtatSelectionDestination>(evenement.destination);
        case TypeEvenement::Panne:
            if (!evenement.typePanne.empty() && evenement.typePanne != "aucune") {
                return std::make_unique<EtatErreur>(evenement.typePanne);
            }
            return nullptr;
        default:
            return nullptr; // Idle ignore les autres événements
    }
}
```
- Seul `TypeEvenement::Selection` fait avancer la machine, en construisant un `EtatSelectionDestination` initialisé avec la destination reçue.
- `TypeEvenement::Panne` est traité même depuis `Idle` (une panne peut survenir "à vide", ex. capteur défaillant sans transaction en cours) — reflet direct de l'exigence "Erreur (depuis n'importe quel état)".
- Le paramètre `MachineEtats&` n'est pas utilisé ici (`Idle` n'a besoin d'agir sur aucun champ de la machine) — d'où le nom de paramètre omis dans la signature du `.cpp` (`MachineEtats&` sans nom), convention indiquant explicitement au lecteur qu'il est intentionnellement inutilisé.

## Relations avec le reste du projet
Instancié au constructeur de `MachineEtats`. Retourné comme transition cible par `EtatSelectionDestination` (timeout), `EtatPaiement` (timeout), `EtatTermine` (n'importe quel événement) et `EtatErreur` (acquittement simplifié) — c'est le "hub" vers lequel toutes les autres transitions de repli convergent.
