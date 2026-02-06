# Documentation

This directory contains the developer documentation for R-Type.

## Viewing Documentation Locally

### Prerequisites

Install MkDocs and required plugins:

```bash
pip install mkdocs-material
pip install mkdocs-git-revision-date-localized-plugin
```

Or use the requirements file:

```bash
pip install -r requirements.txt
```

### Running Locally

```bash
mkdocs serve
```

Then open http://127.0.0.1:8000 in your browser.

### Building

```bash
mkdocs build
```

The built site will be in the `site/` directory.

## Documentation Structure

- `index.md` - Main documentation homepage
- `getting-started/` - Getting started guides
- `architecture/` - Architecture documentation
- `network/` - Network protocol documentation
- `development/` - Development guides
- `game-systems/` - Game system documentation

## Deploying to GitHub Pages

The documentation is automatically deployed to GitHub Pages when changes are pushed to the main branch.

### Manual Deployment

1. Build the documentation:
   ```bash
   mkdocs build
   ```

2. Deploy to GitHub Pages:
   ```bash
   mkdocs gh-deploy
   ```

### GitHub Actions

The `.github/workflows/docs.yml` workflow automatically builds and deploys the documentation when:
- Changes are pushed to `main` or `master` branch
- Changes affect files in `docs/` or `mkdocs.yml`
- The workflow is manually triggered

## Updating Documentation

1. Edit the relevant Markdown files in `docs/`
2. Test locally with `mkdocs serve`
3. Commit and push changes
4. GitHub Actions will automatically deploy

## Documentation Standards

- All documentation must be in English
- Use clear, concise language
- Include code examples where appropriate
- Keep diagrams up to date
- Update related documentation when making changes

