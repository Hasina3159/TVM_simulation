# `EtatErreur.hpp` / `.cpp`

**Fichiers :** `tvm-core/include/EtatErreur.hpp`, `tvm-core/src/EtatErreur.cpp`
**Namespace :** `tvm::core`
**Implémente :** `IEtat`

## Rôle
État atteint depuis n'importe quel autre état (sauf lui-même et `Terminé`) en cas de panne matérielle. Correspond exactement à la branche `↘ Erreur (depuis n'importe quel état) ↗` du diagramme du cahier des charges.

```cpp
class EtatErreur final : public IEtat {
public:
    explicit EtatErreur(std::string raison) : raison_(std::move(raison)) {}
    std::string nom() const override { return "Erreur"; }
    const std::string& raison() const { return raison_; }
    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine, const Evenement& evenement) override;
private:
    std::string raison_;
};
```

## `raison_` — contexte de la panne

Contrairement à `EtatTermine` ou `EtatIdle`, `EtatErreur` porte une donnée (`raison_`, ex. `"bourrage_papier"` ou `"capteur_defaillant"`) transmise par l'événement `Panne` qui a déclenché la transition. Exposée via l'accesseur `raison()` — actuellement non consommée par `MachineEtats` ou `MqttClient` (le message publié sur `tvm/core/etat` ne contient que le nom de l'état, pas la raison), mais disponible pour une extension future (ex. afficher la raison précise de la panne côté frontend).

`explicit` sur le constructeur : même justification que pour `EtatSelectionDestination` — éviter une conversion implicite non désirée depuis une simple chaîne de caractères.

## `traiterEvenement`

```cpp
std::unique_ptr<IEtat> EtatErreur::traiterEvenement(MachineEtats& machine, const Evenement&) {
    machine.reinitialiserMontant();
    return std::make_unique<EtatIdle>();
}
```
**Simplification volontaire pour la démo** : n'importe quel nouvel événement reçu pendant `Erreur` est interprété comme une réinitialisation complète, retournant systématiquement à `Idle`. Le commentaire dans le code l'assume explicitement : *"En production, on distinguerait un événement explicite 'acquittement'"* — c'est-à-dire un type d'événement dédié (ex. `TypeEvenement::AcquittementTechnicien`), déclenché uniquement par une action volontaire (bouton de réinitialisation, intervention physique), plutôt que n'importe quel signal matériel ultérieur.

## Relations avec le reste du projet
Construit par `EtatIdle`, `EtatSelectionDestination`, `EtatPaiement` et `EtatImpression`, tous sur réception d'un `TypeEvenement::Panne` dont `typePanne` n'est ni vide ni `"aucune"`. Testé explicitement dans `test_machine_etats.cpp` (`PanneDepuisNimporteQuelEtatTransitionneVersErreur`, `ErreurRetourneVersIdleApresAcquittement`).
