# Contributing Guide

Thank you for your interest in contributing to the R-Type project! This document provides guidelines and instructions for contributing.

## Table of Contents

- [Code of Conduct](#code-of-conduct)
- [Getting Started](#getting-started)
- [Development Setup](#development-setup)
- [Project Structure](#project-structure)
- [Coding Standards](#coding-standards)
- [Development Workflow](#development-workflow)
- [Testing](#testing)
- [Submitting Changes](#submitting-changes)
- [Code Review Process](#code-review-process)
- [Documentation](#documentation)

## Code of Conduct

- Be respectful and inclusive
- Welcome newcomers and help them learn
- Focus on constructive feedback
- Respect different viewpoints and experiences

## Getting Started

### Prerequisites

Before contributing, ensure you have:

- **C++20 compatible compiler** (GCC 11+, Clang 14+, or MSVC 2022+)
- **CMake** 3.20 or later
- **Conan** 2.x (dependency manager)
- **Git** for version control
- **Python** 3.8+ (required for Conan)

### Quick Setup

**Linux/macOS:**
```bash
git clone <repository-url>
cd G-CPP-500-LYN-5-2-rtype-1
./setup.sh
```

**Windows:**
```cmd
git clone <repository-url>
cd G-CPP-500-LYN-5-2-rtype-1
setup.bat
```

## Development Setup

### 1. Fork and Clone

1. Fork the repository on GitHub
2. Clone your fork:
   ```bash
   git clone https://github.com/YOUR_USERNAME/G-CPP-500-LYN-5-2-rtype-1.git
   cd G-CPP-500-LYN-5-2-rtype-1
   ```

### 2. Add Upstream Remote

```bash
git remote add upstream https://github.com/ORIGINAL_OWNER/G-CPP-500-LYN-5-2-rtype-1.git
```

### 3. Create a Development Branch

```bash
git checkout -b feature/your-feature-name
# or
git checkout -b fix/your-bug-fix
```

## Coding Standards

### C++ Style Guide

We follow modern C++20 best practices:

#### Naming Conventions

- **Classes**: `PascalCase` (e.g., `MovementSystem`, `GameWorld`)
- **Functions/Methods**: `camelCase` (e.g., `update()`, `createEntity()`)
- **Variables**: `camelCase` or `snake_case` for private members with `_` prefix (e.g., `_registry`, `deltaTime`)
- **Constants**: `UPPER_SNAKE_CASE` (e.g., `MAX_ENTITIES`, `DEFAULT_SPEED`)
- **Namespaces**: `lowercase` (e.g., `engine::components`)

#### Code Formatting

- Use **4 spaces** for indentation (no tabs)
- Maximum line length: **100 characters**
- Use `const` and `constexpr` wherever possible
- Prefer `auto` when the type is obvious
- Use `nullptr` instead of `NULL` or `0`

## Development Workflow

### 1. Create a Feature Branch

```bash
git checkout -b feature/your-feature-name
```

Branch naming conventions:
- `feature/` - New features
- `fix/` - Bug fixes
- `refactor/` - Code refactoring
- `docs/` - Documentation updates
- `test/` - Test additions/updates

### 2. Make Your Changes

- Write clean, readable code
- Follow the coding standards
- Add comments for complex logic
- Update documentation if needed

### 3. Commit Your Changes

```bash
git add .
git commit -m "feat: Add new collision detection system"
```

Commit message format (Conventional Commits):
- `feat:` - New feature
- `fix:` - Bug fix
- `refactor:` - Code refactoring
- `docs:` - Documentation changes
- `test:` - Test additions/changes
- `style:` - Code style changes (formatting)
- `chore:` - Build process, dependencies, etc.

### 4. Test Your Changes

```bash
# Build
cmake --build build --config Release

# Run tests
cd build && ctest

# Test manually
./build/bin/server
./build/bin/client
```

## Submitting Changes

### 1. Push to Your Fork

```bash
git push origin feature/your-feature-name
```

### 2. Create a Pull Request

1. Go to the original repository on GitHub
2. Click "New Pull Request"
3. Select your fork and branch
4. Fill out the PR template

**PR Description Template:**
```markdown
## Description
Brief description of changes

## Type of Change
- [ ] Bug fix
- [ ] New feature
- [ ] Breaking change
- [ ] Documentation update

## Testing
- [ ] Tests pass locally
- [ ] Manual testing completed
- [ ] No new warnings

## Checklist
- [ ] Code follows style guidelines
- [ ] Self-review completed
- [ ] Comments added for complex code
- [ ] Documentation updated
- [ ] No new warnings generated
```

## Code Review Process

### For Contributors

- Be open to feedback
- Respond to all comments
- Make requested changes promptly
- Ask questions if something is unclear

### For Reviewers

- Be constructive and respectful
- Explain the "why" behind suggestions
- Approve when satisfied
- Request changes when needed

## Documentation

### When to Update Documentation

- Adding new components or systems
- Changing architecture
- Adding new features
- Fixing bugs that affect behavior

### Documentation Standards

- Use clear, concise language
- Include code examples
- Keep diagrams up to date
- Update related documentation when making changes

## Resources

### Documentation

- [ECS Architecture](../architecture/ecs.md)
- [Network Protocol](../network/protocol.md)
- [Build Guide](build.md)
- [Technical Stack](technical-stack.md)

### External Resources

- [EnTT Documentation](https://github.com/skypjack/entt)
- [SFML Documentation](https://www.sfml-dev.org/documentation/)
- [ASIO Documentation](https://think-async.com/Asio/)
- [CMake Documentation](https://cmake.org/documentation/)
- [Conan Documentation](https://docs.conan.io/)

## Thank You!

Thank you for contributing to R-Type! Your contributions help make this project better for everyone.

