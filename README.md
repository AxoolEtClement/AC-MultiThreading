## Compilation

### Prérequis
- **Windows x64** (le projet et SFML sont configurés en 64 bits uniquement)
- **Visual Studio 2022** (avec le workload *Développement Desktop en C++*)
- **CMake 3.21+** (inclus avec Visual Studio)
- **Git** (utilisé par `FetchContent` pour récupérer SFML 3.0.0 lors de la première configuration)
- **Processeur compatible AVX2** (requis pour le build `Release`)

> **Note :** La première génération télécharge automatiquement **SFML 3.0.0** (en mode statique, sans les modules Audio et Network) : une connexion Internet est nécessaire la première fois. Aucune DLL n'est à copier à côté de l'exécutable.

### 1. Générer la solution Visual Studio
À la racine du projet, exécutez :
```bash
cmake --preset vs2022
cmake --build --preset release
```