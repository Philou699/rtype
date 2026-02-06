# Architecture Réseau - R-Type

## Vue d'ensemble

Ce document décrit l'architecture réseau détaillée du projet R-Type, incluant les interactions entre les composants, les flux de données et les décisions de conception.

---

## Architecture Multi-Threads

### Serveur

Le serveur utilise une architecture multi-threads pour séparer les opérations réseau des opérations de jeu :

```
┌─────────────────────────────────────────────────────────┐
│                    Thread Réseau                        │
│  ┌──────────────┐         ┌──────────────┐            │
│  │  UdpServer   │────────►│ MessageQueue │            │
│  │  (ASIO)      │         │ (thread-safe)│            │
│  └──────────────┘         └──────────────┘            │
│         │                          │                   │
│         │ async_receive_from        │                   │
│         │                          │                   │
└─────────┼──────────────────────────┼───────────────────┘
          │                          │
          │                          ▼
          │                  ┌──────────────┐
          │                  │   Thread     │
          │                  │   de Jeu     │
          │                  │              │
          │                  │  GameLoop    │
          │                  │  ClientMgr   │
          │                  │  World (ECS) │
          │                  └──────────────┘
          │
          ▼
    ┌──────────────┐
    │   Socket     │
    │     UDP      │
    └──────────────┘
```

**Séparation des responsabilités** :
- **Thread Réseau** : Gère uniquement la réception/émission de paquets UDP
- **Thread de Jeu** : Traite les messages, met à jour le monde, envoie les mises à jour

**Communication** : Via `MessageQueue` thread-safe

---

### Client

Le client utilise également un thread séparé pour les opérations réseau :

```
┌─────────────────────────────────────────────────────────┐
│              Thread Principal (Jeu)                      │
│  ┌──────────────┐         ┌──────────────┐            │
│  │ GameplayState│────────►│ NetworkMgr   │            │
│  │              │         │ (interface)  │            │
│  └──────────────┘         └──────────────┘            │
│         │                          │                   │
│         │ sendInput()              │                   │
│         │                          │                   │
└─────────┼──────────────────────────┼───────────────────┘
          │                          │
          │                          │
          │                  ┌──────────────┐
          │                  │ Thread Réseau │
          │                  │              │
          │                  │  ASIO IO     │
          │                  │  Context     │
          │                  │              │
          │                  │ async_*      │
          │                  └──────────────┘
          │                          │
          │                          ▼
          │                  ┌──────────────┐
          │                  │   Socket     │
          │                  │     UDP     │
          │                  └──────────────┘
          │
          ▼
    ┌──────────────┐
    │   Callbacks  │
    │ onEntity*    │
    └──────────────┘
```

**Communication** :
- Thread principal → Thread réseau : Via méthodes publiques (`sendInput()`)
- Thread réseau → Thread principal : Via callbacks (`onEntityUpdate`, `onEntitySpawn`)

---

## Flux de Données

### Connexion d'un Client

```
┌──────────┐                    ┌──────────┐                    ┌──────────┐
│  Client  │                    │ UdpServer│                    │GameLoop   │
└────┬─────┘                    └────┬─────┘                    └────┬─────┘
     │                               │                               │
     │ 1. connect(host, port)        │                               │
     │───────────────────────────────>│                               │
     │                               │                               │
     │ 2. async_receive_from()       │                               │
     │<───────────────────────────────│                               │
     │                               │                               │
     │ 3. CONNECT packet              │                               │
     │───────────────────────────────>│                               │
     │                               │                               │
     │                               │ 4. push(NetworkMessage)       │
     │                               │───────────────────────────────>│
     │                               │                               │
     │                               │                               │ 5. tryPop()
     │                               │                               │<───────────
     │                               │                               │
     │                               │                               │ 6. Deserialize
     │                               │                               │    Validate
     │                               │                               │    Process
     │                               │                               │
     │                               │                               │ 7. addClient()
     │                               │                               │    (ClientMgr)
     │                               │                               │
     │                               │ 8. CONNECT_ACK                │
     │                               │<───────────────────────────────│
     │                               │                               │
     │ 9. CONNECT_ACK                │                               │
     │<───────────────────────────────│                               │
     │                               │                               │
     │ 10. Set _connected = true     │                               │
     │     Start heartbeat           │                               │
     │                               │                               │
```

**Étapes détaillées** :

1. **Client** : Appelle `connect(host, port)`
2. **UdpServer** : Démarre l'écoute asynchrone
3. **Client** : Envoie un paquet `CONNECT` avec le nom du joueur
4. **UdpServer** : Reçoit le paquet et le pousse dans `MessageQueue`
5. **GameLoop** : Récupère le message de la queue
6. **GameLoop** : Désérialise, valide et traite le paquet
7. **ClientManager** : Ajoute le client et assigne un ID
8. **GameLoop** : Envoie `CONNECT_ACK` via `UdpServer`
9. **Client** : Reçoit `CONNECT_ACK` et initialise la connexion
10. **Client** : Démarre le heartbeat automatique

