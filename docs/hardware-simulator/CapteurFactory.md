# `CapteurFactory.hpp` / `.cpp` — Fabrique de capteurs

**Fichiers :** `hardware-simulator/include/CapteurFactory.hpp`, `hardware-simulator/src/CapteurFactory.cpp`
**Namespace :** `tvm::hardware`

## Design pattern : Factory (Simple Factory)

```cpp
enum class TypeCapteur { Piece, Carte, Selection, Panne };

class CapteurFactory {
public:
    static std::unique_ptr<ICapteur> creer(
        TypeCapteur type, IPublisher& publisher, int intervalleMs, CaisseSimulee& caisse);
};
```

## Pourquoi une Factory ici

Sans elle, `main.cpp` devrait connaître les 4 classes concrètes (`CapteurPiece`, `CapteurCarte`, `CapteurSelection`, `CapteurPanne`) et savoir laquelle instancier avec quels paramètres. La Factory **centralise** cette logique de création :

- `main.cpp` ne dépend que de l'énumération `TypeCapteur` et du type de retour abstrait `std::unique_ptr<ICapteur>` — il n'a plus besoin d'inclure les headers des classes concrètes.
- Pour ajouter un futur cinquième capteur, il suffit d'ajouter une valeur à `TypeCapteur` et un `case` dans `creer()` — le code appelant (`main.cpp`) n'est pas modifié (principe ouvert/fermé).

C'est une **Simple Factory** (une fonction statique avec un `switch`), pas une **Factory Method** au sens strict du Gang of Four (qui impliquerait une hiérarchie de fabriques elle-même polymorphique) ni une **Abstract Factory** (familles de produits liés) — distinction utile à connaître pour l'entretien : ici, un seul point de variation (le type de capteur) justifie la forme la plus simple.

## `static std::unique_ptr<ICapteur> creer(...)`

```cpp
switch (type) {
    case TypeCapteur::Piece:     return std::make_unique<CapteurPiece>(publisher, intervalleMs, caisse);
    case TypeCapteur::Carte:     return std::make_unique<CapteurCarte>(publisher, intervalleMs);
    case TypeCapteur::Selection: return std::make_unique<CapteurSelection>(publisher, intervalleMs);
    case TypeCapteur::Panne:     return std::make_unique<CapteurPanne>(publisher, intervalleMs * 3);
}
throw std::invalid_argument("CapteurFactory::creer : type de capteur inconnu");
```
- `std::make_unique<T>(...)` plutôt que `new T(...)` enveloppé manuellement dans un `unique_ptr` : évite tout risque de fuite mémoire si une exception surgissait entre le `new` et la construction du `unique_ptr` (impossible ici, mais bonne pratique systématique).
- Seul `CapteurPiece` reçoit la référence à `caisse` — les autres capteurs concrets n'en ont pas besoin, mais la Factory reçoit tout de même ce paramètre pour tous les types (signature uniforme), ce qui illustre un compromis pragmatique entre simplicité d'API et couplage minimal.
- `CapteurPanne` reçoit un intervalle triplé — logique de configuration spécifique centralisée ici plutôt que dans `main.cpp`.
- Le `throw` final gère le cas (normalement impossible avec une `enum class` exhaustive dans le `switch`) où un type non couvert serait ajouté à l'énumération sans mise à jour de `creer()` — filet de sécurité qui transformerait un bug silencieux en échec explicite et immédiat.

## Relations avec le reste du projet
- Seul point d'entrée pour instancier des capteurs — appelée 4 fois dans `main.cpp`.
- Testée directement dans `test_capteurs.cpp` (`CapteurFactory.CreeLeTypeConcretAttendu`), qui vérifie que chaque `TypeCapteur` produit bien un objet dont le `topic()` correspond au capteur concret attendu.
