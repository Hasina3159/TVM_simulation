# `CaisseSimulee.hpp` / `.cpp` — Ressource partagée entre threads

**Fichiers :** `hardware-simulator/include/CaisseSimulee.hpp`, `hardware-simulator/src/CaisseSimulee.cpp`
**Namespace :** `tvm::hardware`

## Rôle

Simule le compteur de caisse d'un TVM : le montant total collecté et le nombre d'événements générés. Sert de **support pédagogique volontaire** pour illustrer deux stratégies de synchronisation différentes sur une même classe, comme demandé par le cahier des charges ("mutex sur les ressources partagées, ex. compteur de caisse").

## Pourquoi une ressource partagée est nécessaire ici

`CaisseSimulee` est instanciée **une seule fois** dans `main.cpp` et référencée par plusieurs capteurs tournant chacun dans leur propre `std::thread` (voir `ICapteur::demarrer`). Sans synchronisation, des écritures concurrentes sur `totalCollecte_` depuis plusieurs threads seraient un comportement indéfini (data race).

## Stratégie 1 — `std::mutex` pour une opération composite

```cpp
void ajouterMontant(long montant) {
    std::lock_guard<std::mutex> verrou(mutex_);
    totalCollecte_ += montant;
}

long totalCollecte() const {
    std::lock_guard<std::mutex> verrou(mutex_);
    return totalCollecte_;
}
```
`totalCollecte_ += montant` est en réalité une opération **composite** (lire, additionner, réécrire) — même si elle tient sur une ligne, elle n'est pas atomique au niveau machine. Un `std::mutex` protège toute la section critique. Noter que `mutex_` est `mutable` : cela permet de verrouiller le mutex même depuis une méthode `const` comme `totalCollecte()` — la méthode ne modifie pas l'état *logique* observable de l'objet, seulement l'état interne de synchronisation, ce qui justifie `mutable`.

## Stratégie 2 — `std::atomic<long>` pour un compteur simple

```cpp
void incrementerEvenements() {
    nombreEvenements_.fetch_add(1, std::memory_order_relaxed);
}

long nombreEvenements() const {
    return nombreEvenements_.load(std::memory_order_relaxed);
}
```
Un simple compteur d'incrémentation n'a pas besoin d'un mutex : `std::atomic` fournit une opération atomique native (souvent une instruction CPU dédiée), plus légère qu'un verrou. `std::memory_order_relaxed` : on ne demande *aucune* garantie d'ordre entre threads au-delà de l'atomicité de l'opération elle-même — suffisant ici car ce compteur ne synchronise aucune autre donnée avec lui (contrairement à un `memory_order_acquire/release` qui servirait à publier un état construit par ailleurs).

## Point de discussion en entretien

*Pourquoi ne pas utiliser `std::atomic<long>` aussi pour `totalCollecte_` ?* — On pourrait, avec `fetch_add`. Le choix du mutex ici est délibérément pédagogique : montrer qu'on sait reconnaître quand un mutex est nécessaire (opération composite ou multi-champs) et quand un atomic suffit (opération simple sur un seul entier), plutôt que d'utiliser systématiquement le même outil partout.

## `CaisseSimulee.cpp`

Fichier volontairement quasi vide :
```cpp
#include "CaisseSimulee.hpp"
// Classe entièrement header-only...
```
`CaisseSimulee` est **header-only** (toutes les méthodes sont définies inline dans le `.hpp`). Le `.cpp` existe uniquement pour garder une unité de compilation dédiée dans `CMakeLists.txt`, au cas où des méthodes non-inline seraient ajoutées plus tard sans devoir modifier le système de build.

## Relations avec le reste du projet

- Instanciée une fois dans `hardware-simulator/src/main.cpp`.
- Référencée par `CapteurPiece` (le seul capteur qui alimente la caisse) et transmise à tous les capteurs via `CapteurFactory::creer()` (même si seul `CapteurPiece` l'utilise réellement).
- Testée directement dans `tests/test_capteurs.cpp` (test `CaisseSimulee.AjoutsConcurrentsSontComptesCorrectement`) avec 8 threads réels effectuant 1000 incréments chacun, pour valider l'absence de perte d'incréments sous concurrence.