---

### Envoi d'Entrées Utilisateur

```
┌──────────┐                    ┌──────────┐                    ┌──────────┐
│  Client  │                    │ UdpServer│                    │GameLoop   │
│ (Thread  │                    │          │                    │          │
│ Principal)│                   │          │                    │          │
└────┬─────┘                    └────┬─────┘                    └────┬─────┘
     │                               │                               │
     │ 1. User presses key           │                               │
     │                               │                               │
     │ 2. sendInput(flags)           │                               │
     │───────────────────────────────>│                               │
     │                               │                               │
     │ 3. async_send_to()            │                               │
     │    (Thread Réseau)            │                               │
     │                               │                               │
     │ 4. INPUT packet                │                               │
     │───────────────────────────────>│                               │
     │                               │                               │
     │                               │ 5. push(NetworkMessage)      │
     │                               │───────────────────────────────>│
     │                               │                               │
     │                               │                               │ 6. tryPop()
     │                               │                               │<───────────
     │                               │                               │
     │                               │                               │ 7. Process INPUT
     │                               │                               │    Update World
     │                               │                               │
     │                               │                               │ 8. Broadcast
     │                               │                               │    UPDATE_ENTITY
     │                               │                               │
```

**Caractéristiques** :
- Les entrées sont envoyées immédiatement (pas de buffering)
- Le serveur traite les entrées dans la boucle de jeu
- Les mises à jour sont broadcastées à tous les clients

---

### Réception de Mises à Jour

```
┌──────────┐                    ┌──────────┐                    ┌──────────┐
│  Client  │                    │ UdpServer│                    │GameLoop   │
│ (Thread  │                    │          │                    │          │
│ Réseau)  │                    │          │                    │          │
└────┬─────┘                    └────┬─────┘                    └────┬─────┘
     │                               │                               │
     │                               │                               │ 1. Game tick
     │                               │                               │    Broadcast
     │                               │                               │    UPDATE_ENTITY
     │                               │                               │
     │                               │ 2. async_send_to()            │
     │                               │<───────────────────────────────│
     │                               │                               │
     │ 3. UPDATE_ENTITY packet        │                               │
     │<───────────────────────────────│                               │
     │                               │                               │
     │ 4. handleReceive()             │                               │
     │    Deserialize                │                               │
     │    Validate                   │                               │
     │                               │                               │
     │ 5. onEntityUpdate callback    │                               │
     │    (Thread Principal)          │                               │
     │───────────────────────────────>│                               │
     │                               │                               │
     │ 6. Update local World          │                               │
     │                               │                               │
```

**Points importants** :
- Les callbacks sont appelés depuis le thread réseau
- Le thread principal doit synchroniser l'accès au monde de jeu
- Les mises à jour peuvent arriver dans le désordre (UDP)

---

## Gestion de la Concurrence

### Serveur : MessageQueue

La `MessageQueue` utilise plusieurs mécanismes de synchronisation :

```cpp
class MessageQueue {
    mutable std::mutex mutex_;              // Protection de la queue
    std::condition_variable cv_;            // Pour les opérations bloquantes
    std::queue<NetworkMessage> queue_;      // Queue de messages
};
```

**Opérations thread-safe** :
- `push()` : Ajoute un message (thread réseau)
- `tryPop()` : Récupère un message sans bloquer (thread de jeu)
- `pop()` : Récupère un message en bloquant (thread de jeu)

**Garanties** :
- Pas de race condition grâce au mutex
- Pas de perte de messages grâce à la queue
- Notification automatique avec `condition_variable`

---

### Serveur : ClientManager

Le `ClientManager` protège toutes ses opérations avec un mutex :

```cpp
class ClientManager {
    mutable std::mutex mutex_;              // Protection des clients
    std::map<uint32_t, ClientInfo> clients_; // Registre des clients
};
```

**Toutes les méthodes sont protégées** :
- `addClient()` : Ajout thread-safe
- `removeClient()` : Suppression thread-safe
- `getClient()` : Lecture thread-safe
- `checkTimeouts()` : Vérification thread-safe

**Pattern utilisé** : `std::lock_guard<std::mutex>` pour RAII

---

### Client : NetworkManager

Le `NetworkManager` utilise plusieurs mutex pour différentes structures :

```cpp
class NetworkManager {
    std::queue<std::vector<uint8_t>> _packetQueue;
    std::mutex _queueMutex;                 // Protection de la queue

    std::map<uint32_t, std::string> _players;
    mutable std::mutex _playersMutex;       // Protection de la liste
};
```

