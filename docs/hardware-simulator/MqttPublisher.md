# `MqttPublisher.hpp` / `.cpp` — Client MQTT en écriture (RAII)

**Fichiers :** `hardware-simulator/include/MqttPublisher.hpp`, `hardware-simulator/src/MqttPublisher.cpp`
**Namespace :** `tvm::hardware`

## Rôle

Implémentation concrète de `IPublisher`, utilisée en production par `hardware-simulator` pour publier réellement les événements sur le broker MQTT via **Paho MQTT C++**.

```cpp
class MqttPublisher final : public IPublisher {
public:
    MqttPublisher(const std::string& host, int port, const std::string& clientId);
    ~MqttPublisher() override;
    void publier(const std::string& topic, const std::string& payloadJson) override;
private:
    std::unique_ptr<mqtt::async_client> client_;
    std::mutex mutexPublication_;
};
```

`final` : interdit toute classe fille — cette classe ne doit pas être spécialisée davantage.

## Design pattern : RAII (Resource Acquisition Is Initialization)

La ressource gérée est la **connexion réseau MQTT**. Sa durée de vie est strictement liée à celle de l'objet `MqttPublisher` :

### Constructeur — acquisition
```cpp
MqttPublisher::MqttPublisher(const std::string& host, int port, const std::string& clientId) {
    const std::string serverUri = "tcp://" + host + ":" + std::to_string(port);
    client_ = std::make_unique<mqtt::async_client>(serverUri, clientId);
    mqtt::connect_options connOpts;
    connOpts.set_clean_session(true);
    connOpts.set_automatic_reconnect(true);
    client_->connect(connOpts)->wait();
    ...
}
```
- Construit l'URI du broker (`tcp://host:port`).
- `mqtt::async_client` est détenu via `std::unique_ptr` (possession exclusive, destruction automatique).
- `set_clean_session(true)` : pas de session persistante côté broker entre deux connexions du même `clientId`.
- `set_automatic_reconnect(true)` : Paho retente seul en cas de coupure réseau — pertinent pour un conteneur Docker qui peut démarrer avant que le broker soit prêt.
- `connect(...)->wait()` : connexion **synchrone bloquante** au démarrage (on attend explicitement que la connexion soit établie avant de continuer). Si elle échoue, l'exception `mqtt::exception` est loggée puis **relancée** (`throw;`) — le programme s'arrête plutôt que de tourner dans un état incohérent (fail-fast).

### Destructeur — libération
```cpp
MqttPublisher::~MqttPublisher() {
    if (client_ && client_->is_connected()) {
        try { client_->disconnect()->wait(); }
        catch (const mqtt::exception&) { /* jamais relancer depuis un destructeur */ }
    }
}
```
Ferme proprement la connexion si elle est encore active. Règle C++ fondamentale respectée : **un destructeur ne doit jamais laisser fuiter une exception** (sinon comportement indéfini si une exception est déjà en cours de propagation) — d'où le `try/catch` qui avale silencieusement l'erreur.

### Copie interdite
```cpp
MqttPublisher(const MqttPublisher&) = delete;
MqttPublisher& operator=(const MqttPublisher&) = delete;
```
Une connexion réseau n'a pas de sémantique de copie sensée (que voudrait dire "copier" une connexion TCP ?). Les supprimer explicitement évite qu'un copy constructeur généré implicitement par le compilateur produise un objet dans un état incohérent (deux `MqttPublisher` partageant le même `unique_ptr`... impossible en fait, `unique_ptr` empêcherait déjà la copie et forcerait une erreur de compilation, mais la suppression explicite rend l'intention limpide dès la lecture du header).

## `void publier(const std::string& topic, const std::string& payloadJson)`

```cpp
void MqttPublisher::publier(const std::string& topic, const std::string& payloadJson) {
    std::lock_guard<std::mutex> verrou(mutexPublication_);
    try {
        auto message = mqtt::make_message(topic, payloadJson);
        message->set_qos(1);
        client_->publish(message)->wait_for(std::chrono::seconds(2));
    } catch (const mqtt::exception& e) {
        std::cerr << "[MqttPublisher] Échec de publication sur " << topic << " : " << e.what() << '\n';
    }
}
```
- **Thread-safe** : `hardware-simulator` a un thread par capteur (`ICapteur::demarrer`), et tous partagent la même instance de `MqttPublisher`. Le `std::lock_guard<std::mutex>` garantit qu'un seul thread publie à la fois — sans ce verrou, des appels concurrents à l'API Paho depuis plusieurs threads seraient une data race.
- QoS 1 ("at least once") : le message est garanti livré au moins une fois, avec un risque de doublon acceptable pour cette démo.
- `wait_for(2s)` : attend la confirmation de publication avec un délai maximal — n'attend pas indéfiniment si le broker est indisponible.
- Les erreurs sont journalisées mais **non relancées** : un échec de publication d'un événement ne doit pas arrêter le thread du capteur (contrairement à l'échec de connexion initiale dans le constructeur).

## Relations avec le reste du projet

- Implémente `IPublisher` — c'est la version "réelle" utilisée par `main.cpp` de `hardware-simulator`, en opposition au `FakePublisher` des tests.
- Instanciée une seule fois dans `main.cpp`, puis passée par référence à `CapteurFactory::creer()` pour chaque capteur.
- Analogue conceptuel à `MqttClient` côté `tvm-core`, mais plus simple (uniquement écriture, pas d'abonnement ni de callback).
