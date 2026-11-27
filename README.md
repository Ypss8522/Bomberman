# Bomberman UNSA — Proyecto final de Tecnología de Objetos

Juego estilo Bomberman para **2 jugadores** en **C++17 + SFML 2.6**.
Los personajes son alumnos, el tablero usa los colores de la UNSA (guinda y dorado) y las bombas **se empujan**.

## Controles
| | Alumno 1 | Alumno 2 |
|---|---|---|
| Mover | W A S D | Flechas |
| Poner bomba | ESPACIO | ENTER |

`P` pausa · `ESC` vuelve al menú · gana el **mejor de 3** rondas.

**Empujar bombas:** camina hacia una bomba y saldrá deslizándose hasta chocar con un muro, bloque, otra bomba o un jugador.

**Power-ups** (salen al romper libros/bloques): Alcance +1, Velocidad +, Bomba extra y Escudo UNSA (6 s).

## Cómo compilar y ejecutar en VS Code
1. Instala en VS Code las extensiones **C/C++** y **CMake Tools**.
2. Necesitas un compilador C++17 y CMake:
   - **Windows:** Visual Studio Build Tools (MSVC) *o* MSYS2/MinGW-w64, más CMake y Git.
   - **Linux:** `sudo apt install build-essential cmake git libsfml-dev`
   - **macOS:** `xcode-select --install` y `brew install cmake sfml@2`
3. Abre esta carpeta en VS Code → `Ctrl+Shift+P` → **CMake: Configure** → elige tu compilador (kit).
4. `Ctrl+Shift+P` → **CMake: Build** y luego **CMake: Run Without Debugging** (o `F5` para depurar).

Si SFML no está instalada, CMake la **descarga y compila sola** (la primera vez necesita internet y git).

Por terminal:
```bash
cmake -S . -B build
cmake --build build
./build/bomberman_unsa        # en Windows: build\Debug\bomberman_unsa.exe o build\bomberman_unsa.exe
```

## Personalizar con la UNSA
- **Logo oficial:** guarda tu imagen como `assets/images/unsa_logo.png` (se usa en menú y HUD). Sin ese archivo se dibuja un escudo provisional por código.
- **Colores:** todo está en `src/core/Config.hpp` (`kGuinda`, `kDorado`, `kAlumno1`, `kAlumno2`…). Ajusta los valores a la paleta oficial.
- **Fuente:** el juego busca una fuente del sistema; si no hay, copia un `.ttf` en `assets/fonts/main.ttf`.
- **Reglas** (tamaño del mapa, tiempo de mecha, probabilidad de power-ups, velocidad…) también en `Config.hpp`.

## Estructura
```
src/
  main.cpp               punto de entrada, captura de excepciones
  app/Game.*             bucle principal + cambio de estados
  states/                MenuState, PlayState, MatchOverState
  game/                  modelo: World, Map, Entity, Player, Bomb, Flame, PowerUp,
                         Command, InputHandler, Observers (Scoreboard, MessageFeed)
  core/                  Config, Point, EventBus, Logger, Random, Exceptions, ResourceManager
  ui/Ui.*                texto y logo
assets/                  logo y fuentes opcionales
```

## Conocimientos del curso aplicados (útil para tu informe)
| Concepto | Dónde |
|---|---|
| **Herencia y polimorfismo** | `Entity` (abstracta) → `Player`, `Bomb`, `Flame`, `PowerUp`; `State` → `MenuState`, `PlayState`, `MatchOverState` |
| **Patrón State** | `states/` + `Game::changeState` |
| **Patrón Observer** | `EventBus`; `Scoreboard` y `MessageFeed` se suscriben a eventos |
| **Patrón Command** | `Command`, `MoveCommand`, `PlaceBombCommand`, `InputHandler` (teclas reasignables) |
| **Patrón Strategy** | `PowerUpEffect` y sus subclases (cada power-up es una estrategia) |
| **Patrón Factory** | `PowerUpFactory::create / randomType` |
| **Patrón Singleton** | `Logger`, `Random` |
| **Excepciones** | jerarquía `GameException` → `ResourceException`, `MapException`, `InvalidActionException`; `try/catch` en `main`, `ResourceManager` y `PlaceBombCommand` |
| **RAII y smart pointers** | `std::unique_ptr` en todas las entidades; `EventBus::Subscription` se da de baja sola |
| **Plantillas** | `Game::changeState<S>(...)`, `removeExpired<Vec>`, `Overloaded<Ts...>` |
| **C++ moderno** | `std::variant` + `std::visit` (eventos), `std::optional`, lambdas, structured bindings, `if` con inicializador, `constexpr`, `enum class` |
| **Sobrecarga de operadores** | `Point` (`==`, `!=`, `+`, `*`) |
| **STL** | `vector`, `map`, `algorithm` (`remove_if`, `count_if`, `any_of`) |

## Ideas para seguir ampliando (con tu agente)
- Sonido (efectos de explosión y música; SFML Audio) y sprites reales en lugar de formas.
- Más power-ups (patear más lejos, bombas de control remoto, bomba atraviesa-bloques) como nuevas subclases de `PowerUpEffect`.
- Un jugador controlado por IA reutilizando los `Command`.
- Varios mapas en archivos de texto con `Map::fromLayout`.
- Menú de opciones para reasignar teclas, y guardado de récords en archivo.
- Pruebas unitarias del `World` (no depende de la ventana, es fácil de probar).
