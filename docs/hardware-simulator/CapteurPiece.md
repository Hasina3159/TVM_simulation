# `CapteurPiece.hpp` / `.cpp` — Capteur d'insertion de pièces/billets

**Fichiers :** `hardware-simulator/include/CapteurPiece.hpp`, `hardware-simulator/src/CapteurPiece.cpp`
**Namespace :** `tvm::hardware`
**Hérite de :** `ICapteur` (voir `ICapteur.md`)

## Rôle

Simule l'insertion périodique d'une pièce ou d'un billet d'un montant aléatoire, et alimente la ressource partagée `CaisseSimulee`.

```cpp
class CapteurPiece final : public ICapteur {
public:
    CapteurPiece(IPublisher& publisher, int intervalleMs, CaisseSimulee& caisse);
    std::string topic() const override;
    std::string genererPayload() override;
private:
    CaisseSimulee& caisse_;
};
```

`final` : aucune classe ne doit hériter de `CapteurPiece`. `override` sur les deux méthodes : demande explicitement au compilateur de vérifier qu'elles surchargent bien une méthode virtuelle de la classe de base — protège contre une faute de frappe dans la signature qui créerait silencieusement une nouvelle méthode au lieu de surcharger.

## Constructeur

```cpp
CapteurPiece::CapteurPiece(IPublisher& publisher, int intervalleMs, CaisseSimulee& caisse)
    : ICapteur(publisher, intervalleMs), caisse_(caisse) {}
```
Délègue l'initialisation de `publisher_` et `intervalleMs_` au constructeur de la classe de base, puis initialise sa propre référence `caisse_`. Aucun corps de fonction nécessaire : tout se passe dans la liste d'initialisation, seule syntaxe possible pour initialiser un membre référence (`CaisseSimulee&` ne peut pas être réassigné après construction).

## `std::string topic() const`
Retourne `"tvm/hardware/piece"` — correspond exactement au topic documenté dans le cahier des charges (section 4.2).

## `std::string genererPayload()`
```cpp
const long montant = 100 * (1 + (std::rand() % 20));  // 100 à 2000 MGA, par pas de 100
caisse_.ajouterMontant(montant);
caisse_.incrementerEvenements();
// construit {"montant": <valeur>, "devise": "MGA"}
```
- Génère un montant pseudo-aléatoire (100 à 2000 MGA).
- Met à jour la caisse partagée (protégée par mutex, voir `CaisseSimulee.md`) — c'est cet appel qui rend ce capteur, contrairement aux autres, sensible aux problèmes de concurrence.
- Construit le JSON par concatenation directe via `std::ostringstream` (pas de bibliothèque JSON côté `hardware-simulator`, les payloads sont assez simples pour être construits à la main).

## Point de vigilance

`std::rand()` n'est pas thread-safe sur toutes les implémentations de la bibliothèque standard (état global partagé). Pour cette démonstration à faible fréquence d'appel, le risque est négligeable, mais en entretien c'est un bon point à mentionner : une alternative plus robuste serait `std::mt19937` avec une instance par thread, ou un générateur protégé par mutex.

## Relations avec le reste du projet

- Seul capteur à dépendre de `CaisseSimulee` (les 3 autres n'ont pas besoin de ressource partagée).
- Instancié uniquement via `CapteurFactory::creer(TypeCapteur::Piece, ...)`.
- Testé dans `tests/test_capteurs.cpp` (`CapteurPiece.PublieUnMontantEtAlimenteLaCaisse`) avec un `FakePublisher` et une vraie `CaisseSimulee`.
- Côté `tvm-core`, ses événements sont reçus et parsés par `MqttClient::traiterMessageHardware` (topic `tvm/hardware/piece`), qui les convertit en `Evenement{TypeEvenement::Piece, montant}`.
