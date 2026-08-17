# ==========================================================
# Stage 1 : builder — installe les dépendances et build Vite
# ==========================================================
FROM node:20-alpine AS builder

WORKDIR /app
COPY package.json ./
RUN npm install

COPY vite.config.js index.html ./
COPY src ./src

RUN npm run build

# ==========================================================
# Stage 2 : runtime — sert les fichiers statiques via nginx
# ==========================================================
FROM nginx:1.27-alpine AS runtime

COPY --from=builder /app/dist /usr/share/nginx/html

EXPOSE 80
