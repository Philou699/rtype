# Mesures de Performance Réseau - R-Type

Ce document décrit les techniques de gestion de la latence réseau implémentées dans R-Type et comment mesurer les performances.

---

## Techniques Implémentées

### 1. Client-Side Prediction avec Server Reconciliation

**Objectif** : Réduire la latence perçue par le joueur en appliquant immédiatement les inputs localement.

**Implémentation** :
- Les inputs sont appliqués localement avant l'envoi au serveur
- Historique des 60 derniers inputs stocké pour réconciliation
- Le serveur reste l'autorité absolue et corrige les prédictions si nécessaire

**Code** : `client/src/GameplayState.cpp` lignes 357-397

**Mesures** :
- **Réactivité** : < 16ms (1 frame à 60 FPS) pour les inputs locaux
- **Réconciliation** : Seuil de 50 pixels pour éviter les corrections visibles

---

### 2. Interpolation Temporelle

**Objectif** : Lisser les mouvements des entités distantes pour éviter les saccades.

**Implémentation** :
- Stockage des positions précédentes et suivantes pour chaque entité
- Interpolation linéaire avec délai de 100ms pour compenser le jitter réseau
- Appliqué à tous les joueurs distants, ennemis et bullets

**Code** : `client/src/GameplayState.cpp` méthode `interpolateEntities()`

**Paramètres** :
- **Délai d'interpolation** : 100ms (INTERPOLATION_DELAY)
- **Durée d'interpolation** : 50ms pour atteindre la position cible
- **Nettoyage** : Données conservées jusqu'à 1 seconde après interpolation complète

**Mesures** :
- **Fluidité** : Mouvements sans saccades même avec latence variable
- **Latence ajoutée** : ~100ms pour le lissage (acceptable pour les entités non-locales)

---

### 3. Low Frequency Server Updates

**Objectif** : Réduire la bande passante en envoyant moins de mises à jour.

**Implémentation** :
- Synchronisation toutes les 3 ticks (20 FPS au lieu de 60 FPS)
- Les clients interpolent entre les mises à jour

**Code** : `server/src/main.cpp` ligne 1139

**Mesures** :
- **Réduction de bande passante** : ~66% (de 60 à 20 mises à jour/seconde)
- **Impact visuel** : Minimal grâce à l'interpolation côté client

---

### 4. Lag Compensation

**Objectif** : Compenser la latence lors des tirs pour améliorer la précision.

**Implémentation** :
- Historique des positions des joueurs (500ms max)
- Calcul de la position passée du joueur au moment du tir
- Création de la bullet à la position compensée

**Code** : `server/src/main.cpp` fonction `getPlayerPositionAtTime()`

**Paramètres** :
- **Durée de l'historique** : 500ms (MAX_HISTORY_DURATION)
- **Intervalle des snapshots** : ~16ms (60 FPS)
- **Latence estimée** : 50ms par défaut (peut être amélioré avec mesure RTT réelle)

**Mesures** :
- **Précision améliorée** : Les tirs sont plus précis même avec latence
- **Mémoire** : ~30 bytes par snapshot × nombre de joueurs × 30 snapshots = ~900 bytes/joueur

---

## Mesures de Performance

### Bande Passante

**Côté Serveur** :
- Statistiques disponibles via `UdpServer::getStats()`
- Affichage toutes les 5 secondes dans les logs
- Mesures : bytes/s et paquets/s envoyés/reçus

**Exemple de sortie** :
```
[Network] Sent: 1234.5 bytes/s, 20.3 pkt/s | Received: 567.8 bytes/s, 15.2 pkt/s
```

**Calcul** :
- **Taille moyenne d'un paquet UPDATE_ENTITY** : ~28 bytes (header 12 + payload 16)
- **Avec 4 joueurs à 20 FPS** : 4 × 20 × 28 = 2240 bytes/s
- **Avec 10 ennemis à 20 FPS** : 10 × 20 × 28 = 5600 bytes/s
- **Total estimé** : ~8-10 KB/s pour une partie typique

---

### Latence (RTT)

**Côté Client** :
- Mesure du Round Trip Time via les messages HEARTBEAT
- Affichage avec F3 (touche de debug)
- Code : `client/src/NetworkManager.cpp` lignes 264-282