**Séparation des mutex** : Permet un meilleur parallélisme (moins de contention)

---

## Gestion des Erreurs

### Paquets Malformés

**Côté Serveur** :
```cpp
try {
    Packet packet = Packet::deserialize(buffer);
    if (!packet.validate()) {
        // Ignorer le paquet
        return;
    }
    // Traiter le paquet
} catch (const std::exception& e) {
    // Log l'erreur et ignorer
    std::cerr << "Invalid packet: " << e.what() << std::endl;
}
```

**Stratégie** : Ignorer silencieusement les paquets invalides pour éviter les attaques DoS

---

### Déconnexions

**Détection** :
- **Timeout** : Si aucun heartbeat reçu pendant 10 secondes
- **Explicite** : Réception d'un paquet `DISCONNECT`

**Nettoyage** :
1. Supprimer le client de `ClientManager`
2. Supprimer l'entité du monde de jeu
3. Envoyer `PLAYER_LEFT` à tous les autres clients
4. Libérer les ressources associées

---

### Erreurs Réseau

**ASIO Error Codes** :
- `asio::error::operation_aborted` : Opération annulée (normal lors de l'arrêt)
- `asio::error::connection_refused` : Connexion refusée
- `asio::error::network_unreachable` : Réseau inaccessible

**Gestion** :
- Log les erreurs pour le débogage
- Continuer l'écoute même après une erreur (sauf `operation_aborted`)
- Ne pas crasher l'application

---

## Optimisations

### Réduction de la Bande Passante

**Techniques actuelles** :
- Paquets binaires (pas de JSON/XML)
- Structures compactes avec `#pragma pack(1)`
- Pas de données redondantes dans les paquets

**Améliorations possibles** :
- Compression des payloads (zlib, lz4)
- Delta compression (envoyer seulement les changements)
- Fréquence adaptative (envoyer moins souvent si pas de changement)

---

### Réduction de la Latence

**Techniques actuelles** :
- UDP (pas de retransmission)
- Opérations asynchrones (pas de blocage)
- Thread séparé pour le réseau

**Améliorations possibles** :
- Client-side prediction
- Lag compensation
- Interpolation des positions
- Priorisation des paquets (entrées > mises à jour)

---

### Scalabilité

**Limitations actuelles** :
- Pas de limite sur le nombre de clients
- Broadcast à tous les clients (O(n))
- Pas de spatial partitioning

**Améliorations possibles** :
- Limite de clients (ex: 4 joueurs max)
- Envoi sélectif (seulement aux clients proches)
- Spatial partitioning (envoyer seulement ce qui est visible)
- Load balancing (plusieurs serveurs)

---

## Sécurité

### Vulnérabilités Actuelles

1. **Pas de chiffrement** : Les données sont en clair
2. **Pas d'authentification** : N'importe qui peut se connecter
3. **Pas de validation côté serveur** : Les entrées ne sont pas vérifiées
4. **Pas de rate limiting** : Risque de spam

### Recommandations

1. **Chiffrement** : Utiliser DTLS ou un chiffrement personnalisé
2. **Authentification** : Tokens JWT ou système de clés
3. **Validation** : Vérifier les entrées (vitesse max, limites)
4. **Rate limiting** : Limiter le nombre de paquets par seconde
5. **Sanitization** : Valider tous les inputs (noms, positions, etc.)

---

## Tests et Débogage

### Logging

**Niveaux de log** :
- `[UdpServer]` : Opérations réseau de bas niveau
- `[ClientManager]` : Gestion des clients
- `[Network]` : Opérations réseau côté client
- `[GameLoop]` : Boucle de jeu

**Format** : `[Component] Message`

### Outils de Débogage

1. **Wireshark** : Capture et analyse des paquets UDP
2. **tcpdump** : Capture réseau en ligne de commande
3. **Logs** : Vérifier les logs pour les erreurs
4. **Valgrind** : Détecter les fuites mémoire

### Tests Recommandés

1. **Tests unitaires** : Sérialisation/désérialisation
2. **Tests d'intégration** : Connexion/déconnexion
3. **Tests de charge** : Plusieurs clients simultanés
4. **Tests de résilience** : Perte de paquets, déconnexions

---

## Conclusion

L'architecture réseau de R-Type est conçue pour :
- **Performance** : UDP asynchrone avec threads séparés
- **Simplicité** : Structure claire et facile à comprendre
- **Robustesse** : Gestion des erreurs et timeouts
- **Extensibilité** : Versioning du protocole

Pour plus de détails sur le protocole, voir [network_protocol.md](./network_protocol.md).

