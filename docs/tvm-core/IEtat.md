# `IEtat.hpp` — Interface abstraite du pattern State

**Fichier :** `tvm-core/include/IEtat.hpp`
**Namespace :** `tvm::core`

## Rôle
Interface pure définissant le contrat commun à tous les états de la state machine du TVM.

```cpp
class MachineEtats; // forward declaration

class IEtat {
public:
    virtual ~IEtat() = default;
    virtual std::string nom() const = 0;
    virtual std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine, const Evenement& evenement) = 0;
};
```

## Design pattern : State

Le pattern State modélise un système dont le **comportement dépend de son état interne**, en encapsulant chaque état dans sa propre classe plutôt que dans un unique gros `switch` sur une énumération. Ici :
- Chaque état concret (`EtatIdle`, `EtatSelectionDestination`, `EtatPaiement`, `EtatImpression`, `EtatTermine`, `EtatErreur`) sait, pour lui-même, quels événements il accepte et vers quel état ils font transitionner.
- `MachineEtats` (le **contexte**) ne connaît que l'interface `IEtat` — elle délègue systématiquement `traiterEvenement()` à l'état courant, sans jamais elle-même tester "si je suis dans tel état, alors...".

## Pourquoi `traiterEvenement` retourne `std::unique_ptr<IEtat>`

Deux informations sont encodées dans une seule valeur de retour :
- `nullptr` : aucune transition ne doit avoir lieu (l'événement est ignoré ou traité sans changer d'état — ex. `EtatPaiement` recevant une pièce qui n'atteint pas encore le seuil requis).
- un pointeur non nul vers un nouvel état : la transition doit avoir lieu, et `MachineEtats::transitionnerVers()` prendra possession de ce nouvel objet.

C'est `MachineEtats` (pas l'état lui-même) qui décide *quand* remplacer `etatCourant_` — chaque état ne fait que *proposer* une transition en retournant le nouvel état construit.

## `forward declaration` de `MachineEtats`

```cpp
class MachineEtats;
```
`IEtat::traiterEvenement` prend un `MachineEtats&` en paramètre, mais `IEtat.hpp` n'a pas besoin de connaître les détails de `MachineEtats` (juste qu'elle existe, pour typer une référence) — une déclaration anticipée suffit, évitant une dépendance circulaire d'inclusion entre `IEtat.hpp` et `MachineEtats.hpp` (qui, lui, inclut bien `IEtat.hpp` pour posséder un `std::unique_ptr<IEtat>`).

## Destructeur virtuel
`virtual ~IEtat() = default;` — indispensable puisque `MachineEtats` détient les états via `std::unique_ptr<IEtat>` pointant vers des objets concrets (`EtatIdle`, etc.).

## Relations avec le reste du projet
Implémentée par les 6 états concrets. Le paramètre `Evenement` provient de `Evenement.hpp`. Utilisée comme type de retour et de membre dans `MachineEtats.hpp`.
