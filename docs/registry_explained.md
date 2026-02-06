# Le Registry EnTT - Explication Complète

## 🎯 Qu'est-ce qu'un Registry ?

Le **Registry** (ou "Registre" en français) est le **cœur de l'architecture ECS**. C'est une structure de données centrale qui :

1. **Stocke toutes les entités** de votre jeu
2. **Gère les composants** attachés à chaque entité
3. **Fournit des méthodes** pour créer, modifier et supprimer des entités et composants
4. **Optimise l'accès** aux données pour de meilleures performances

### Analogie Simple

Imaginez le Registry comme une **base de données** ou un **tableau Excel géant** :

```
Registry = Tableau Excel
├── Colonne "Entities" → Liste de tous les objets du jeu
├── Colonne "Position" → Coordonnées de chaque objet
├── Colonne "Velocity" → Vitesse de chaque objet
├── Colonne "Health" → Points de vie de chaque objet
└── ...
```

Chaque **ligne** est une **entité**, et chaque **colonne** est un **type de composant**.

## 📦 Le Registry EnTT Spécifiquement

EnTT fournit une classe `entt::registry` qui est une **implémentation ultra-performante** de ce concept.

### Caractéristiques Principales

1. **Type-safe** : Vérification des types à la compilation
2. **SoA (Structure of Arrays)** : Stockage optimisé pour le cache CPU
3. **Header-only** : Pas de compilation séparée nécessaire
4. **Performant** : Optimisé pour des milliers d'entités

## 🔧 Utilisation de Base

### 1. Création d'un Registry

```cpp
#include <entt/entt.hpp>

entt::registry registry;  // Création d'un registry vide
```

### 2. Création d'une Entité

Une **entité** est simplement un **identifiant unique** (généralement un entier).

```cpp
// Créer une nouvelle entité
entt::entity player = registry.create();
// player est maintenant un identifiant unique (ex: 42)
```

### 3. Ajouter des Composants

Les **composants** sont des structures de données attachées aux entités.

```cpp
// Définir un composant
struct Position {
    float x = 0.0f;
    float y = 0.0f;
};

// Ajouter le composant Position à l'entité player
registry.emplace<Position>(player, 100.0f, 200.0f);
// Maintenant player a une Position à (100, 200)
```

### 4. Accéder aux Composants

```cpp
// Récupérer une référence au composant
auto& pos = registry.get<Position>(player);
pos.x = 150.0f;  // Modifier la position

// Vérifier si une entité a un composant
if (registry.all_of<Position>(player)) {
    // L'entité a bien un composant Position
}

// Récupérer plusieurs composants à la fois
auto& pos = registry.get<Position>(player);
auto& vel = registry.get<Velocity>(player);
```

### 5. Supprimer des Composants ou des Entités

```cpp
// Supprimer un composant spécifique
registry.remove<Position>(player);

// Supprimer complètement une entité (et tous ses composants)
registry.destroy(player);
```

## 🎮 Exemple Complet : Créer un Joueur

```cpp
#include <entt/entt.hpp>

// Définir les composants
struct Position {
    float x, y;
};

struct Velocity {
    float vx, vy;
};

struct Health {
    int currentHp;
    int maxHp;
};

// Créer le registry
entt::registry registry;

// Créer une entité joueur
entt::entity player = registry.create();

// Ajouter tous les composants nécessaires
registry.emplace<Position>(player, 100.0f, 300.0f);  // Position initiale
registry.emplace<Velocity>(player, 0.0f, 0.0f);      // Vitesse initiale
registry.emplace<Health>(player, 100, 100);          // 100 HP max

// Maintenant player existe avec Position, Velocity et Health !
```

## 🔍 Parcourir les Entités : Views et Groups

Le Registry permet de **parcourir efficacement** les entités ayant certains composants.

### View Simple

Une **view** permet d'itérer sur toutes les entités ayant un ou plusieurs composants spécifiques.

```cpp
// Parcourir toutes les entités avec Position ET Velocity
auto view = registry.view<Position, Velocity>();

for (auto entity : view) {
    // entity est une entité qui a Position ET Velocity
    auto& pos = view.get<Position>(entity);
    auto& vel = view.get<Velocity>(entity);
    
    // Mettre à jour la position selon la vélocité
    pos.x += vel.vx * deltaTime;
    pos.y += vel.vy * deltaTime;
}
```

### View avec Exclusion

```cpp
// Parcourir les entités avec Position MAIS SANS Velocity
auto view = registry.view<Position>(entt::exclude<Velocity>());

for (auto entity : view) {
    // Entités statiques (pas de mouvement)
}
```

### Group (Plus Performant)

Un **group** est optimisé pour des combinaisons de composants fréquemment utilisées.

```cpp
// Group optimisé pour Position + Velocity + Sprite
auto group = registry.group<Position, Velocity, Sprite>();

for (auto entity : group) {
    auto& [pos, vel, sprite] = group.get<Position, Velocity, Sprite>(entity);
    // Utiliser pos, vel, sprite
}
```

## 🏗️ Architecture Optimale : SoA (Structure of Arrays)

### Problème Traditionnel (AoS - Array of Structures)

```cpp
// ❌ MAUVAIS : Chaque entité stocke tous ses composants ensemble
struct Entity {
    Position pos;
    Velocity vel;
    Health health;
};

Entity entities[1000];
// Problème : Pour accéder à toutes les positions, on doit charger
// aussi les Velocity et Health → Cache miss fréquent
```

