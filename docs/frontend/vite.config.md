# `vite.config.js` — Configuration du build frontend

**Fichier :** `frontend/vite.config.js`

```js
import { defineConfig } from "vite";
import vue from "@vitejs/plugin-vue";

export default defineConfig({
  plugins: [vue()],
  server: { host: true, port: 5173 }
});
```
- `plugins: [vue()]` : active le support de la syntaxe `.vue` (compilation des blocs `<template>`, `<script setup>`, `<style scoped>` en JavaScript standard).
- `server.host: true` : expose le serveur de développement sur toutes les interfaces réseau (`0.0.0.0`), pas seulement `localhost` — nécessaire pour qu'il soit accessible depuis l'extérieur d'un conteneur Docker en mode développement (non utilisé en production, où c'est `nginx` qui sert les fichiers statiques buildés, voir `Dockerfile.md`).
- `server.port: 5173` : port par défaut de Vite, explicité ici pour la clarté.

## Relations avec le reste du projet
Utilisé uniquement par les commandes `npm run dev` / `npm run build` (définies dans `package.json`) — non consulté en production, où le `Dockerfile` exécute directement `npm run build` puis sert le résultat statique via nginx.
