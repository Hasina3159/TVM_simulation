# ==========================================================
# Stage 1 : builder — compile Paho MQTT (C + C++) et le binaire
# ==========================================================
FROM ubuntu:22.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    git \
    libssl-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# --- Paho MQTT C (dépendance de Paho MQTT C++) ---
RUN git clone --branch v1.3.13 --depth 1 https://github.com/eclipse/paho.mqtt.c.git /tmp/paho.mqtt.c \
    && cmake -S /tmp/paho.mqtt.c -B /tmp/paho.mqtt.c/build \
        -DPAHO_WITH_SSL=ON -DPAHO_BUILD_STATIC=ON -DPAHO_ENABLE_TESTING=OFF \
    && cmake --build /tmp/paho.mqtt.c/build --target install -j"$(nproc)"

# --- Paho MQTT C++ ---
RUN git clone --branch v1.3.2 --depth 1 https://github.com/eclipse/paho.mqtt.cpp.git /tmp/paho.mqtt.cpp \
    && cmake -S /tmp/paho.mqtt.cpp -B /tmp/paho.mqtt.cpp/build \
        -DPAHO_BUILD_STATIC=ON -DPAHO_WITH_SSL=ON -DPAHO_BUILD_TESTS=OFF -DPAHO_BUILD_SAMPLES=OFF \
    && cmake --build /tmp/paho.mqtt.cpp/build --target install -j"$(nproc)"

RUN ldconfig

WORKDIR /app
COPY CMakeLists.txt ./
COPY include ./include
COPY src ./src
COPY tests ./tests

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j"$(nproc)"

# ==========================================================
# Stage 2 : runtime — image légère avec juste le binaire
# ==========================================================
FROM ubuntu:22.04 AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libssl3 \
    && rm -rf /var/lib/apt/lists/*

# Récupère les libs Paho compilées + le binaire
COPY --from=builder /usr/local/lib/ /usr/local/lib/
COPY --from=builder /app/build/hardware_simulator /usr/local/bin/hardware_simulator
RUN ldconfig

ENV MQTT_BROKER_HOST=mqtt-broker
ENV MQTT_BROKER_PORT=1883
ENV EVENT_INTERVAL_MS=4000

ENTRYPOINT ["/usr/local/bin/hardware_simulator"]
