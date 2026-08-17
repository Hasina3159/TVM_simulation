# `ConfigManager.hpp` — Singleton de configuration

**Fichier :** `tvm-core/include/ConfigManager.hpp`
**Namespace :** `tvm::core`

## Design pattern : Singleton (Meyers' Singleton)

```cpp
class ConfigManager {
public:
    static ConfigManager& instance() {
        static ConfigManager instanceUnique;
        return instanceUnique;
    }
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;
    ...
private:
    ConfigManager() = default;
    int timeoutInactiviteSecondes_ = 30;
    long montantMinimumRequis_ = 500; // MGA
};
```

## Pourquoi "Meyers' Singleton" et pas un pointeur global classique

La technique (nommée d'après Scott Meyers) consiste à déclarer une **variable statique locale à une fonction** :
```cpp
static ConfigManager instanceUnique;
```
Depuis C++11, l'initialisation d'une variable statique locale est **garantie thread-safe par le standard** ("magic statics") : si plusieurs threads appellent `instance()` simultanément pour la première fois, le compilateur insère automatiquement la synchronisation nécessaire pour que la construction n'ait lieu qu'une seule fois, sans verrou explicite à écrire soi-même. C'est strictement supérieur à un simple pointeur global initialisé "à la main" (`static ConfigManager* instance = new ConfigManager();`), qui n'offre aucune garantie de thread-safety sans ajout manuel de `std::call_once` ou d'un mutex.

**Alternative de niveau équivalent, à mentionner en entretien** : `std::call_once` + `std::once_flag`, plus explicite mais plus verbeux pour un résultat identique ici.

## Constructeur privé + copie interdite

```cpp
private: ConfigManager() = default;
public: ConfigManager(const ConfigManager&) = delete;
        ConfigManager& operator=(const ConfigManager&) = delete;
```
- Constructeur privé : personne ne peut créer d'instance autrement que via `instance()`.
- Copie et affectation supprimées : empêche `ConfigManager copie = ConfigManager::instance();` qui produirait une seconde instance indépendante, violant l'invariant "une seule instance".

## Accesseurs

| Méthode | Rôle |
|---|---|
| `timeoutInactiviteSecondes() const` / `definirTimeoutInactivite(int)` | Durée après laquelle un abandon d'usager déclenche un retour à `Idle` (défaut : 30s). |
| `montantMinimumRequis() const` / `definirMontantMinimumRequis(long)` | Montant à atteindre en MGA avant que `EtatPaiement` n'autorise le passage à `EtatImpression` (défaut : 500). |

## Limite assumée du Singleton (point de discussion en entretien)

Un Singleton introduit un **état global mutable**, ce qui :
- rend les tests moins isolés — `tests/test_machine_etats.cpp` doit explicitement réinitialiser les valeurs de configuration dans `SetUp()` de chaque test (fixture `MachineEtatsTest`), car l'instance est partagée entre tous les tests d'un même exécutable, quel que soit leur ordre d'exécution.
- couple implicitement tout code qui l'utilise à cette instance globale unique, rendant l'injection d'une configuration alternative (ex. pour un test) plus difficile qu'avec une injection de dépendance classique (`ConfigManager` passé en paramètre de constructeur).

En production, l'alternative généralement préférée serait d'injecter un objet de configuration (ou une interface `IConfigProvider`) directement dans les constructeurs de `MachineEtats` et des états concernés — mais le Singleton reste un pattern explicitement demandé par le cahier des charges ("Design pattern Singleton (gestionnaire de configuration, à discuter...)"), précisément pour pouvoir en discuter les compromis à l'oral.

## Relations avec le reste du projet
Consulté par `EtatPaiement::traiterEvenement()` (montant minimum) et `MachineEtats::verifierTimeout()` (timeout d'inactivité). Configuré explicitement dans `main.cpp` au démarrage.