**Mesures typiques** :
- **Localhost** : 1-5ms
- **LAN** : 5-20ms
- **Internet** : 20-100ms (selon la distance)
- **WiFi** : +10-30ms par rapport à Ethernet

**Impact sur le gameplay** :
- **< 50ms** : Excellent, gameplay fluide
- **50-100ms** : Bon, légère latence perceptible
- **100-200ms** : Acceptable, latence notable mais jouable
- **> 200ms** : Problématique, gameplay dégradé

---

### Responsiveness (Réactivité)

**Mesure** : Temps entre l'appui sur une touche et la réaction visuelle

**Avec Client-Side Prediction** :
- **Réactivité locale** : < 16ms (1 frame)
- **Réactivité réseau** : Latence RTT + temps de traitement serveur

**Sans Client-Side Prediction** :
- **Réactivité totale** : RTT × 2 (aller-retour) = 40-200ms

**Amélioration** : Réduction de 40-200ms à < 16ms pour les inputs locaux

---

## Tests de Performance

### Test 1 : Mesure de Bande Passante

**Procédure** :
1. Lancer le serveur
2. Connecter 4 clients
3. Observer les logs toutes les 5 secondes
4. Calculer la bande passante totale

**Résultats attendus** :
- **4 joueurs** : ~2-3 KB/s envoyé, ~1-2 KB/s reçu
- **4 joueurs + 10 ennemis** : ~8-10 KB/s envoyé, ~2-3 KB/s reçu

---

### Test 2 : Responsiveness avec Latence Artificielle

**Procédure** :
1. Utiliser `tc` (Linux) ou `netem` pour ajouter de la latence :
   ```bash
   # Ajouter 50ms de latence
   sudo tc qdisc add dev lo root netem delay 50ms

   # Ajouter 100ms de latence
   sudo tc qdisc add dev lo root netem delay 100ms

   # Retirer la latence
   sudo tc qdisc del dev lo root
   ```
2. Tester le gameplay avec différentes latences
3. Observer la réactivité des inputs

**Résultats attendus** :
- **50ms** : Gameplay fluide, réconciliation rare
- **100ms** : Gameplay acceptable, réconciliations occasionnelles
- **200ms** : Gameplay dégradé, réconciliations fréquentes

---

### Test 3 : Interpolation Temporelle

**Procédure** :
1. Connecter 2 clients
2. Observer le mouvement du joueur distant
3. Comparer avec/sans interpolation

**Résultats attendus** :
- **Avec interpolation** : Mouvement fluide, pas de saccades
- **Sans interpolation** : Mouvement saccadé, positions qui "téléportent"

---

### Test 4 : Lag Compensation

**Procédure** :
1. Ajouter 100ms de latence artificielle
2. Tirer sur un ennemi en mouvement
3. Observer la précision des tirs

**Résultats attendus** :
- **Avec lag compensation** : Tirs précis même avec latence
- **Sans lag compensation** : Tirs en retard, nécessité de viser devant l'ennemi

---

## Optimisations Futures

### 1. Mesure RTT Réelle

**Amélioration** : Utiliser les messages HEARTBEAT pour mesurer le RTT réel de chaque client et l'utiliser pour la lag compensation.

**Bénéfice** : Lag compensation plus précise, adaptée à chaque client.

---

### 2. Delta Compression

**Amélioration** : Envoyer seulement les changements de position au lieu de la position absolue.

**Bénéfice** : Réduction de ~50% de la bande passante.

---

### 3. Priorisation des Paquets

**Amélioration** : Envoyer les inputs avant les mises à jour d'entités.

**Bénéfice** : Réduction de la latence perçue pour les inputs critiques.

---

### 4. Adaptive Update Rate

**Amélioration** : Ajuster la fréquence de synchronisation selon la latence et le nombre d'entités.

**Bénéfice** : Optimisation automatique de la bande passante.

---

## Conclusion

Les techniques implémentées permettent :
- **Réactivité** : < 16ms pour les inputs locaux (client-side prediction)
- **Fluidité** : Mouvements sans saccades (interpolation temporelle)
- **Efficacité** : ~66% de réduction de bande passante (low frequency updates)
- **Précision** : Tirs précis même avec latence (lag compensation)

Pour plus de détails, voir :
- [network_architecture.md](./network_architecture.md) - Architecture réseau
- [network_protocol.md](./network_protocol.md) - Protocole de communication

