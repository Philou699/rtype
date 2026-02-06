# Documentation de l'Architecture Data-Driven (JSON)

Ce document explique comment le fichier de configuration `rtype.json` est utilisé pour synchroniser la logique serveur et le rendu client sans duplication de code ni recompilation.

## 1. Principe Général

Le projet utilise une approche **Data-Driven** (pilotée par les données). Au lieu de coder les propriétés des entités (vitesse, points de vie, sprite) en dur dans le C++, elles sont définies dans un fichier externe : `game_configs/rtype.json`.

Ce fichier est chargé au démarrage par :
- **Le Serveur** : Pour gérer la logique (physique, collisions, gameplay).
- **Le Client** : Pour gérer le rendu (textures, animations, sons).

## 2. Structure du JSON

Chaque entité est définie par un objet dans le tableau `entities`. Voici l'exemple d'un ennemi de base :

```json
{
  "id": "enemy_basic_1",
  "type": "enemy",
  "components": {
    "position": { "x": 1800, "y": 200 },
    "velocity": { "vx": -100, "vy": 0 },
    "collision": { "width": 33, "height": 36 },
    "sprite": {
      "texture": "enemy",
      "rect": { "x": 0, "y": 0, "width": 33, "height": 36 },
      "animated": true
    },
    "enemy": { "health": 50, "damage": 10 }
  }
}
```

## 3. Rôle Côté Serveur (Logique)

Le serveur utilise ce fichier pour créer les entités avec leurs propriétés physiques et logiques.

*   **Fichier concerné** : `server/src/main.cpp`
*   **Utilisation** :
    1.  Le serveur lit `velocity` pour savoir à quelle vitesse l'entité se déplace (`vx: -100`).
    2.  Il lit `collision` pour définir la taille de la hitbox.
    3.  Il lit `enemy` pour connaître les points de vie.
*   **Optimisation Réseau** :
    Lorsqu'il fait apparaître un ennemi, le serveur envoie **uniquement le type** (`type: 1`) au client, et non toutes les propriétés graphiques.

    ```cpp
    // Serveur envoie :
    SpawnEntityMessage msg;
    msg.entity_type = 1; // 1 = Enemy
    msg.pos_x = ...;
    msg.pos_y = ...;
    ```

## 4. Rôle Côté Client (Rendu)

Le client utilise ce même fichier pour "habiller" l'entité dont il reçoit l'ordre d'apparition.

*   **Fichier concerné** : `client/src/GameplayState.cpp`
*   **Utilisation** :
    1.  Le client reçoit le message `SPAWN_ENTITY` avec `type: 1`.
    2.  Il regarde dans `rtype.json` à quoi correspond le type `enemy`.
    3.  Il trouve le composant `sprite`.
    4.  Il charge la texture associée (`assets/sprites/r-typesheet5.gif`) et configure l'animation (`animated: true`).

    ```cpp
    // Client reçoit type 1 -> Charge config "enemy" -> Applique Sprite
    registry.emplace<Sprite>(entity, enemySpriteConfig);
    ```

## 5. Avantages

1.  **Modificabilité** : On peut changer la vitesse des ennemis, leurs points de vie ou leurs sprites sans recompiler le jeu.
2.  **Bande Passante Réduite** : Le serveur n'a pas besoin d'envoyer les noms de fichiers de textures ou les coordonnées de sprites sur le réseau. Un simple entier (`type`) suffit.
3.  **Cohérence** : Le serveur et le client partagent la même source de vérité. Si on change la taille de la hitbox dans le JSON, le serveur la calcule correctement et le client peut (si implémenté) afficher un debug box de la bonne taille.
