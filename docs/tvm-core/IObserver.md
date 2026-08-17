# `IObserver.hpp` — Interface abstraite du pattern Observer

**Fichier :** `tvm-core/include/IObserver.hpp`
**Namespace :** `tvm::core`

## Rôle
Interface pure notifiée à chaque transition d'état de la `MachineEtats`.

```cpp
class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void surChangementEtat(const std::string& etatPrecedent, const std::string& nouvelEtat) = 0;
};
```

## Design pattern : Observer

Découple le **sujet** (`MachineEtats`, qui produit des changements d'état) des **observateurs** (qui réagissent à ces changements), sans que le sujet ait besoin de connaître leurs types concrets. `MachineEtats` maintient simplement une liste de `IObserver*` (voir `MachineEtats::observateurs_`) et appelle `surChangementEtat()` sur chacun à chaque transition.

## Deux implémentations concrètes dans ce projet

| Observateur | Effet à chaque transition |
|---|---|
| `Logger` | Affiche la transition sur stdout, horodatée (exigence du cahier des charges : "Journalise chaque transition"). |
| `MqttClient` | Publie le nouvel état sur `tvm/core/etat` et un message de log sur `tvm/core/log`, pour que le frontend les affiche en temps réel. |

Ni `EtatIdle` ni les autres états concrets n'ont besoin de savoir que ces deux observateurs existent — ils ne font que retourner un nouvel état à `MachineEtats`, qui se charge seule de la notification.

## Pourquoi une référence brute (`IObserver*`) et pas un `shared_ptr`

`MachineEtats` ne **possède pas** ses observateurs — `Logger` et `MqttClient` sont construits et détenus par `main.cpp`, qui les enregistre ensuite via `ajouterObservateur()`. Un pointeur brut est donc sémantiquement correct ici (pas de transfert de possession) ; à charge pour l'appelant (`main.cpp`) de garantir que les observateurs restent en vie au moins aussi longtemps que la `MachineEtats` qui les référence (c'est le cas ici : tous construits en début de `main()`, détruits en fin de programme).

## Relations avec le reste du projet
Implémentée par `Logger` et `MqttClient`. Utilisée dans `MachineEtats::ajouterObservateur()` et `MachineEtats::notifierObservateurs()`.
