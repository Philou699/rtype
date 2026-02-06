# Liste des Tâches - Première Partie du Projet R-Type

## 📦 Configuration & Build System

### CMake & Conan
- [ ] Créer `engine/CMakeLists.txt` avec configuration EnTT, spdlog
  - **Temps estimé :** 30 minutes
- [ ] Créer `client/CMakeLists.txt` avec dépendances SFML, engine
  - **Temps estimé :** 20 minutes
- [ ] Créer `server/CMakeLists.txt` avec dépendances ASIO, engine
  - **Temps estimé :** 20 minutes
- [ ] Tester la compilation complète du projet
  - **Temps estimé :** 15 minutes

**Total Configuration :** ~1h25

---

## 🎮 Engine - Structure de Base

### Infrastructure ECS
- [ ] Créer `engine/include/engine/Registry.hpp` (wrapper autour d'EnTT)
  - **Temps estimé :** 45 minutes
- [ ] Créer `engine/include/engine/Entity.hpp` (type alias pour les entités)
  - **Temps estimé :** 15 minutes
- [ ] Créer `engine/include/engine/System.hpp` (interface de base pour les systèmes)
  - **Temps estimé :** 30 minutes

**Total Infrastructure ECS :** ~1h30

---

## 🧩 Engine - Composants (Components)

### Composants de Base
- [ ] Créer `engine/include/engine/components/Position.hpp` (x, y)
  - **Temps estimé :** 15 minutes
- [ ] Créer `engine/include/engine/components/Velocity.hpp` (vx, vy)
  - **Temps estimé :** 15 minutes
- [ ] Créer `engine/include/engine/components/Sprite.hpp` (chemin texture, rectangle source)
  - **Temps estimé :** 30 minutes
- [ ] Créer `engine/include/engine/components/Health.hpp` (hp, maxHp)
  - **Temps estimé :** 15 minutes
- [ ] Créer `engine/include/engine/components/Collider.hpp` (width, height, type)
  - **Temps estimé :** 30 minutes

### Composants Spécifiques au Jeu
- [ ] Créer `engine/include/engine/components/Player.hpp` (tag component)
  - **Temps estimé :** 10 minutes
- [ ] Créer `engine/include/engine/components/Enemy.hpp` (tag component, type)
  - **Temps estimé :** 15 minutes
- [ ] Créer `engine/include/engine/components/Bullet.hpp` (tag component, damage)
  - **Temps estimé :** 15 minutes

**Total Composants :** ~2h15

---

## ⚙️ Engine - Systèmes (Systems)

### Systèmes de Base
- [ ] Créer `engine/include/engine/systems/MovementSystem.hpp` (met à jour Position selon Velocity)
  - **Temps estimé :** 1h
- [ ] Créer `engine/include/engine/systems/CollisionSystem.hpp` (détection AABB basique)
  - **Temps estimé :** 2h
- [ ] Créer `engine/include/engine/systems/HealthSystem.hpp` (gestion HP, mort des entités)
  - **Temps estimé :** 1h

### Systèmes de Rendu (pour le client)
- [ ] Créer `engine/include/engine/systems/RenderSystem.hpp` (interface abstraite)
  - **Temps estimé :** 30 minutes

**Total Systèmes :** ~4h30

---

## 🎨 Client - Rendu & Affichage

### Infrastructure SFML
- [ ] Créer `client/include/client/Renderer.hpp` (wrapper SFML, implémente RenderSystem)
  - **Temps estimé :** 2h
- [ ] Créer `client/include/client/WindowManager.hpp` (gestion fenêtre SFML)
  - **Temps estimé :** 1h
- [ ] Créer `client/include/client/TextureManager.hpp` (chargement/cache des textures)
  - **Temps estimé :** 1h30

### Intégration Engine
- [ ] Intégrer le Registry dans `client/src/main.cpp`
  - **Temps estimé :** 30 minutes
- [ ] Créer une boucle de jeu avec update/render
  - **Temps estimé :** 1h
- [ ] Afficher une entité test (sprite statique)
  - **Temps estimé :** 1h

**Total Client :** ~7h

---

## 🌐 Server - Logique de Jeu

### Infrastructure Serveur
- [ ] Créer `server/include/server/GameServer.hpp` (classe principale serveur)
  - **Temps estimé :** 1h30
- [ ] Créer `server/include/server/GameLoop.hpp` (boucle de jeu serveur)
  - **Temps estimé :** 1h
- [ ] Intégrer le Registry dans `server/src/main.cpp`
  - **Temps estimé :** 30 minutes
- [ ] Créer une entité test côté serveur
  - **Temps estimé :** 30 minutes

**Total Server :** ~3h30

---

## 🧪 Tests & Validation

### Tests de Base
- [ ] Tester la création d'entités avec composants
  - **Temps estimé :** 30 minutes
- [ ] Tester le MovementSystem avec une entité
  - **Temps estimé :** 30 minutes
- [ ] Tester l'affichage d'une entité côté client
  - **Temps estimé :** 30 minutes
- [ ] Vérifier que le serveur peut créer et mettre à jour des entités
  - **Temps estimé :** 30 minutes

**Total Tests :** ~2h

---

## 📝 Documentation

### Documentation Code
- [ ] Documenter les composants principaux (Doxygen/Javadoc style)
  - **Temps estimé :** 1h
- [ ] Créer un README pour l'engine expliquant l'architecture ECS
  - **Temps estimé :** 45 minutes
- [ ] Documenter comment compiler et lancer client/server
  - **Temps estimé :** 30 minutes

**Total Documentation :** ~2h15

---

## 📊 Résumé par Catégorie

| Catégorie | Temps Estimé |
|-----------|--------------|
| 🔧 Configuration & Build | ~1h25 |
| 🎮 Engine - Infrastructure | ~1h30 |
| 🧩 Engine - Composants | ~2h15 |
| ⚙️ Engine - Systèmes | ~4h30 |
| 🎨 Client | ~7h |
| 🌐 Server | ~3h30 |
| 🧪 Tests | ~2h |
| 📝 Documentation | ~2h15 |
| **TOTAL** | **~24h25** |

---

## 🎯 Priorités (Ordre suggéré)

1. **Phase 1 - Configuration** (1h25)
   - CMakeLists pour tous les modules
   - Vérifier que tout compile

2. **Phase 2 - Engine Core** (4h)
   - Infrastructure ECS
   - Composants de base
   - MovementSystem

3. **Phase 3 - Client Basique** (4h30)
   - Renderer SFML
   - Affichage d'une entité test

4. **Phase 4 - Server Basique** (2h)
   - GameServer
   - Création d'entités

5. **Phase 5 - Systèmes Avancés** (3h30)
   - CollisionSystem
   - HealthSystem

6. **Phase 6 - Tests & Doc** (4h15)
   - Tests de validation
   - Documentation

---

## 💡 Notes

- Les temps sont estimés pour un développeur expérimenté en C++
- Ajouter 20-30% de buffer pour les imprévus
- Les tâches peuvent être faites en parallèle entre membres d'équipe
- Commencer par les tâches critiques (build, engine core) avant de passer aux détails

