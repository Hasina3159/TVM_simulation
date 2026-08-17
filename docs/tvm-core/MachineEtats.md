# `MachineEtats.hpp` / `.cpp` — Contexte du pattern State, sujet du pattern Observer

**Fichiers :** `tvm-core/include/MachineEtats.hpp`, `tvm-core/src/MachineEtats.cpp`
**Namespace :** `tvm::core`

## Rôle
Classe centrale du module `tvm-core` : détient l'état courant de la state machine, délègue chaque événement à cet état, applique les règles métier transverses (montant accumulé, timeout), et notifie ses observateurs à chaque transition.

```cpp
class MachineEtats {
public:
    MachineEtats();
    void traiter(const Evenement& evenement);
    void verifierTimeout(int secondesEcoulees);
    void transitionnerVers(std::unique_ptr<IEtat> nouvelEtat);
    std::string etatCourant() const;
    long montantAccumule() const;
    void accumulerMontant(long montant);
    void reinitialiserMontant();
    void ajouterObservateur(IObserver* observateur);
private:
    void notifierObservateurs(const std::string& etatPrecedent, const std::string& nouvelEtat);
    std::unique_ptr<IEtat> etatCourant_;
    std::vector<IObserver*> observateurs_;
    long montantAccumule_ = 0;
    int secondesInactivite_ = 0;
};
```

## Constructeur

```cpp
MachineEtats::MachineEtats() : etatCourant_(std::make_unique<EtatIdle>()) {}
```
La machine démarre toujours dans l'état `Idle` — cohérent avec le diagramme du cahier des charges (`Idle → SelectionDestination → Paiement → Impression → Terminé → (retour Idle)`).

## `unique_ptr<IEtat>` — possession exclusive de l'état courant

```cpp
std::unique_ptr<IEtat> etatCourant_;
```
La machine ne peut être que dans **un seul état à la fois**, et cet état n'est jamais partagé avec un autre composant — la possession exclusive de `unique_ptr` reflète exactement cette contrainte métier. Aucun `shared_ptr` n'est nécessaire ici (contrairement à ce qu'évoquait le cahier des charges comme alternative "si partage nécessaire" — ce n'est pas le cas dans cette implémentation).

## `void traiter(const Evenement& evenement)`

```cpp
void MachineEtats::traiter(const Evenement& evenement) {
    secondesInactivite_ = 0; // toute activité réinitialise le compteur de timeout
    std::unique_ptr<IEtat> nouvelEtat = etatCourant_->traiterEvenement(*this, evenement);
    if (nouvelEtat != nullptr) {
        transitionnerVers(std::move(nouvelEtat));
    }
}
```
- Réinitialise le compteur d'inactivité à chaque événement reçu, quel qu'il soit — même un événement ignoré par l'état courant compte comme de l'activité (ex. une carte insérée alors qu'on est déjà en `Impression` ne fait pas progresser la machine, mais montre que l'usager est toujours présent).
- Délègue à `etatCourant_->traiterEvenement(*this, evenement)` — `*this` est transmis en référence pour que l'état concret puisse appeler `machine.accumulerMontant()`, `machine.reinitialiserMontant()`, etc. C'est le mécanisme central du pattern State : le contexte se passe lui-même à l'état pour que ce dernier puisse agir sur lui.
- `std::move(nouvelEtat)` : transfère la possession du nouvel état (pas de copie — `IEtat` est polymorphique, une copie par valeur serait de toute façon impossible/incorrecte).

## `void verifierTimeout(int secondesEcoulees)`

```cpp
void MachineEtats::verifierTimeout(int secondesEcoulees) {
    secondesInactivite_ += secondesEcoulees;
    if (etatCourant_->nom() == "Idle") return;
    if (secondesInactivite_ >= ConfigManager::instance().timeoutInactiviteSecondes()) {
        traiter(Evenement{TypeEvenement::TimeoutInactivite});
    }
}
```
- Appelée périodiquement par `main.cpp` (toutes les secondes).
- Cas particulier `Idle` : pas de notion de timeout dans cet état (il n'y a "rien à abandonner"), évite un bruit inutile de transitions Idle→Idle.
- Comparaison contre `ConfigManager::instance().timeoutInactiviteSecondes()` : consultation directe du Singleton, pas de valeur injectée au constructeur de `MachineEtats` — couplage explicite et assumé (voir discussion dans `ConfigManager.md`).
- Note : `etatCourant_->nom() == "Idle"` compare une chaîne, plutôt qu'un enum ou un `dynamic_cast`/`typeid` — choix pragmatique pour ce projet de démonstration, mais plus fragile qu'un identifiant typé si le nom d'un état venait à changer sans mise à jour cohérente de tous les points de comparaison (aucun autre existe actuellement, seul ce point compare par nom).

## `void transitionnerVers(std::unique_ptr<IEtat> nouvelEtat)`

```cpp
void MachineEtats::transitionnerVers(std::unique_ptr<IEtat> nouvelEtat) {
    const std::string etatPrecedent = etatCourant_->nom();
    etatCourant_ = std::move(nouvelEtat);
    secondesInactivite_ = 0;
    notifierObservateurs(etatPrecedent, etatCourant_->nom());
}
```
Capture le nom de l'état précédent **avant** de le remplacer (sinon il serait déjà détruit). Réinitialise aussi le compteur d'inactivité (toute transition est par définition une activité). Notifie les observateurs **après** que la transition a effectivement eu lieu — ils observent toujours un état cohérent.

## Gestion du montant accumulé

```cpp
long montantAccumule() const { return montantAccumule_; }
void accumulerMontant(long montant) { montantAccumule_ += montant; }
void reinitialiserMontant() { montantAccumule_ = 0; }
```
Ces trois méthodes sont appelées exclusivement par les états concrets (`EtatSelectionDestination`, `EtatPaiement`, `EtatImpression`, `EtatErreur`) via la référence `MachineEtats&` qu'ils reçoivent — c'est ici que réside la règle métier "montant suffisant avant impression" (cf. cahier des charges section 3.2), appliquée concrètement dans `EtatPaiement::traiterEvenement` (voir `EtatPaiement.md`).

## `void ajouterObservateur(IObserver* observateur)` et `notifierObservateurs(...)`

```cpp
void MachineEtats::notifierObservateurs(const std::string& etatPrecedent, const std::string& nouvelEtat) {
    for (IObserver* observateur : observateurs_) {
        observateur->surChangementEtat(etatPrecedent, nouvelEtat);
    }
}
```
Implémentation classique du pattern Observer : parcourt tous les observateurs enregistrés et les notifie dans l'ordre d'enregistrement. Dans `main.cpp`, `Logger` est enregistré avant `MqttClient` — la transition sera donc toujours journalisée sur stdout avant d'être publiée sur MQTT (ordre sans conséquence fonctionnelle ici, les deux étant indépendants, mais déterministe).

## Relations avec le reste du projet
- Instanciée une fois dans `main.cpp`.
- Reçoit les événements via `MqttClient::traiterMessageHardware` (après parsing JSON) et via la boucle de supervision du timeout dans `main.cpp`.
- Notifie `Logger` et `MqttClient` à chaque transition.
- Testée intégralement dans `tests/test_machine_etats.cpp`, sans jamais impliquer MQTT (tests purement en mémoire sur la logique de transition).
