# `Logger.hpp` / `.cpp` — Observateur de journalisation

**Fichiers :** `tvm-core/include/Logger.hpp`, `tvm-core/src/Logger.cpp`
**Namespace :** `tvm::core`
**Implémente :** `IObserver`

## Rôle
Implémentation concrète la plus simple de `IObserver` : journalise chaque transition sur la sortie standard, horodatée. Répond directement à l'exigence du cahier des charges ("Journalise chaque transition (log horodaté)").

```cpp
class Logger final : public IObserver {
public:
    void surChangementEtat(const std::string& etatPrecedent, const std::string& nouvelEtat) override;
};
```
Aucun membre — `Logger` n'a besoin d'aucun état propre, ses appels sont sans effet de bord observable ailleurs que sur stdout.

## `surChangementEtat`

```cpp
void Logger::surChangementEtat(const std::string& etatPrecedent, const std::string& nouvelEtat) {
    std::cout << "[" << horodatageActuel() << "] Transition " << etatPrecedent << " -> " << nouvelEtat << '\n';
}
```

### Fonction utilitaire locale `horodatageActuel()`
```cpp
namespace {
std::string horodatageActuel() {
    const auto maintenant = std::chrono::system_clock::now();
    const std::time_t maintenantT = std::chrono::system_clock::to_time_t(maintenant);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&maintenantT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}
}
```
- `std::chrono::system_clock::now()` puis conversion en `std::time_t` (compatibilité avec les fonctions C de formatage de date).
- `std::gmtime` (pas `std::localtime`) : formatage en **UTC**, cohérent avec le suffixe `Z` du format ISO 8601 produit (`%Y-%m-%dT%H:%M:%SZ`) — évite toute ambiguïté de fuseau horaire entre les logs de `tvm-core`, ceux du système hôte et l'horodatage publié sur MQTT.
- Placée dans un **namespace anonyme** : visible uniquement dans ce fichier, pas exposée dans `Logger.hpp`.

## Relations avec le reste du projet
Instancié une fois dans `main.cpp`, enregistré comme premier observateur de `MachineEtats` (avant `MqttClient`) — garantit que chaque transition apparaît dans les logs du conteneur (`docker compose logs -f tvm-core`) indépendamment du succès ou de l'échec de la publication MQTT associée.
