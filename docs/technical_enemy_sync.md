# Documentation Technique : Synchronisation Client-Serveur des Entités (Ennemis)

## Contexte
L'objectif était d'implémenter l'apparition et la synchronisation des ennemis (type `Enemy`) entre le serveur et le client, en utilisant une architecture ECS (Entity Component System) et un protocole réseau binaire, tout en s'appuyant sur une configuration Data-Driven (JSON).

## Architecture Implémentée

### 1. Protocole Réseau (`Protocol.hpp`)
Utilisation du message existant `SPAWN_ENTITY` (Type 13) pour notifier le client de la création d'une entité.

```cpp
struct SpawnEntityMessage {
  uint32_t entity_id;
  uint8_t entity_type; // 1 = Enemy
  float pos_x;
  float pos_y;
};
```
*   **Optimisation** : Seules les données minimales (ID, Type, Position) sont transmises. Les données lourdes (sprites, textures) sont résolues localement par le client.

### 2. Côté Serveur (`server/src/main.cpp`)
Le serveur est l'autorité de la simulation.

*   **Logique de Spawn** :
    *   Timer cyclique (2.0s) dans la boucle de jeu.
    *   Génération d'une position Y aléatoire (`rand() % 900 + 50`).
    *   Création de l'entité ECS avec `GameFactory` basé sur le template `enemy` du JSON.
    *   Attribution d'un ID unique avec offset (`20000 + ID`) pour éviter les collisions avec les IDs clients (`0-1000`) et balles (`10000-20000`).
*   **Broadcasting** :
    *   Envoi du paquet `SPAWN_ENTITY` à tous les clients connectés via `broadcastPacket`.

### 3. Côté Client (`client/src/GameplayState.cpp`)
Le client agit comme un "dumb terminal" pour la logique, mais gère le rendu de manière autonome.

*   **Réception (`handleEntitySpawn`)** :
    *   Interception du message `SPAWN_ENTITY`.
    *   Vérification du type (`entityType == 1` pour Enemy).
*   **Reconstruction de l'Entité** :
    *   Création de l'entité locale dans le registre `entt`.
    *   **Data-Driven Loading** : Récupération de la configuration `_enemyConfigTemplate` (chargée depuis `rtype.json` au démarrage).
    *   **Composants** :
        *   `Position` : Initialisé avec les coordonnées reçues du serveur.
        *   `Velocity` : Chargé depuis le JSON (ex: `vx=-100`).
        *   `Sprite` : Configuration complexe chargée depuis le JSON (Texture ID, Source Rect, Animation flag).
*   **Correction Critique** :
    *   Résolution d'un bug de compilation lié aux templates `entt::registry` en utilisant la syntaxe `registry.template emplace<T>(...)` et en qualifiant explicitement les types (`engine::components::Position`).
    *   Correction de la portée de la variable `registry` pour éviter les erreurs "undeclared identifier".

### 4. Configuration (`game_configs/rtype.json`)
Le fichier JSON sert de contrat commun.

```json
"enemy": {
  "components": {
    "sprite": {
      "texture": "enemy",      // Texture chargée par le TextureManager
      "rect": { ... },         // Zone de la spritesheet à afficher
      "animated": true         // Active le système d'animation automatique
    }
  }
}
```

## Flux de Données

1.  **Serveur** : `Tick` -> `SpawnTimer > 2s` -> `Create Entity` -> `Serialize SPAWN_ENTITY` -> `Send UDP`.
2.  **Réseau** : Transport UDP (paquet binaire ~16 octets).
3.  **Client** : `Receive UDP` -> `Deserialize` -> `handleEntitySpawn` -> `Load JSON Config` -> `Create Visual Entity`.

## Conclusion
Cette implémentation assure une synchronisation fluide avec une consommation de bande passante minimale, tout en permettant aux designers de modifier l'apparence et le comportement des ennemis via le JSON sans intervention des développeurs.
