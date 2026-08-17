# `App.vue` — Composant principal (écran du TVM)

**Fichier :** `frontend/src/App.vue`
**Framework :** Vue.js 3, Composition API (`<script setup>`)

## Rôle
Affiche en temps réel l'état de la state machine, le journal des événements reçus, et propose des boutons de simulation manuelle. C'est l'unique composant Vue de ce projet — sa taille reste raisonnable, une décomposition en sous-composants n'était pas nécessaire pour cette démo.

## État réactif (Composition API)

```js
const etatCourant = ref("(connexion en cours...)");
const journal = ref([]);
let client = null;
```
- `ref()` : crée une référence réactive — toute modification de `etatCourant.value` ou `journal.value` déclenche automatiquement une remise à jour du DOM aux endroits du template qui les utilisent (`{{ etatCourant }}`, `v-for="... in journal"`), sans manipulation manuelle du DOM.
- `client` est une simple variable JS (pas un `ref`) : sa valeur (l'objet client MQTT) n'a pas besoin d'être réactive — seul son usage interne (appeler `.publish()`, `.end()`) importe, pas son affichage.

## `MESSAGES_PAR_ETAT` — table de correspondance état → message utilisateur

```js
const MESSAGES_PAR_ETAT = {
  Idle: "Bienvenue — sélectionnez votre destination",
  SelectionDestination: "Destination sélectionnée — insérez pièces ou carte",
  Paiement: "Paiement en cours...",
  Impression: "Impression de votre titre...",
  Termine: "Retirez votre ticket",
  Erreur: "Un incident est survenu — veuillez patienter"
};
```
Traduit chaque nom d'état technique (identique aux valeurs retournées par `IEtat::nom()` côté C++) en un message compréhensible pour l'usager final — exactement la responsabilité assignée au frontend par le cahier des charges (section 3.4 : "Idle → 'Sélectionnez votre destination'", etc.). Les clés de cet objet doivent rester synchronisées avec les noms retournés par les états C++ (`"Idle"`, `"SelectionDestination"`, etc.) — couplage implicite entre les deux bases de code, non vérifié automatiquement (pas de type partagé entre C++ et JS), point de vigilance en cas d'évolution.

## `ajouterLigneJournal(texte)`

```js
function ajouterLigneJournal(texte) {
  const horodatage = new Date().toLocaleTimeString();
  journal.value.unshift(`[${horodatage}] ${texte}`);
  if (journal.value.length > 50) journal.value.pop();
}
```
`unshift` (ajout en tête) plutôt que `push` (ajout en queue) : les événements les plus récents apparaissent en haut du journal affiché — ordre naturel pour un flux de logs consulté par un humain. Limite à 50 lignes (`pop()` retire la plus ancienne, en queue du tableau) pour éviter une croissance indéfinie de la mémoire si la page reste ouverte longtemps.

## `surMessageMqtt(topic, message)` — routage des messages entrants

```js
function surMessageMqtt(topic, message) {
  try {
    const donnees = JSON.parse(message);
    if (topic === "tvm/core/etat") {
      etatCourant.value = donnees.etat;
      ajouterLigneJournal(`État machine → ${donnees.etat}`);
    } else if (topic === "tvm/core/log") {
      ajouterLigneJournal(donnees.message);
    } else if (topic.startsWith("tvm/hardware/")) {
      ajouterLigneJournal(`${topic} : ${message}`);
    }
  } catch {
    ajouterLigneJournal(`${topic} : ${message}`);
  }
}
```
Distingue trois catégories de topics et leur applique un traitement différent :
- `tvm/core/etat` : met à jour l'affichage principal (`etatCourant`) **et** journalise.
- `tvm/core/log` : journalise uniquement le message déjà formaté côté `tvm-core` (`Logger`/`MqttClient`).
- tout topic matériel (`tvm/hardware/...`) : journalise le message brut, à titre de debug visuel.
Le `catch` (sans paramètre, syntaxe ES2019 "optional catch binding") gère le cas d'un message non-JSON, en le journalisant tel quel plutôt que de faire échouer silencieusement le traitement.

## `simulerEvenement(topic, payload)`
Relais direct vers `publierEvenementManuel` (voir `mqttClient.md`), appelé par les boutons du template.

## Hooks de cycle de vie

```js
onMounted(() => { client = creerClientMqtt(surMessageMqtt); });
onBeforeUnmount(() => { client?.end(); });
```
- `onMounted` : la connexion MQTT n'est établie qu'une fois le composant effectivement monté dans le DOM — évite toute tentative de connexion prématurée.
- `onBeforeUnmount` : ferme proprement la connexion si le composant est démonté (ex. navigation dans une future version multi-pages) — `?.` (optional chaining) protège contre le cas où `client` serait encore `null` (connexion jamais établie).

## Template

Structure en trois sections (`ecran-tvm__affichage`, `ecran-tvm__simulation`, `ecran-tvm__journal`), avec un style `scoped` (les règles CSS de ce fichier ne s'appliquent qu'aux éléments de ce composant, mécanisme natif de Vue par attribut `data-v-*` généré automatiquement).

## Relations avec le reste du projet
Seul composant applicatif de `frontend/`. Consomme `mqttClient.js`. Monté par `main.js`. Sa disposition boutons/état/journal reflète directement les quatre fonctionnalités listées dans la section 3.4 du cahier des charges.
