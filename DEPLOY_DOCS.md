# Guide de Déploiement de la Documentation

Ce guide explique comment déployer la documentation sur GitHub Pages.

## Prérequis

1. Un dépôt GitHub pour le projet
2. Les permissions nécessaires pour activer GitHub Pages
3. Python 3.8+ installé

## Configuration Initiale

### 1. Mettre à jour les URLs dans mkdocs.yml

Éditez le fichier `mkdocs.yml` et remplacez :

```yaml
site_url: https://YOUR_USERNAME.github.io/G-CPP-500-LYN-5-2-rtype-1
repo_url: https://github.com/YOUR_USERNAME/G-CPP-500-LYN-5-2-rtype-1
repo_name: G-CPP-500-LYN-5-2-rtype-1
```

Par vos vraies valeurs :

```yaml
site_url: https://votre-username.github.io/G-CPP-500-LYN-5-2-rtype-1
repo_url: https://github.com/votre-username/G-CPP-500-LYN-5-2-rtype-1
repo_name: G-CPP-500-LYN-5-2-rtype-1
```

### 2. Activer GitHub Pages

1. Allez dans les paramètres de votre dépôt GitHub
2. Naviguez vers "Pages" dans le menu de gauche
3. Sous "Source", sélectionnez "GitHub Actions"
4. Sauvegardez

### 3. Installer les Dépendances (Optionnel - pour test local)

```bash
pip install -r requirements.txt
```

Ou directement :

```bash
pip install mkdocs-material mkdocs-git-revision-date-localized-plugin
```

## Déploiement Automatique

Le workflow GitHub Actions (`.github/workflows/docs.yml`) déploie automatiquement la documentation quand :

- Des changements sont poussés sur la branche `main` ou `master`
- Les fichiers dans `docs/` ou `mkdocs.yml` sont modifiés
- Le workflow est déclenché manuellement

### Première Déploiement

1. Commitez et poussez vos changements :
   ```bash
   git add .
   git commit -m "docs: Add documentation structure"
   git push origin main
   ```

2. Le workflow GitHub Actions se déclenchera automatiquement

3. Attendez quelques minutes pour que le déploiement se termine

4. Vérifiez le statut dans l'onglet "Actions" de votre dépôt GitHub

5. Une fois terminé, votre documentation sera disponible à :
   `https://votre-username.github.io/G-CPP-500-LYN-5-2-rtype-1`

## Déploiement Manuel

Si vous préférez déployer manuellement :

```bash
# Installer MkDocs
pip install mkdocs-material mkdocs-git-revision-date-localized-plugin

# Construire la documentation
mkdocs build

# Déployer sur GitHub Pages
mkdocs gh-deploy
```

## Test Local

Pour tester la documentation localement avant de déployer :

```bash
# Installer les dépendances
pip install -r requirements.txt

# Lancer le serveur local
mkdocs serve
```

Puis ouvrez http://127.0.0.1:8000 dans votre navigateur.

## Structure de la Documentation

La documentation est organisée comme suit :

```
docs/
├── index.md                    # Page d'accueil
├── getting-started/            # Guides de démarrage
│   ├── overview.md
│   ├── installation.md
│   └── quick-start.md
├── architecture/               # Documentation d'architecture
│   ├── ecs.md
│   ├── network.md
│   └── systems.md
├── network/                    # Protocole réseau
│   ├── protocol.md
│   ├── messages.md
│   └── implementation.md
├── development/                # Guides de développement
│   ├── contributing.md
│   ├── build.md
│   └── technical-stack.md
└── game-systems/              # Systèmes de jeu
    ├── modular.md
    ├── data-driven.md
    └── registry.md
```

## Mise à Jour de la Documentation

Pour mettre à jour la documentation :

1. Éditez les fichiers Markdown dans `docs/`
2. Testez localement avec `mkdocs serve`
3. Commitez et poussez vos changements
4. GitHub Actions déploiera automatiquement

## Résolution de Problèmes

### Le workflow ne se déclenche pas

- Vérifiez que GitHub Pages est activé avec "GitHub Actions" comme source
- Vérifiez que les fichiers modifiés sont dans `docs/` ou `mkdocs.yml`
- Vérifiez les logs dans l'onglet "Actions"

### La documentation ne s'affiche pas

- Attendez quelques minutes après le déploiement
- Vérifiez l'URL dans les paramètres GitHub Pages
- Vérifiez que le workflow s'est terminé avec succès

### Erreurs de build

- Vérifiez la syntaxe YAML dans `mkdocs.yml`
- Vérifiez que tous les fichiers référencés dans `nav` existent
- Consultez les logs du workflow pour plus de détails

## Support

Pour toute question ou problème :

1. Consultez la [documentation MkDocs](https://www.mkdocs.org/)
2. Consultez la [documentation Material for MkDocs](https://squidfunk.github.io/mkdocs-material/)
3. Ouvrez une issue sur GitHub

