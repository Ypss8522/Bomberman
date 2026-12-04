# Bomberman UNSA — Edición Cascanueces

Juego estilo Bomberman para **2 a 4 jugadores** (contra IA o humanos en local) en **C++17 + SFML 2.6**.
Todos los personajes son **cascanueces** con el uniforme del color de su equipo, cuenta con música de fondo MP3 (`musica/musica menu.mp3` y `musica/escenario 1.mp3`), **5 escenarios únicos** y tienda-almanaque de cartas.

## Controles
| | Jugador 1 | Jugador 2 | Jugador 3 | Jugador 4 |
|---|---|---|---|---|
| Mover | W A S D | Flechas | I J K L | Num 8 4 5 6 |
| Poner bomba | ESPACIO | ENTER | U | Num 0 |
| Detonar Bomba Reloj | E / Shift Izq | Shift Der / M | O | Num 1 |

`F11` alterna pantalla completa / ventana · `T` abre el Almanaque-Tienda en partida · `P` pausa · `ESC` vuelve al menú.

**Configurar partida (`Jugar`):** al pulsar **Jugar** se abre el submenú para elegir rival (**Contra IA** o **Contra Humanos**), **2 a 4 jugadores**, **escenario (1–5)** y **rondas impares (`1, 3, 5, 7, 9`)**; gana quien gane más rondas (con desempate si es necesario).

**Los 5 escenarios:**
1. **Aula Clásica:** el tablero tradicional sin variaciones ambientales.
2. **Ojos que Vigilan:** reflectores en movimiento; cuando uno fija a un cascanueces, el resto se oscurece 40% y si se mueve mientras es vigilado, muere.
3. **Lluvia de Regalos:** regalos explosivos caen del cielo en oleadas.
4. **Lago Congelado:** suelo de hielo donde los cascanueces se deslizan una casilla extra al frenar.
5. **Medianoche:** a los 35 s los muros comienzan a cerrarse en espiral aplastando todo a su paso.

**Música:** `musica/musica menu.mp3` suena en bucle en los menús y cada escenario reproduce su propia pista (`musica/escenario 1.mp3`, `escenario 2.mp3`, `escenario 3.mp3`, `Escenario 4.mp3`, `escenario 5.mp3`) en bucle continuo durante todas las rondas hasta que termina la partida (con respaldo automático a `escenario 1.mp3` si falta alguna pista).

**Empujar bombas (Patada):** no se tiene al inicio; al recoger el poder **Patada** de los libros destruidos puedes empujar bombas caminando hacia ellas para que salgan deslizándose.

**Monedas, Almanaque-Tienda y Feedback visual:** cada ronda inicia tras un conteo `3, 2, 1` directo en el tablero (la tienda ya no aparece entre rondas). Al recoger poderes se muestran anillos expansivos, partículas, texto flotante, destello en el personaje y en el HUD. Al romper libros caen monedas (`+1` o `+2`) y bonificadores; pulsando **`T`** durante la partida abres el Almanaque-Tienda estilo PvZ1 para desbloquear nuevos bonificadores en los libros:
- **Bomba Reloj:** mecha de 6 s y detonación remota (`E` / `Shift Der`).
- **Bomba Sabueso:** persigue sola al enemigo vivo más cercano por el mapa.
- **Fuego Perforante:** llamas de plasma azul que atraviesan varios libros sin detenerse.
- **Capa Fantasma:** permite caminar a través de bloques destructibles.
- **Doble Pólvora** (`+1` bomba y `+1` alcance) y **Botas + Escudo UNSA** (`+velocidad` y 6 s de escudo).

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
