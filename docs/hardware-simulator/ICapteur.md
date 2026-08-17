# `ICapteur.hpp` — Interface abstraite des capteurs

**Fichier :** `hardware-simulator/include/ICapteur.hpp`
**Namespace :** `tvm::hardware`

## Rôle

Classe de base abstraite commune à tous les capteurs simulés (`CapteurPiece`, `CapteurCarte`, `CapteurSelection`, `CapteurPanne`). Elle définit le **contrat** que chaque capteur concret doit respecter (`topic()`, `genererPayload()`) et fournit **l'implémentation partagée** de la boucle de simulation (démarrage/arrêt d'un thread, cadence de publication).

## Design pattern : Template Method

Ce n'est pas une interface "pure" (au sens Java/C#) : elle mélange volontairement deux méthodes virtuelles pures (le contrat variable) et des méthodes concrètes (l'algorithme invariant). C'est le pattern **Template Method** :

- Les classes filles ne fournissent que ce qui varie : le nom du topic et la construction du payload JSON.
- La classe de base fixe l'algorithme invariant : "dans une boucle, publier, puis dormir `intervalleMs_` millisecondes".
- Le polymorphisme s'exerce à l'intérieur de la classe de base : `boucle()` (privée) appelle `topic()` et `genererPayload()` sur `this`, et c'est la version de la classe fille réellement instanciée qui est exécutée (résolution dynamique via la table de méthodes virtuelles).

**Alternative rejetée :** séparer une interface pure `ICapteur` et une classe abstraite intermédiaire `CapteurBase` portant la logique de thread. Plus proche du principe d'inversion de dépendance strict (SOLID), mais jugée superflue ici : les 4 capteurs concrets n'ont besoin d'implémenter que 2 méthodes, une couche supplémentaire n'aurait apporté aucun bénéfice réel pour ce projet de démonstration.

## Constructeur

```cpp
explicit ICapteur(IPublisher& publisher, int intervalleMs)
```
Stocke une référence vers l'abstraction de publication (`IPublisher&`, pas la classe concrète `MqttPublisher` — voir `IPublisher.md` pour la raison) et l'intervalle de simulation en millisecondes. Le paramètre `explicit` empêche une conversion implicite involontaire depuis un `IPublisher&` seul (ici sans effet réel car 2 paramètres, mais bonne pratique systématique sur les constructeurs à un seul paramètre "primaire").

## Destructeur

```cpp
virtual ~ICapteur() = default;
```
**Destructeur virtuel obligatoire** dès qu'une classe est destinée à être détenue polymorphiquement (ex. `std::unique_ptr<ICapteur>` pointant vers un `CapteurPiece`). Sans lui, `delete` sur un pointeur de type de base n'appellerait que le destructeur de `ICapteur`, pas celui de la classe fille — fuite de ressources potentielle. `= default` : le compilateur génère un corps vide, suffisant ici car aucune ressource n'est possédée directement par `ICapteur`.

## Méthodes virtuelles pures (le contrat)

| Méthode | Rôle |
|---|---|
| `virtual std::string topic() const = 0;` | Nom du topic MQTT sur lequel ce capteur publie (ex. `"tvm/hardware/piece"`). `const` : ne modifie jamais l'état de l'objet. |
| `virtual std::string genererPayload() = 0;` | Construit dynamiquement le JSON de l'événement (peut modifier un état interne, ex. compteur incrémental côté `CapteurCarte` — donc pas `const`). |

## Méthodes concrètes (l'algorithme partagé)

### `void demarrer()`
Bascule `enCours_` à `true` (via `std::atomic<bool>`) puis lance un nouveau `std::thread` exécutant `boucle()`. Chaque capteur tourne dans **son propre thread**, illustrant la gestion de la concurrence demandée par le cahier des charges (section 3.1).

### `void arreter()`
Bascule `enCours_` à `false` (le thread sortira de sa boucle au prochain réveil), puis `join()` sur le thread s'il est `joinable()` — attend sa terminaison propre avant de rendre la main. Évite qu'un thread continue de tourner (ou pire, de déréférencer un objet détruit) après la destruction du capteur.

### `void boucle()` (privée)
```cpp
while (enCours_.load()) {
    publisher_.publier(topic(), genererPayload());
    std::this_thread::sleep_for(std::chrono::milliseconds(intervalleMs_));
}
```
Cœur de l'algorithme Template Method : tant que le capteur est actif, publie un événement puis attend. `enCours_.load()` : lecture atomique thread-safe, cohérente même appelée depuis un autre thread que celui qui appelle `arreter()`.

## Membres protégés

| Membre | Type | Rôle |
|---|---|---|
| `publisher_` | `IPublisher&` | Référence (pas de possession) vers l'objet chargé de publier réellement les messages. |
| `intervalleMs_` | `int` | Cadence de simulation, configurable par capteur (ex. les pannes utilisent `intervalleMs * 3`, cf. `CapteurFactory`). |
| `enCours_` | `std::atomic<bool>` | Drapeau d'arrêt, lu par le thread de simulation et écrit par le thread appelant `arreter()` — nécessite l'atomicité pour éviter un comportement indéfini (data race). |

## Membre privé

| Membre | Type | Rôle |
|---|---|---|
| `thread_` | `std::thread` | Le thread de simulation lui-même, géré en RAII implicite (join manuel dans `arreter()`, pas de destructeur explicite ici — à surveiller : si `arreter()` n'est jamais appelé avant destruction, `std::thread::~thread` appellera `std::terminate()` si le thread est encore actif. Amélioration possible : appeler `arreter()` depuis le destructeur des classes filles ou d'un futur `~ICapteur()` non trivial.) |

## Relations avec le reste du projet

- Implémentée par : `CapteurPiece`, `CapteurCarte`, `CapteurSelection`, `CapteurPanne`.
- Instanciée (sous forme de `std::unique_ptr<ICapteur>`) uniquement via `CapteurFactory::creer()` — jamais directement par `main.cpp`.
- Dépend de `IPublisher` (abstraction), pas de `MqttPublisher` (implémentation concrète) — permet de tester chaque capteur avec un `FakePublisher` sans connexion réseau réelle (voir `tests/test_capteurs.cpp`).
