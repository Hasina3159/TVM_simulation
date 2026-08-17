# `main.cpp` — Point d'entrée de `tvm-core`

**Fichier :** `tvm-core/src/main.cpp`

## Rôle
Assemble tous les composants du cœur métier et démarre la boucle de supervision du timeout.

## Fonctions utilitaires locales
Identiques à celles de `hardware-simulator/src/main.cpp` (`lireEnv`, `lireEnvInt`), dans un namespace anonyme — voir `../hardware-simulator/main.md` pour le détail.

## Déroulement de `main()`

1. **Lecture de la configuration réseau** : `MQTT_BROKER_HOST`, `MQTT_BROKER_PORT` (mêmes noms de variables que `hardware-simulator`, pour cohérence, bien que les deux modules soient des exécutables distincts).

2. **Configuration métier via le Singleton** :
```cpp
ConfigManager::instance().definirTimeoutInactivite(30);
ConfigManager::instance().definirMontantMinimumRequis(500);
```
Fixe explicitement les valeurs par défaut (qui sont d'ailleurs déjà les valeurs par défaut du Singleton lui-même) — rend la configuration visible et modifiable en un seul endroit du code, plutôt que de compter implicitement sur les valeurs par défaut de `ConfigManager.hpp`.

3. **Construction de `MachineEtats`** — démarre automatiquement dans `Idle`.

4. **Enregistrement des observateurs** :
```cpp
Logger logger;
machine.ajouterObservateur(&logger);

MqttClient mqttClient(host, port, "tvm-core", machine);
machine.ajouterObservateur(&mqttClient);
mqttClient.demarrer();
```
`Logger` est enregistré avant `MqttClient` — voir `MachineEtats.md` pour l'implication sur l'ordre de notification. `mqttClient.demarrer()` (abonnement aux topics matériels) est appelé **après** l'enregistrement comme observateur — évite (en théorie) de recevoir un message hardware avant que la machine ne soit prête à réagir aux transitions qui en résulteraient, bien que dans la pratique la connexion elle-même est déjà établie dans le constructeur.

5. **Publication de l'état initial** :
```cpp
mqttClient.surChangementEtat("(demarrage)", machine.etatCourant());
```
Appel manuel et direct de la méthode `IObserver`, sans passer par une vraie transition de `MachineEtats` — permet au frontend de connaître l'état courant dès sa connexion, sans devoir attendre la première transition réelle (qui pourrait survenir plusieurs secondes plus tard selon l'activité du `hardware-simulator`).

6. **Boucle de supervision du timeout** :
```cpp
while (true) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
    machine.verifierTimeout(1);
}
```
Tourne indéfiniment, vérifie chaque seconde si le seuil de timeout configuré est dépassé. Contrairement à `hardware-simulator`, **aucun thread supplémentaire n'est créé ici** : le thread principal de `tvm-core` fait à la fois cette supervision périodique *et*, en tâche de fond via Paho, reçoit les callbacks MQTT (`message_arrived`) depuis un thread interne à la bibliothèque — `tvm-core` est donc, comme `hardware-simulator`, un programme multi-thread, mais la concurrence y est gérée entièrement par Paho plutôt qu'explicitement par du code applicatif.

## Relations avec le reste du projet
Point d'assemblage unique de `tvm-core` : connecte `MachineEtats`, `ConfigManager`, `Logger` et `MqttClient` entre eux. Aucun autre fichier ne les combine.
