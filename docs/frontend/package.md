# `package.json` — Manifeste npm du frontend

**Fichier :** `frontend/package.json`

## Scripts
| Script | Commande | Usage |
|---|---|---|
| `dev` | `vite` | Serveur de développement avec rechargement à chaud (non utilisé en production Docker). |
| `build` | `vite build` | Build de production : transpile, minifie et regroupe le code dans `dist/`. |
| `preview` | `vite preview` | Sert localement le résultat du build, pour vérification avant déploiement. |

## Dépendances

**`dependencies`** (nécessaires à l'exécution) :
- `mqtt` (^5.10.1) — client MQTT JavaScript, utilisé par `mqttClient.js`.
- `vue` (^3.4.21) — le framework lui-même.

**`devDependencies`** (nécessaires uniquement à la compilation/au build) :
- `@vitejs/plugin-vue` — support de la syntaxe `.vue` dans Vite.
- `vite` — outil de build et serveur de développement.

`"type": "module"` : déclare ce package comme utilisant la syntaxe ES Modules (`import`/`export`) nativement, plutôt que CommonJS (`require`) — cohérent avec la syntaxe utilisée dans `main.js`, `mqttClient.js`, `vite.config.js`.

## Relations avec le reste du projet
Lu par `npm install` (stage `builder` du `Dockerfile`) pour résoudre et installer l'arborescence `node_modules/`, puis par `npm run build` pour produire les fichiers statiques finaux.
