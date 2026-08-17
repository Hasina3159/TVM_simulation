# `mqttClient.js` — Wrapper de connexion MQTT over WebSocket

**Fichier :** `frontend/src/mqttClient.js`

## Rôle
Encapsule `mqtt.js` (client MQTT JavaScript) pour la connexion au broker via WebSocket, seule voie d'accès possible depuis un navigateur (le protocole MQTT natif sur TCP n'est pas accessible depuis JavaScript côté client).

## `urlBrokerWebSocket()`

```js
function urlBrokerWebSocket() {
  if (import.meta.env.VITE_MQTT_WS_URL) {
    return import.meta.env.VITE_MQTT_WS_URL;
  }
  return `ws://${window.location.hostname}:9001`;
}
```
- Construit dynamiquement l'URL du broker à partir du **hostname de la page elle-même** (`window.location.hostname`) plutôt que de coder en dur `localhost` — fonctionne aussi bien en développement local (`localhost:9001`) qu'en accès distant (ex. si le frontend est ouvert depuis une autre machine du réseau via l'IP de l'hôte Docker), puisque le port 9001 (WebSocket Mosquitto) est exposé sur le même hôte que le port 8080 (frontend) dans `docker-compose.yml`.
- Surchargeable via la variable d'environnement Vite `VITE_MQTT_WS_URL` (préfixe `VITE_` obligatoire pour que Vite l'expose au code client, mesure de sécurité du framework qui empêche l'exposition accidentelle de variables serveur sensibles).

## `creerClientMqtt(onMessage)`

```js
export function creerClientMqtt(onMessage) {
  const client = mqtt.connect(urlBrokerWebSocket(), {
    clientId: `frontend-${Math.random().toString(16).slice(2, 10)}`,
    reconnectPeriod: 2000
  });
  client.on("connect", () => {
    client.subscribe(["tvm/core/etat", "tvm/core/log", "tvm/hardware/#"], { qos: 1 });
  });
  client.on("message", (topic, payload) => onMessage(topic, payload.toString()));
  client.on("error", (err) => console.error("[MQTT] Erreur de connexion :", err.message));
  return client;
}
```
- `clientId` généré aléatoirement à chaque chargement de page — évite toute collision si plusieurs onglets/utilisateurs se connectent simultanément (deux clients avec le même `clientId` provoqueraient une déconnexion mutuelle côté broker).
- `reconnectPeriod: 2000` : tente une reconnexion toutes les 2 secondes en cas de coupure — pertinent si le broker redémarre pendant que le frontend reste ouvert.
- S'abonne à **trois** topics dès la connexion établie : les deux topics publiés par `tvm-core` (état, log) **et** le wildcard `tvm/hardware/#` — ce dernier permet d'afficher aussi les événements matériels bruts dans le journal du frontend (utile pour le débogage visuel, cf. cahier des charges section 3.4 : "Affichage des logs d'événements reçus, à titre de debug visuel").
- `onMessage` est une fonction de rappel injectée par l'appelant (`App.vue`) — `mqttClient.js` ne connaît rien de la logique d'affichage, seulement du transport (séparation des responsabilités).

## `publierEvenementManuel(client, topic, payloadObjet)`

```js
export function publierEvenementManuel(client, topic, payloadObjet) {
  client.publish(topic, JSON.stringify(payloadObjet), { qos: 1 });
}
```
Permet au frontend de publier directement un événement simulé (bouton "Insérer pièce", etc.) **sans passer par `hardware-simulator`** — répond à l'exigence optionnelle du cahier des charges ("Bouton de simulation manuelle pour déclencher un événement sans passer par hardware-simulator"). Le message publié a exactement le même format JSON que ceux produits par les capteurs C++, donc indistinguable côté `tvm-core` (`MqttClient::traiterMessageHardware` ne fait aucune différence entre les deux origines).

## Relations avec le reste du projet
Consommé exclusivement par `App.vue`. Les topics souscrits/publiés correspondent exactement à la convention de nommage définie dans le cahier des charges (section 4.2) et implémentée côté C++ dans `hardware-simulator` (émission) et `tvm-core` (émission de `tvm/core/etat`/`tvm/core/log`, réception de `tvm/hardware/*`).
