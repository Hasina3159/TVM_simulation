# `Evenement.hpp` — Structure de données métier

**Fichier :** `tvm-core/include/Evenement.hpp`
**Namespace :** `tvm::core`

## Rôle
Représente un événement métier une fois traduit depuis un message MQTT brut (JSON) en une structure C++ fortement typée, consommée par la state machine.

```cpp
enum class TypeEvenement {
    Piece, Carte, Selection, Panne, TimeoutInactivite
};

struct Evenement {
    TypeEvenement type;
    long montant = 0;              // pour TypeEvenement::Piece
    std::string destination;       // pour TypeEvenement::Selection
    std::string typePanne;         // pour TypeEvenement::Panne
};
```

## Pourquoi une `struct` unique plutôt qu'une hiérarchie polymorphique

Un choix aurait été de créer une hiérarchie `IEvenement` avec des sous-classes `EvenementPiece`, `EvenementSelection`, etc. — cohérent avec l'usage du pattern State ailleurs dans le projet. Le choix ici est une **structure "union sémantique"** : un seul type concret, avec un discriminant (`type`) et des champs qui n'ont de sens que pour certaines valeurs de ce discriminant.

**Justification** : les événements sont des **données transitoires** (construites, transmises à `MachineEtats::traiter()`, puis détruites) — elles n'ont pas de comportement propre (pas de méthode virtuelle nécessaire), contrairement aux états qui, eux, encapsulent une vraie logique de transition. Une structure simple évite l'allocation dynamique (`std::unique_ptr<IEvenement>`) pour un objet à durée de vie très courte, et reste plus simple à construire côté `MqttClient::traiterMessageHardware`.

## `TypeEvenement::TimeoutInactivite`

Seul type d'événement qui n'a **aucune contrepartie dans `hardware-simulator`** — il n'est jamais reçu depuis MQTT. Il est construit directement par `MachineEtats::verifierTimeout()` lorsqu'aucune activité n'a été détectée pendant la durée configurée dans `ConfigManager`. Voir `MachineEtats.md`.

## Valeurs par défaut des membres
`montant = 0`, `destination` et `typePanne` vides par défaut : permet de construire un `Evenement` minimal avec des accolades (`Evenement{TypeEvenement::Carte}`) sans devoir renseigner tous les champs, comme fait abondamment dans `tests/test_machine_etats.cpp`.

## Relations avec le reste du projet
Produit par `MqttClient::traiterMessageHardware` (parsing JSON → `Evenement`). Consommé par `MachineEtats::traiter()`, qui le transmet à `IEtat::traiterEvenement()` de l'état courant. Construit directement (sans passer par MQTT) dans les tests unitaires et par `MachineEtats::verifierTimeout()`.
