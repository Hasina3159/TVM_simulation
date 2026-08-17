# `index.html` — Page HTML racine

**Fichier :** `frontend/index.html`

```html
<div id="app"></div>
<script type="module" src="/src/main.js"></script>
```
Page minimale : un seul point d'attache (`<div id="app">`) où Vue montera l'intégralité de l'application, et un unique script de type `module` chargeant `main.js`. C'est le point d'entrée que Vite utilise pour construire son graphe de dépendances lors du build (`npm run build` part de ce fichier pour déterminer quels modules JS inclure dans le bundle final).

## Relations avec le reste du projet
Copié tel quel (sans transformation manuelle) dans le `Dockerfile` du frontend, puis traité par `vite build` qui réécrit automatiquement le chemin du script pour pointer vers le bundle final optimisé dans `dist/`.
