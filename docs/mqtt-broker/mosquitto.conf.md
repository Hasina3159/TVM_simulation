# `mosquitto.conf` — Configuration du broker MQTT

**Fichier :** `mqtt-broker/mosquitto.conf`

## Rôle
Configure Eclipse Mosquitto pour exposer **deux listeners distincts**, répondant chacun à un besoin différent du projet.

```conf
listener 1883
protocol mqtt
allow_anonymous true

listener 9001
protocol websockets
allow_anonymous true

persistence false
log_dest stdout
log_type all
```

## Deux listeners, deux protocoles

| Listener | Port | Protocole | Consommateurs |
|---|---|---|---|
| 1 | 1883 | MQTT natif (TCP) | `hardware-simulator` (Paho C++), `tvm-core` (Paho C++) |
| 2 | 9001 | MQTT over WebSocket | `frontend` (mqtt.js, dans le navigateur) |

Un navigateur ne peut pas ouvrir de socket TCP brut — seul le protocole WebSocket (une évolution de HTTP) lui est accessible. D'où la nécessité du second listener, dédié exclusivement au frontend, alors que les deux modules C++ utilisent le port MQTT standard.

## `allow_anonymous true` — limite de sécurité assumée

Aucune authentification n'est configurée : n'importe quel client peut se connecter, s'abonner à n'importe quel topic, et publier sur n'importe quel topic — y compris `tvm/core/etat`, qui devrait normalement n'être publié que par `tvm-core`. **Explicitement identifié comme limite connue** dans le `README.md` racine, avec piste d'amélioration documentée : ACL par topic (`acl_file` dans Mosquitto, limitant quel client peut publier/s'abonner à quel topic) + authentification par mot de passe ou certificat + TLS pour chiffrer le trafic.

## `persistence false`
Aucun message ni aucune session client n'est conservé sur disque entre deux redémarrages du broker — cohérent avec un projet de démonstration où l'état "réel" persistant est de toute façon reconstruit par `tvm-core` (qui republie son état initial à chaque démarrage, voir `../tvm-core/main.md`).

## `log_dest stdout` / `log_type all`
Redirige tous les logs Mosquitto vers la sortie standard du conteneur — consultable via `docker compose logs -f mqtt-broker`, cohérent avec l'approche des deux autres modules C++ qui journalisent aussi sur stdout.

## Relations avec le reste du projet
Chargé par `mqtt-broker/Dockerfile` (`CMD ["mosquitto", "-c", "/mosquitto/config/mosquitto.conf"]`). Les ports 1883 et 9001 sont mappés vers l'hôte dans `docker-compose.yml`. La convention de nommage des topics utilisés sur ce broker est définie dans le `README.md` (section reprise du cahier des charges).
