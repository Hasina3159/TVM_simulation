# `Dockerfile` — Image du broker MQTT

**Fichier :** `mqtt-broker/Dockerfile`

```dockerfile
FROM eclipse-mosquitto:2.0
COPY mosquitto.conf /mosquitto/config/mosquitto.conf
EXPOSE 1883 9001
CMD ["mosquitto", "-c", "/mosquitto/config/mosquitto.conf"]
```

## Le plus simple des quatre Dockerfiles du projet

Contrairement aux modules C++ (build multi-stage complexe, compilation de Paho depuis les sources) et au frontend (build Node.js + serveur nginx), le broker MQTT part directement de **l'image officielle Eclipse Mosquitto** (`eclipse-mosquitto:2.0`), qui contient déjà le binaire `mosquitto` compilé et prêt à l'emploi.

- `COPY mosquitto.conf ...` : remplace la configuration par défaut de l'image par celle du projet (voir `mosquitto.conf.md`).
- `EXPOSE 1883 9001` : documente les ports utilisés par l'image (les rendre réellement accessibles depuis l'hôte est la responsabilité de `docker-compose.yml`, `EXPOSE` seul n'ouvre rien à l'extérieur du réseau Docker).
- `CMD [...]` : surcharge la commande de démarrage par défaut de l'image pour pointer explicitement vers le fichier de configuration copié.

## Relations avec le reste du projet
Le seul des quatre services de `docker-compose.yml` à ne dépendre d'aucun autre (`depends_on`) — c'est lui dont dépendent tous les autres (`hardware-simulator`, `tvm-core`, `frontend`), directement ou indirectement.
