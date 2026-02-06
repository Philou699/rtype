#!/bin/bash
set -e

echo "=== Configuration du projet R-Type ==="

# Vérifier que Conan est installé
if ! command -v conan &> /dev/null; then
    echo "❌ Conan n'est pas installé. Installez-le avec:"
    echo "   pip install conan"
    exit 1
fi

# Vérifier que CMake est installé
if ! command -v cmake &> /dev/null; then
    echo "❌ CMake n'est pas installé."
    exit 1
fi

# Installer les dépendances système X11 nécessaires pour SFML
echo "📦 Installation des dépendances système X11..."
if command -v dnf &> /dev/null; then
    sudo dnf install -y libfontenc-devel libXaw-devel libXcomposite-devel \
        libXcursor-devel libXdmcp-devel libXtst-devel libXinerama-devel \
        libxkbfile-devel libXrandr-devel libXres-devel libXScrnSaver-devel \
        xcb-util-wm-devel xcb-util-keysyms-devel xcb-util-renderutil-devel \
        libXdamage-devel libXv-devel xcb-util-devel libuuid-devel \
        xcb-util-cursor-devel 2>/dev/null || echo "⚠️  Certains paquets sont déjà installés"
elif command -v apt-get &> /dev/null; then
    sudo apt-get install -y libx11-dev libxrandr-dev libxcursor-dev \
        libxi-dev libudev-dev libgl1-mesa-dev 2>/dev/null || echo "⚠️  Certains paquets sont déjà installés"
fi

# Configurer le profil Conan
echo "📝 Configuration du profil Conan..."
conan profile detect --force
sed -i 's/compiler.cppstd=gnu17/compiler.cppstd=20/' ~/.conan2/profiles/default 2>/dev/null || true
sed -i 's/compiler.cppstd=17/compiler.cppstd=20/' ~/.conan2/profiles/default 2>/dev/null || true

# Installer les dépendances
echo "📦 Installation des dépendances Conan..."
conan install . --output-folder=build --build=missing

# Configurer CMake
echo "⚙️  Configuration de CMake..."
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=build/build/Release/generators/conan_toolchain.cmake

# Compiler
echo "🔨 Compilation du projet..."
cmake --build build --config Release -j$(nproc)

echo ""
echo "✅ Compilation terminée avec succès !"
echo ""
echo "Pour lancer le projet:"
echo "  Serveur: ./build/bin/server"
echo "  Client:  ./build/bin/client"
