# `CapteurCarte.hpp` / `.cpp` — Capteur d'insertion de carte bancaire

**Fichiers :** `hardware-simulator/include/CapteurCarte.hpp`, `hardware-simulator/src/CapteurCarte.cpp`
**Namespace :** `tvm::hardware`
**Hérite de :** `ICapteur`

## Rôle
Simule l'insertion d'une carte bancaire, avec un identifiant de carte incrémental.

```cpp
class CapteurCarte final : public ICapteur {
public:
    using ICapteur::ICapteur;   // réutilise le(s) constructeur(s) de la classe de base
    std::string topic() const override;
    std::string genererPayload() override;
private:
    int compteurCarte_ = 0;
};
```

## `using ICapteur::ICapteur;` — héritage de constructeur

Ce capteur n'a besoin d'aucun paramètre supplémentaire par rapport à `ICapteur` (contrairement à `CapteurPiece` qui a besoin de `CaisseSimulee&`). Plutôt que de réécrire un constructeur qui ne ferait que déléguer :
```cpp
CapteurCarte(IPublisher& publisher, int intervalleMs) : ICapteur(publisher, intervalleMs) {}
```
la directive `using ICapteur::ICapteur;` (C++11) importe directement le(s) constructeur(s) de la classe de base dans `CapteurCarte`, évitant ce code répétitif ("boilerplate"). C'est la même technique utilisée par `CapteurSelection` et `CapteurPanne`.

## `std::string topic() const`
Retourne `"tvm/hardware/carte"`.

## `std::string genererPayload()`
```cpp
++compteurCarte_;
// {"type":"bancaire","id":"CARD-<compteurCarte_>"}
```
Incrémente un compteur interne (membre non-`const`, donc `genererPayload()` ne peut pas être `const` — contrairement à `topic()`) et l'utilise pour générer un identifiant de carte unique et croissant (`CARD-1`, `CARD-2`, ...).

## Relations avec le reste du projet
- Instancié via `CapteurFactory::creer(TypeCapteur::Carte, ...)`.
- Testé dans `test_capteurs.cpp` (`CapteurCarte.PublieUnIdentifiantDeCarteIncremental`), qui vérifie explicitement l'incrémentation entre deux appels successifs à `genererPayload()`.
- Côté `tvm-core`, ses messages (topic `tvm/hardware/carte`) déclenchent `Evenement{TypeEvenement::Carte}` — dans la state machine, une carte a un effet différent selon l'état courant : elle démarre le paiement depuis `SelectionDestination`, ou clôt directement le paiement depuis `Paiement` (voir `EtatPaiement.md`).
