# Documentation Réseau - R-Type

## Table des matières

1. [Architecture Générale](#architecture-générale)
2. [Protocole de Communication](#protocole-de-communication)
3. [Types de Messages](#types-de-messages)
4. [Structure des Paquets](#structure-des-paquets)
5. [Flux de Communication](#flux-de-communication)
6. [Composants Serveur](#composants-serveur)
7. [Composants Client](#composants-client)
8. [Mécanismes de Synchronisation](#mécanismes-de-synchronisation)

---

## Architecture Générale

Le système réseau de R-Type utilise **UDP** (User Datagram Protocol) pour la communication entre le client et le serveur. Cette architecture offre :

- **Faible latence** : UDP est plus rapide que TCP car il n'a pas de mécanisme de retransmission
- **Simplicité** : Pas de gestion de connexion complexe
- **Efficacité** : Parfait pour les jeux temps réel où les données obsolètes peuvent être ignorées

### Composants Principaux

```
┌─────────────┐                    ┌─────────────┐
│   Client    │◄────── UDP ───────►│   Serveur   │
│             │                    │             │
│ NetworkMgr  │                    │ UdpServer   │
│             │                    │ ClientMgr   │
│             │                    │ MessageQ    │
└─────────────┘                    └─────────────┘
```

---

## Protocole de Communication

### Version du Protocole

Le protocole actuel est en **version 1**. La version est incluse dans chaque en-tête de paquet pour permettre des mises à jour futures.

### Format des Paquets

Chaque paquet réseau suit une structure fixe :

```
┌─────────────────────────────────────┐
│         En-tête (12 bytes)          │
├─────────────────────────────────────┤
│  type          : 1 byte             │
│  version       : 1 byte             │
│  payload_size  : 2 bytes            │
│  sequence      : 4 bytes           │
│  timestamp     : 4 bytes           │
├─────────────────────────────────────┤
│         Payload (variable)          │
└─────────────────────────────────────┘
```

---

## Structure des Paquets

### En-tête de Paquet (PacketHeader)

```cpp
struct PacketHeader {
    uint8_t type;           // Type de message (MessageType)
    uint8_t version;        // Version du protocole (actuellement 1)
    uint16_t payload_size;  // Taille du payload en bytes
    uint32_t sequence;      // Numéro de séquence pour l'ordonnancement
    uint32_t timestamp;     // Timestamp Unix (secondes depuis l'époque)
};
```

**Taille totale** : 12 bytes (avec `#pragma pack(push, 1)` pour éviter le padding)

### Numéros de Séquence

Chaque paquet contient un numéro de séquence qui permet :
- De détecter les paquets perdus ou dupliqués
- D'ordonner les messages si nécessaire
- De synchroniser l'état entre client et serveur

---

## Types de Messages

### Messages Client → Serveur

| Type | Valeur | Description |
|------|--------|-------------|
| `CONNECT` | 1 | Demande de connexion au serveur |
| `DISCONNECT` | 2 | Notification de déconnexion |
| `INPUT` | 3 | Envoi des entrées utilisateur |
| `HEARTBEAT` | 4 | Signal de vie pour maintenir la connexion |

### Messages Serveur → Client

| Type | Valeur | Description |
|------|--------|-------------|
| `CONNECT_ACK` | 10 | Accusé de réception de connexion |
| `DISCONNECT_ACK` | 11 | Accusé de réception de déconnexion |
| `UPDATE_ENTITY` | 12 | Mise à jour d'une entité existante |
| `SPAWN_ENTITY` | 13 | Création d'une nouvelle entité |
| `DESTROY_ENTITY` | 14 | Suppression d'une entité |
| `PLAYER_JOINED` | 15 | Notification qu'un joueur a rejoint |
| `PLAYER_LEFT` | 16 | Notification qu'un joueur a quitté |
| `HEARTBEAT_ACK` | 17 | Accusé de réception du heartbeat |

---

## Détails des Messages

### CONNECT (Client → Serveur)

**Payload** : `ConnectMessage`

```cpp
struct ConnectMessage {
    char player_name[32];  // Nom du joueur (null-terminated)
    uint8_t client_version; // Version du client
};
```

**Taille** : 33 bytes

**Utilisation** : Envoyé par le client lors de la connexion initiale.

---

### CONNECT_ACK (Serveur → Client)

**Payload** : `ConnectAckMessage`

```cpp
struct ConnectAckMessage {
    uint32_t client_id;     // ID client assigné par le serveur
    uint8_t success;        // 1 = succès, 0 = échec
    char message[64];       // Message optionnel
};
```

**Taille** : 69 bytes

**Utilisation** : Réponse du serveur à une demande de connexion. Contient l'ID client assigné.

---

### INPUT (Client → Serveur)

**Payload** : `InputMessage`

```cpp
struct InputMessage {
    uint32_t client_id;
    uint8_t input_flags;    // Bitfield: UP=1, DOWN=2, LEFT=4, RIGHT=8, SHOOT=16
};
```

**Taille** : 5 bytes

**Flags d'entrée** :
- `UP = 1` (bit 0)
- `DOWN = 2` (bit 1)
- `LEFT = 4` (bit 2)
- `RIGHT = 8` (bit 3)
- `SHOOT = 16` (bit 4)

**Exemple** : `input_flags = 9` signifie UP (1) + RIGHT (8)

---

### UPDATE_ENTITY (Serveur → Client)

**Payload** : `UpdateEntityMessage`

```cpp
struct UpdateEntityMessage {
    uint32_t entity_id;
    float pos_x;
    float pos_y;
    float vel_x;
    float vel_y;
    uint8_t state;          // État de l'entité (vivant, mort, etc.)
};
```

**Taille** : 21 bytes

**Utilisation** : Mise à jour de la position et de la vélocité d'une entité existante.

---

### SPAWN_ENTITY (Serveur → Client)

**Payload** : `SpawnEntityMessage`

```cpp
struct SpawnEntityMessage {
    uint32_t entity_id;
    uint8_t entity_type;    // 0=player, 1=enemy, 2=missile, etc.
    float pos_x;
    float pos_y;
};
```

**Taille** : 13 bytes

**Types d'entités** :
- `0` : Joueur
- `1` : Ennemi
- `2` : Missile
- `3+` : Autres types d'entités

---

### DESTROY_ENTITY (Serveur → Client)

**Payload** : `DestroyEntityMessage`

```cpp
struct DestroyEntityMessage {
    uint32_t entity_id;
};
```

**Taille** : 4 bytes

**Utilisation** : Notification de suppression d'une entité du jeu.

---

### PLAYER_JOINED (Serveur → Client)

**Payload** : `PlayerJoinedMessage`

```cpp
struct PlayerJoinedMessage {
    uint32_t client_id;
    char player_name[32];
};
```

**Taille** : 36 bytes

**Utilisation** : Notification à tous les clients qu'un nouveau joueur a rejoint la partie.

---

### PLAYER_LEFT (Serveur → Client)

**Payload** : `PlayerLeftMessage`

```cpp
struct PlayerLeftMessage {
    uint32_t client_id;
};
```

**Taille** : 4 bytes

**Utilisation** : Notification à tous les clients qu'un joueur a quitté la partie.

---

### HEARTBEAT / HEARTBEAT_ACK (Bidirectionnel)

**Payload** : `HeartbeatMessage`

```cpp
struct HeartbeatMessage {
    uint32_t client_id;
    uint32_t timestamp;
};
```

**Taille** : 8 bytes

**Utilisation** : Signal de vie envoyé périodiquement pour maintenir la connexion active et détecter les déconnexions.

---

## Flux de Communication

### 1. Connexion

```
Client                          Serveur
  |                                |
  |─── CONNECT ────────────────────>|
  |   (player_name, version)        |
  |                                | [Traite la connexion]
  |                                | [Crée ClientInfo]
  |                                | [Assigne client_id]
  |<── CONNECT_ACK ─────────────────|
  |   (client_id, success)          |
  |                                |
  |─── HEARTBEAT ──────────────────>|
  |                                |
  |<── HEARTBEAT_ACK ───────────────|
  |                                |
  |<── PLAYER_JOINED ───────────────|
  |   (client_id, player_name)      |
```

### 2. Pendant le Jeu

```
Client                          Serveur
  |                                |
  |─── INPUT ──────────────────────>|
  |   (client_id, input_flags)      |
  |                                | [Traite les entrées]
  |                                | [Met à jour le monde]
  |<── UPDATE_ENTITY ───────────────|
  |   (entity_id, pos, vel)         |
  |                                |
  |<── SPAWN_ENTITY ────────────────|
  |   (entity_id, type, pos)        |
  |                                |
  |<── DESTROY_ENTITY ──────────────|
  |   (entity_id)                   |
```

### 3. Déconnexion

```
Client                          Serveur
  |                                |
  |─── DISCONNECT ─────────────────>|
  |                                | [Supprime ClientInfo]
  |<── DISCONNECT_ACK ──────────────|
  |                                |
  |                                | [Envoie PLAYER_LEFT]
  |                                |   à tous les clients]
```

---

## Composants Serveur

### UdpServer

**Fichier** : `server/src/UdpServer.hpp` / `server/src/UdpServer.cpp`

**Responsabilités** :
- Gestion du socket UDP
- Réception asynchrone des messages
- Envoi asynchrone des messages
- Intégration avec `MessageQueue` pour la communication thread-safe

**Caractéristiques** :
- Socket non-bloquant (`non_blocking(true)`)
- Utilise ASIO pour les opérations asynchrones
- Buffer de réception de 1024 bytes
- Supporte un callback ou une queue de messages

**Méthodes principales** :
- `start()` : Démarre l'écoute sur le port
- `send(data, endpoint)` : Envoie des données à un endpoint
- `poll()` : Traite les opérations asynchrones sans bloquer
- `setMessageQueue(queue)` : Configure la queue de messages

---

### ClientManager

**Fichier** : `server/src/ClientManager.hpp`

**Responsabilités** :
- Gestion des clients connectés
- Détection des timeouts (clients inactifs)
- Association client ↔ entité de jeu
- Thread-safe avec mutex

**Structure ClientInfo** :
```cpp
struct ClientInfo {
    uint32_t id;                    // ID unique du client
    asio::ip::udp::endpoint endpoint; // Endpoint réseau
    std::string player_name;         // Nom du joueur
    std::chrono::steady_clock::time_point last_heartbeat; // Dernier heartbeat
    engine::Entity entity_id;        // Entité associée dans le jeu
    bool connected;                 // État de connexion
};
```

**Méthodes principales** :
- `addClient(endpoint, name)` : Ajoute un nouveau client
- `removeClient(client_id)` : Supprime un client
- `updateHeartbeat(client_id)` : Met à jour le timestamp du heartbeat
- `checkTimeouts()` : Retourne la liste des clients ayant expiré
- `getClient(client_id)` : Récupère les informations d'un client
- `setEntityId(client_id, entity_id)` : Associe une entité à un client

**Timeout par défaut** : 10 secondes

---

### MessageQueue

**Fichier** : `server/src/MessageQueue.hpp`

**Responsabilités** :
- Queue thread-safe pour les messages réseau
- Communication entre le thread réseau et le thread de jeu
- Supporte les opérations bloquantes et non-bloquantes

**Structure NetworkMessage** :
```cpp
struct NetworkMessage {
    std::vector<uint8_t> data;      // Données binaires
    asio::ip::udp::endpoint sender;  // Expéditeur
};
```

**Méthodes principales** :
- `push(message)` : Ajoute un message à la queue
- `tryPop()` : Récupère un message sans bloquer (retourne `nullopt` si vide)
- `pop()` : Récupère un message en bloquant jusqu'à ce qu'un soit disponible
- `empty()` : Vérifie si la queue est vide
- `size()` : Retourne le nombre de messages dans la queue

**Utilisation typique** :
```cpp
// Thread réseau
message_queue.push(NetworkMessage(data, endpoint));

// Thread de jeu
while (!message_queue.empty()) {
    auto msg = message_queue.tryPop();
    if (msg) {
        // Traiter le message
    }
}
```

---

## Composants Client

### NetworkManager

**Fichier** : `client/include/client/NetworkManager.hpp` / `client/src/NetworkManager.cpp`

**Responsabilités** :
- Gestion de la connexion au serveur
- Envoi des entrées utilisateur
- Réception et traitement des mises à jour du serveur
- Gestion du heartbeat automatique
- Thread séparé pour les opérations réseau (ASIO)

**Méthodes publiques** :
- `connect(host, port)` : Se connecte au serveur
- `disconnect()` : Se déconnecte du serveur
- `sendInput(inputFlags)` : Envoie les entrées utilisateur
- `isConnected()` : Vérifie l'état de connexion
- `getPlayerList()` : Récupère la liste des joueurs connectés
- `processPackets(handler)` : Traite les paquets reçus

**Callbacks** :
- `onEntityUpdate(entityId, x, y, vx, vy, state)` : Appelé lors d'une mise à jour d'entité
- `onEntitySpawn(entityId, type, x, y)` : Appelé lors de la création d'une entité

**Mécanisme de réception** :
- Utilise un thread séparé pour l'`io_context` ASIO
- Réception asynchrone avec `async_receive_from`
- Les paquets reçus sont stockés dans une queue thread-safe

**Heartbeat** :
- Envoyé automatiquement toutes les secondes
- Utilise `asio::steady_timer` pour la périodicité
- Arrêté automatiquement lors de la déconnexion

---

## Mécanismes de Synchronisation

### Heartbeat

**Objectif** : Maintenir la connexion active et détecter les déconnexions.

**Fonctionnement** :
1. Le client envoie un `HEARTBEAT` toutes les secondes
2. Le serveur répond avec un `HEARTBEAT_ACK`
3. Le serveur met à jour `last_heartbeat` dans `ClientInfo`
4. Le serveur vérifie périodiquement les timeouts

**Avantages** :
- Détection rapide des déconnexions (10 secondes max)
- Maintien de la connexion NAT ouverte
- Mesure de la latence possible (via timestamp)

---

### Gestion des Timeouts

**Implémentation** : `ClientManager::checkTimeouts()`

**Processus** :
1. Parcourt tous les clients connectés
2. Calcule le temps écoulé depuis le dernier heartbeat
3. Si le temps dépasse le timeout (10s par défaut), le client est considéré comme déconnecté
4. Retourne la liste des clients expirés pour traitement

**Utilisation typique** :
```cpp
// Dans la boucle de jeu
auto timed_out = client_manager.checkTimeouts();
for (const auto& client : timed_out) {
    // Nettoyer l'entité du client
    // Envoyer PLAYER_LEFT à tous les autres clients
    // Libérer les ressources
}
```

---

### Numéros de Séquence

**Objectif** : Permettre l'ordonnancement et la détection de paquets perdus.

**Implémentation** :
- Chaque paquet contient un `sequence` (uint32_t)
- Le client incrémente le numéro de séquence à chaque envoi
- Le serveur peut utiliser ce numéro pour :
  - Détecter les paquets dupliqués
  - Réordonner les paquets si nécessaire
  - Mesurer la perte de paquets

**Note** : Actuellement, les numéros de séquence sont générés mais pas encore utilisés pour la validation côté serveur.

---

### Thread Safety

**Problème** : Les opérations réseau sont asynchrones et peuvent se produire dans différents threads.

**Solutions** :
- **MessageQueue** : Utilise `std::mutex` et `std::condition_variable` pour la synchronisation
- **ClientManager** : Toutes les méthodes sont protégées par un `std::mutex`
- **NetworkManager** : Utilise des mutex pour protéger les structures de données partagées (`_players`, `_packetQueue`)

**Architecture thread-safe** :
```
Thread Réseau          Thread Jeu
     |                      |
     |─── MessageQueue ────>|
     |   (thread-safe)      |
     |                      | [Traite les messages]
```

---

## Sérialisation / Désérialisation

### Classe Packet

**Fichier** : `server/src/Protocol.hpp`

**Responsabilités** :
- Sérialisation des paquets en bytes
- Désérialisation des bytes en paquets
- Validation des paquets
- Gestion du header et du payload

**Méthodes principales** :
- `serialize()` : Convertit le paquet en `vector<uint8_t>`
- `deserialize(buffer)` : Crée un paquet depuis un buffer
- `setPayload<T>(data)` : Définit le payload depuis une structure
- `getPayload<T>()` : Récupère le payload comme une structure
- `validate()` : Valide le paquet (version, taille, type)

**Exemple d'utilisation** :
```cpp
// Création et envoi
Packet packet(MessageType::INPUT, sequence++);
InputMessage msg;
msg.client_id = client_id;
msg.input_flags = flags;
packet.setPayload(msg);
auto data = packet.serialize();
socket.send(data, endpoint);

// Réception et traitement
auto buffer = receive();
Packet packet = Packet::deserialize(buffer);
if (packet.validate() && packet.getType() == MessageType::UPDATE_ENTITY) {
    auto msg = packet.getPayload<UpdateEntityMessage>();
    // Traiter le message
}
```

---

## Bonnes Pratiques

### Côté Serveur

1. **Validation** : Toujours valider les paquets avec `packet.validate()`
2. **Gestion des erreurs** : Gérer gracieusement les paquets malformés
3. **Timeout** : Vérifier régulièrement les timeouts (dans la boucle de jeu)
4. **Broadcast** : Utiliser des boucles pour envoyer à tous les clients
5. **Thread safety** : Toujours utiliser `ClientManager` pour accéder aux clients

### Côté Client

1. **Heartbeat** : Ne pas désactiver le heartbeat automatique
2. **Reconnexion** : Implémenter une logique de reconnexion en cas d'échec
3. **Interpolation** : Utiliser les mises à jour pour interpoler les positions
4. **Queue** : Traiter régulièrement la queue de paquets dans la boucle de jeu
5. **Callbacks** : Définir les callbacks avant la connexion

---

## Limitations et Améliorations Futures

### Limitations Actuelles

1. **Pas de retransmission** : UDP ne garantit pas la livraison
2. **Pas de chiffrement** : Les données sont envoyées en clair
3. **Pas de compression** : Les paquets ne sont pas compressés
4. **Pas de validation de séquence** : Les numéros de séquence ne sont pas vérifiés
5. **Pas de rate limiting** : Pas de limitation du débit d'envoi

### Améliorations Possibles

1. **Reliable UDP** : Implémenter un système de retransmission pour les messages critiques
2. **Chiffrement** : Ajouter DTLS ou un chiffrement personnalisé
3. **Compression** : Compresser les payloads pour réduire la bande passante
4. **Rate limiting** : Limiter le nombre de paquets par seconde
5. **Lag compensation** : Implémenter une compensation de latence pour les tirs
6. **Client-side prediction** : Prédire les mouvements côté client
7. **Server reconciliation** : Corriger les prédictions avec les mises à jour serveur

---

## Exemples de Code

### Serveur : Traitement d'un message CONNECT

```cpp
auto msg = message_queue.tryPop();
if (msg) {
    Packet packet = Packet::deserialize(msg->data);
    if (packet.validate() && packet.getType() == MessageType::CONNECT) {
        auto connect_msg = packet.getPayload<ConnectMessage>();

        // Ajouter le client
        uint32_t client_id = client_manager.addClient(
            msg->sender,
            std::string(connect_msg.player_name)
        );

        // Envoyer CONNECT_ACK
        Packet ack(MessageType::CONNECT_ACK, packet.header.sequence);
        ConnectAckMessage ack_msg;
        ack_msg.client_id = client_id;
        ack_msg.success = 1;
        std::strcpy(ack_msg.message, "Welcome!");
        ack.setPayload(ack_msg);

        udp_server.send(ack.serialize(), msg->sender);

        // Notifier les autres clients
        broadcastPlayerJoined(client_id, connect_msg.player_name);
    }
}
```

### Client : Envoi d'entrées

```cpp
void GameplayState::handleInput() {
    uint8_t flags = 0;
    if (isKeyPressed(UP)) flags |= 1;
    if (isKeyPressed(DOWN)) flags |= 2;
    if (isKeyPressed(LEFT)) flags |= 4;
    if (isKeyPressed(RIGHT)) flags |= 8;
    if (isKeyPressed(SHOOT)) flags |= 16;

    if (flags != 0) {
        network_manager.sendInput(flags);
    }
}
```

### Client : Traitement des mises à jour d'entités

```cpp
network_manager.onEntityUpdate = [this](uint32_t id, float x, float y,
                                         float vx, float vy, uint8_t state) {
    // Mettre à jour l'entité dans le monde local
    auto entity = world.getEntity(id);
    if (entity != entt::null) {
        auto& pos = world.getComponent<Position>(entity);
        auto& vel = world.getComponent<Velocity>(entity);

        pos.x = x;
        pos.y = y;
        vel.x = vx;
        vel.y = vy;
    }
};
```

---

## Conclusion

Ce protocole réseau offre une base solide pour un jeu multijoueur temps réel. Il est conçu pour être :
- **Simple** : Structure de paquets claire et facile à comprendre
- **Efficace** : Utilisation d'UDP pour une faible latence
- **Extensible** : Versioning du protocole pour les futures mises à jour
- **Robuste** : Gestion des timeouts et heartbeat pour la détection de déconnexions

Pour toute question ou amélioration, référez-vous aux fichiers source dans `server/src/` et `client/src/`.

