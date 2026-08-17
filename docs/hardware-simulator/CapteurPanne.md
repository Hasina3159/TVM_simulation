# `CapteurPanne.hpp` / `.cpp` — Capteur de panne matérielle

**Fichiers :** `hardware-simulator/include/CapteurPanne.hpp`, `hardware-simulator/src/CapteurPanne.cpp`
**Namespace :** `tvm::hardware`
**Hérite de :** `ICapteur`

## Rôle
Simule une panne occasionnelle et rare (bourrage papier ou capteur défaillant), qui doit rester l'exception plutôt que la norme.

```cpp
class CapteurPanne final : public ICapteur {
public:
    using ICapteur::ICapteur;
    std::string topic() const override;
    std::string genererPayload() override;
};
```

## `std::string topic() const`
Retourne `"tvm/hardware/panne"`.

## `std::string genererPayload()`
```cpp
static const std::array<const char*, 2> typesPanne = {"bourrage_papier", "capteur_defaillant"};
const bool panneReelle = (std::rand() % 5) == 0;   // 1 chance sur 5
const char* type = panneReelle ? typesPanne[std::rand() % typesPanne.size()] : "aucune";
// {"type":"<type>"}
```
- `panneReelle` : une panne ne survient statistiquement que dans 20% des cycles de ce capteur.
- Si aucune panne n'est tirée, le payload contient `"type":"aucune"` — un message est **toujours** publié à chaque cycle (comportement uniforme avec les autres capteurs via `ICapteur::boucle`), mais son contenu signale l'absence de panne. C'est `MqttClient::traiterMessageHardware` côté `tvm-core` qui filtre explicitement cette valeur (`donnees.value("type", "") != "aucune"`, voir logique dans les états) avant de déclencher une transition vers `EtatErreur`.

## Cadence différente des autres capteurs

Dans `CapteurFactory::creer`, ce capteur reçoit un intervalle **triplé** par rapport aux autres (`intervalleMs * 3`) — cohérent avec l'idée qu'une panne doit être un événement rare dans le temps, en plus d'être rare statistiquement dans le tirage aléatoire lui-même (double mécanisme de raréfaction).

## Relations avec le reste du projet
- Instancié via `CapteurFactory::creer(TypeCapteur::Panne, ...)`.
- Testé dans `test_capteurs.cpp` (`CapteurPanne.PayloadContientToujoursUnChampType`).
- Côté `tvm-core`, c'est le seul type d'événement qui peut, depuis **n'importe quel état** (sauf `Erreur` lui-même et `Terminé`), déclencher une transition vers `EtatErreur` — reflet direct de l'exigence du cahier des charges ("Erreur (depuis n'importe quel état)").
