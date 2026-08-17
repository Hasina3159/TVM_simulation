# `main.js` — Point d'entrée du frontend

**Fichier :** `frontend/src/main.js`

```js
import { createApp } from "vue";
import App from "./App.vue";
createApp(App).mount("#app");
```
Le point d'entrée le plus minimal possible d'une application Vue 3 : `createApp(App)` instancie l'application racine autour du composant `App.vue`, `.mount("#app")` l'attache à l'élément DOM `<div id="app">` défini dans `index.html`. Aucune logique métier ici — toute la logique applicative vit dans `App.vue`.

## Relations avec le reste du projet
Chargé par `index.html` via `<script type="module" src="/src/main.js">`. Point d'entrée déclaré implicitement par Vite (convention `src/main.js`), utilisé lors du build (`vite build`, voir `vite.config.md`).
