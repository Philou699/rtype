REM --- SCRIPT DEBUG R-TYPE ---

REM 1. Verification rapide
g++ --version
cmake --version

REM 2. Installation Conan avec le profil local
REM On lui dit d'utiliser le fichier 'my_profile' qu'on vient de creer
echo Lancement de Conan...
conan install . --output-folder=build --build=missing -pr:h=./my_profile -pr:b=./my_profile

REM 3. CMake
echo Lancement de CMake...
cmake -G "MinGW Makefiles" -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=build\build\Release\generators\conan_toolchain.cmake

REM 4. Build
echo Compilation...
cmake --build build --config Release --parallel

echo FINI.
pause