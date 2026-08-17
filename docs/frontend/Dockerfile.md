# `Dockerfile` — Image du frontend

**Fichier :** `frontend/Dockerfile`

## Stratégie : build multi-stage (Node.js → nginx)

### Stage 1 — `builder`
```dockerfile
FROM node:20-alpine AS builder
WORKDIR /app
COPY package.json ./
RUN npm install
COPY vite.config.js index.html ./
COPY src ./src
RUN npm run build
```
- Image `node:20-alpine` : variante Alpine Linux, plus légère que l'image Node.js standard, suffisante pour un simple build (pas d'exécution Node.js en production ici).
- `COPY package.json ./` puis `RUN npm install` **avant** de copier le code source (`src/`) : exploite le cache de couches Docker — si seul le code source change (pas les dépendances), Docker réutilise la couche `npm install` déjà construite, évitant de retélécharger tout `node_modules/` à chaque modification de `App.vue`.
- `npm run build` : produit les fichiers statiques finaux (HTML/JS/CSS minifiés) dans `dist/`, via Vite (voir `package.md`).

### Stage 2 — `runtime`
```dockerfile
FROM nginx:1.27-alpine AS runtime
COPY --from=builder /app/dist /usr/share/nginx/html
EXPOSE 80
```
Ne conserve que les fichiers statiques buildés, servis par nginx — aucune trace de Node.js, npm ou des sources `.vue` dans l'image finale. `nginx:1.27-alpine` : image légère avec une configuration nginx par défaut suffisante pour servir des fichiers statiques (pas de configuration nginx personnalisée nécessaire pour ce projet, contrairement à un cas avec routage côté client complexe qui nécessiterait une règle de fallback vers `index.html`).

## Relations avec le reste du projet
Exposé sur le port 80 à l'intérieur du conteneur, mappé sur le port `8080` de l'hôte dans `docker-compose.yml` (`ports: ["8080:80"]`) — c'est ce qui rend le frontend accessible sur `http://localhost:8080`.
