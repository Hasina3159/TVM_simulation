import mqtt from "mqtt";

/**
 * Construit l'URL WebSocket du broker.
 * En local (docker compose), le navigateur accède au broker via le port
 * 9001 exposé sur l'hôte, avec le même hostname que la page frontend.
 * Surchageable via la variable d'environnement Vite VITE_MQTT_WS_URL.
 */
function urlBrokerWebSocket() {
  if (import.meta.env.VITE_MQTT_WS_URL) {
    return import.meta.env.VITE_MQTT_WS_URL;
  }
  return `ws://${window.location.hostname}:9001`;
}

/**
 * Crée et connecte un client MQTT over WebSocket.
 * @param {(topic: string, message: string) => void} onMessage
 * @returns {import('mqtt').MqttClient}
 */
export function creerClientMqtt(onMessage) {
  const client = mqtt.connect(urlBrokerWebSocket(), {
    clientId: `frontend-${Math.random().toString(16).slice(2, 10)}`,
    reconnectPeriod: 2000
  });

  client.on("connect", () => {
    client.subscribe(["tvm/core/etat", "tvm/core/log", "tvm/hardware/#"], { qos: 1 });
  });

  client.on("message", (topic, payload) => {
    onMessage(topic, payload.toString());
  });

  client.on("error", (err) => {
    // eslint-disable-next-line no-console
    console.error("[MQTT] Erreur de connexion :", err.message);
  });

  return client;
}

/** Publie un événement matériel simulé manuellement depuis le frontend (bouton debug). */
export function publierEvenementManuel(client, topic, payloadObjet) {
  client.publish(topic, JSON.stringify(payloadObjet), { qos: 1 });
}
