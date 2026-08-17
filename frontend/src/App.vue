<script setup>
import { onBeforeUnmount, onMounted, ref } from "vue";
import { creerClientMqtt, publierEvenementManuel } from "./mqttClient";

const etatCourant = ref("(connexion en cours...)");
const journal = ref([]);
let client = null;

const MESSAGES_PAR_ETAT = {
  Idle: "Bienvenue — sélectionnez votre destination",
  SelectionDestination: "Destination sélectionnée — insérez pièces ou carte",
  Paiement: "Paiement en cours...",
  Impression: "Impression de votre titre...",
  Termine: "Retirez votre ticket",
  Erreur: "Un incident est survenu — veuillez patienter"
};

function ajouterLigneJournal(texte) {
  const horodatage = new Date().toLocaleTimeString();
  journal.value.unshift(`[${horodatage}] ${texte}`);
  if (journal.value.length > 50) {
    journal.value.pop();
  }
}

function surMessageMqtt(topic, message) {
  try {
    const donnees = JSON.parse(message);

    if (topic === "tvm/core/etat") {
      etatCourant.value = donnees.etat;
      ajouterLigneJournal(`État machine → ${donnees.etat}`);
    } else if (topic === "tvm/core/log") {
      ajouterLigneJournal(donnees.message);
    } else if (topic.startsWith("tvm/hardware/")) {
      ajouterLigneJournal(`${topic} : ${message}`);
    }
  } catch {
    ajouterLigneJournal(`${topic} : ${message}`);
  }
}

function simulerEvenement(topic, payload) {
  if (!client) return;
  publierEvenementManuel(client, topic, payload);
}

onMounted(() => {
  client = creerClientMqtt(surMessageMqtt);
});

onBeforeUnmount(() => {
  client?.end();
});
</script>

<template>
  <main class="ecran-tvm">
    <header class="ecran-tvm__entete">
      <h1>Simulateur TVM</h1>
      <p class="ecran-tvm__sous-titre">Distributeur Automatique de Titres — démo technique</p>
    </header>

    <section class="ecran-tvm__affichage">
      <p class="ecran-tvm__etat-label">État courant</p>
      <p class="ecran-tvm__etat-valeur">{{ etatCourant }}</p>
      <p class="ecran-tvm__message">{{ MESSAGES_PAR_ETAT[etatCourant] ?? "..." }}</p>
    </section>

    <section class="ecran-tvm__simulation">
      <h2>Simulation manuelle</h2>
      <div class="ecran-tvm__boutons">
        <button @click="simulerEvenement('tvm/hardware/selection', { destination: 'Antananarivo-Tamatave' })">
          Sélectionner destination
        </button>
        <button @click="simulerEvenement('tvm/hardware/piece', { montant: 200, devise: 'MGA' })">
          Insérer pièce (200 MGA)
        </button>
        <button @click="simulerEvenement('tvm/hardware/carte', { type: 'bancaire', id: 'CARD-DEBUG' })">
          Insérer carte bancaire
        </button>
        <button @click="simulerEvenement('tvm/hardware/panne', { type: 'bourrage_papier' })">
          Simuler une panne
        </button>
      </div>
    </section>

    <section class="ecran-tvm__journal">
      <h2>Journal des événements</h2>
      <ul>
        <li v-for="(ligne, index) in journal" :key="index">{{ ligne }}</li>
      </ul>
    </section>
  </main>
</template>

<style scoped>
.ecran-tvm {
  max-width: 720px;
  margin: 0 auto;
  padding: 2rem;
  font-family: system-ui, sans-serif;
  color: #1a1a1a;
}

.ecran-tvm__entete {
  text-align: center;
  margin-bottom: 1.5rem;
}

.ecran-tvm__sous-titre {
  color: #666;
  font-size: 0.9rem;
}

.ecran-tvm__affichage {
  background: #0f172a;
  color: #f8fafc;
  border-radius: 12px;
  padding: 1.5rem;
  text-align: center;
  margin-bottom: 1.5rem;
}

.ecran-tvm__etat-label {
  font-size: 0.8rem;
  text-transform: uppercase;
  letter-spacing: 0.05em;
  color: #94a3b8;
  margin: 0;
}

.ecran-tvm__etat-valeur {
  font-size: 2rem;
  font-weight: 700;
  margin: 0.25rem 0;
}

.ecran-tvm__message {
  margin: 0;
  color: #cbd5e1;
}

.ecran-tvm__simulation {
  margin-bottom: 1.5rem;
}

.ecran-tvm__boutons {
  display: flex;
  flex-wrap: wrap;
  gap: 0.5rem;
}

button {
  padding: 0.5rem 0.9rem;
  border: 1px solid #cbd5e1;
  border-radius: 8px;
  background: #f8fafc;
  cursor: pointer;
  font-size: 0.85rem;
}

button:hover {
  background: #e2e8f0;
}

.ecran-tvm__journal ul {
  list-style: none;
  padding: 0;
  margin: 0;
  max-height: 260px;
  overflow-y: auto;
  font-family: ui-monospace, monospace;
  font-size: 0.8rem;
  border: 1px solid #e2e8f0;
  border-radius: 8px;
}

.ecran-tvm__journal li {
  padding: 0.35rem 0.6rem;
  border-bottom: 1px solid #f1f5f9;
}
</style>
