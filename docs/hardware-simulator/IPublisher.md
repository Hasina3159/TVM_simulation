# `IPublisher.hpp` — Interface pure de publication

**Fichier :** `hardware-simulator/include/IPublisher.hpp`
**Namespace :** `tvm::hardware`

## Rôle

Contrairement à `ICapteur`, ceci est une **véritable interface pure** : aucune implémentation, seulement un contrat.

```cpp
class IPublisher {
public:
    virtual ~IPublisher() = default;
    virtual void publier(const std::string& topic, const std::string& payloadJson) = 0;
};
```

## Pourquoi cette interface existe (Dependency Inversion Principle)

Sans elle, `ICapteur` et les capteurs concrets dépendraient directement de `MqttPublisher`, qui ouvre une vraie connexion réseau MQTT dans son constructeur. Résultat : impossible d'écrire un test unitaire sur `CapteurPiece::genererPayload()` sans faire tourner un broker Mosquitto.

En introduisant `IPublisher` comme abstraction :
- `ICapteur` (et donc tous les capteurs concrets) dépend d'une **abstraction**, pas d'un **détail d'implémentation** — c'est le "D" de SOLID (Dependency Inversion).
- Les tests unitaires (`tests/test_capteurs.cpp`) injectent un `FakePublisher` — une classe de test qui capture les messages dans un `std::vector` en mémoire au lieu de les envoyer sur le réseau.
- `MqttPublisher` (l'implémentation réelle utilisée en production, via Paho MQTT C++) implémente aussi cette interface.

## Destructeur virtuel

`virtual ~IPublisher() = default;` — indispensable dès qu'un objet peut être détenu ou détruit via un pointeur/référence de type `IPublisher` (même si, dans ce projet, les publishers sont plutôt détenus par valeur/référence en local dans `main.cpp` — bonne pratique systématique sur toute interface polymorphique).

## Relations avec le reste du projet

- Implémentée par `MqttPublisher` (production) et `FakePublisher` (test, défini localement dans `tests/test_capteurs.cpp`).
- Utilisée comme type de paramètre dans `ICapteur`, `CapteurPiece`, `CapteurFactory`.
- Illustre le même principe que `IObserver` côté `tvm-core` : découpler un composant de ses dépendances concrètes pour le rendre testable en isolation.
