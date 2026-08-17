# `EtatImpression.hpp` / `.cpp`

**Fichiers :** `tvm-core/include/EtatImpression.hpp`, `tvm-core/src/EtatImpression.cpp`
**Namespace :** `tvm::core`
**Implémente :** `IEtat`

## Rôle
Représente l'impression simulée du titre de transport, une fois le paiement validé.

```cpp
class EtatImpression final : public IEtat {
public:
    std::string nom() const override { return "Impression"; }
    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine, const Evenement& evenement) override;
};
```

## `traiterEvenement`

```cpp
switch (evenement.type) {
    case TypeEvenement::Panne:
        if (...) return std::make_unique<EtatErreur>(evenement.typePanne); // bourrage papier typiquement
        return nullptr;
    default:
        machine.reinitialiserMontant();
        return std::make_unique<EtatTermine>();
}
```

## Simplification assumée (point à expliquer en entretien)

Contrairement aux autres états, `EtatImpression` ne distingue **aucun** type d'événement particulier pour progresser vers `Terminé` — le `default` capture tout événement qui n'est pas explicitement une panne, y compris `Carte`, `Piece` ou `Selection` reçus (à tort) pendant l'impression. Cela reflète l'absence, dans cette simulation, d'un vrai capteur d'impression qui émettrait un événement dédié `ImpressionTerminee` une fois le ticket effectivement imprimé.

**Dans une implémentation de production**, on ajouterait :
```cpp
enum class TypeEvenement { ..., ImpressionTerminee };
```
et `EtatImpression` ne réagirait qu'à cet événement précis, ignorant tout le reste (comme le font les autres états face aux événements hors contexte). C'est explicitement listé comme limite connue dans le `README.md` racine, et un bon exemple de compromis "pragmatisme de démo" vs "rigueur de conception", à assumer sans détour à l'oral.

## Relations avec le reste du projet
Construit par `EtatPaiement::traiterEvenement` sur seuil atteint ou paiement carte. Le seul cas de panne pertinent en pratique ici est le bourrage papier (`hardware-simulator`, `CapteurPanne`), qui illustre concrètement le scénario "Erreur depuis n'importe quel état" au moment le plus critique du parcours (juste avant la remise du titre).