### Solution EnTT (SoA - Structure of Arrays)

```cpp
// ✅ BON : EnTT stocke chaque type de composant dans un tableau séparé
// Position[0], Position[1], Position[2], ... (tous ensemble)
// Velocity[0], Velocity[1], Velocity[2], ... (tous ensemble)
// Health[0], Health[1], Health[2], ... (tous ensemble)

// Avantage : Quand on itère sur les Position, on charge uniquement
// les Position en mémoire → Cache hit optimal !
```

**Résultat** : Meilleures performances, surtout avec beaucoup d'entités !

## 📊 Comparaison Visuelle

### Approche Traditionnelle (AoS)
```
Mémoire:
[Entity1: pos, vel, health] [Entity2: pos, vel, health] [Entity3: pos, vel, health]
     ↑ Cache miss : on charge tout même si on veut juste pos
```

### Approche EnTT (SoA)
```
Mémoire:
[Position1] [Position2] [Position3] ... (tous les Position ensemble)
[Velocity1] [Velocity2] [Velocity3] ... (tous les Velocity ensemble)
     ↑ Cache hit : on charge uniquement ce qu'on utilise
```

## 🎯 Exemple Pratique : MovementSystem

Voici comment utiliser le Registry dans un système réel :

```cpp
class MovementSystem {
public:
    void update(entt::registry& registry, float deltaTime) {
        // Parcourir toutes les entités avec Position ET Velocity
        auto view = registry.view<Position, Velocity>();
        
        for (auto entity : view) {
            // Récupérer les composants
            auto& pos = view.get<Position>(entity);
            auto& vel = view.get<Velocity>(entity);
            
            // Appliquer le mouvement
            pos.x += vel.vx * deltaTime;
            pos.y += vel.vy * deltaTime;
            
            // Optionnel : Limites de l'écran
            if (pos.x < 0) pos.x = 0;
            if (pos.x > 1920) pos.x = 1920;
        }
    }
};
```

## 🔄 Cycle de Vie d'une Entité

```cpp
entt::registry registry;

// 1. Création
entt::entity enemy = registry.create();

// 2. Ajout de composants
registry.emplace<Position>(enemy, 800.0f, 200.0f);
registry.emplace<Velocity>(enemy, -100.0f, 0.0f);
registry.emplace<Health>(enemy, 50, 50);

// 3. Utilisation dans les systèmes
// (Les systèmes parcourent le registry automatiquement)

// 4. Modification
auto& health = registry.get<Health>(enemy);
health.currentHp -= 10;  // Prendre des dégâts

// 5. Vérification
if (health.currentHp <= 0) {
    // 6. Destruction
    registry.destroy(enemy);  // Supprime l'entité et tous ses composants
}
```

## 🎨 Pattern Recommandé : Wrapper Registry

Pour votre projet R-Type, il est recommandé de créer un **wrapper** autour du Registry EnTT pour :

1. **Simplifier l'API** : Méthodes plus intuitives
2. **Ajouter des fonctionnalités** : Factory methods, logging, etc.
3. **Abstraction** : Faciliter les changements futurs

```cpp
// engine/include/engine/Registry.hpp
#pragma once

#include <entt/entt.hpp>
#include "Entity.hpp"

namespace engine {

class Registry {
public:
    // Créer une entité
    Entity createEntity() {
        return m_registry.create();
    }
    
    // Supprimer une entité
    void destroyEntity(Entity entity) {
        m_registry.destroy(entity);
    }
    
    // Vérifier si une entité existe
    bool isValid(Entity entity) const {
        return m_registry.valid(entity);
    }
    
    // Accès direct au registry EnTT (pour les systèmes)
    entt::registry& get() { return m_registry; }
    const entt::registry& get() const { return m_registry; }
    
    // Factory methods
    Entity createPlayer(float x, float y);
    Entity createEnemy(float x, float y);
    Entity createBullet(float x, float y, float vx, float vy);

private:
    entt::registry m_registry;
};

} // namespace engine
```

## 🚀 Avantages du Registry EnTT

### 1. Performance
- **SoA** : Meilleur cache locality
- **Views optimisées** : Itération efficace
- **Pas d'allocations** : Réutilisation des IDs d'entités

### 2. Flexibilité
- **Composition dynamique** : Ajouter/retirer des composants à la volée
- **Pas d'héritage** : Pas besoin de classes de base complexes
- **Type-safe** : Erreurs détectées à la compilation

### 3. Simplicité
- **API intuitive** : `create()`, `emplace()`, `get()`, `destroy()`
- **Header-only** : Pas de compilation séparée
- **Documentation complète** : Beaucoup d'exemples

## 📝 Résumé

Le **Registry EnTT** est :

- ✅ Le **conteneur central** de toutes vos entités et composants
- ✅ **Ultra-performant** grâce au stockage SoA
- ✅ **Type-safe** avec vérification à la compilation
- ✅ **Facile à utiliser** avec une API simple et intuitive
- ✅ **Flexible** pour composer des entités dynamiquement

**En une phrase** : Le Registry est votre "base de données" de jeu qui stocke toutes les entités et leurs composants de manière optimale ! 🎮

## 🔗 Ressources

- [Documentation officielle EnTT](https://github.com/skypjack/entt)
- [EnTT Wiki](https://github.com/skypjack/entt/wiki)
- Voir aussi : `docs/ecs_architecture.md` pour l'architecture complète


