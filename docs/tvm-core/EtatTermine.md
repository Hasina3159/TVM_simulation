# `EtatTermine.hpp` / `.cpp`

**Fichiers :** `tvm-core/include/EtatTermine.hpp`, `tvm-core/src/EtatTermine.cpp`
**Namespace :** `tvm::core`
**Implémente :** `IEtat`

## Rôle
Transaction terminée avec succès ; le titre est prêt à être retiré. État transitoire par nature, destiné à retourner immédiatement à `Idle`.

```cpp
class EtatTermine final : public IEtat {
public:
    std::string nom() const override { return "Termine"; }
    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine, const Evenement& evenement) override;
};
```

## `traiterEvenement`

```cpp
std::unique_ptr<IEtat> EtatTermine::traiterEvenement(MachineEtats&, const Evenement&) {
    return std::make_unique<EtatIdle>();
}
```
Le seul état concret dont `traiterEvenement` **ignore complètement** ses deux paramètres (les deux noms sont omis dans la signature) : quel que soit l'événement reçu — y compris `TimeoutInactivite` — la transition vers `Idle` est systématique. Reflète l'idée que `Terminé` n'est pas un état "d'attente" mais un simple marqueur de fin de cycle, destiné à être observé une fois (par le frontend, qui affiche "Retirez votre ticket") puis quitté au prochain événement quelconque.

## Point de discussion possible

Une implémentation plus fidèle au cahier des charges pourrait faire retourner `EtatTermine` vers `Idle` **automatiquement après un court délai** (sans attendre un nouvel événement), via un mécanisme de minuterie interne plutôt qu'une transition déclenchée uniquement par la réception d'un événement externe. Ce choix de conception (transition réactive vs. transition temporisée) est un bon sujet à évoquer à l'oral.

## Relations avec le reste du projet
Construit exclusivement par `EtatImpression::traiterEvenement` (cas `default`, absence de panne). Retourne systématiquement `EtatIdle`.
