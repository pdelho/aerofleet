# AeroFleet

Proyecto de práctica de **C++17 moderno** con temática de defensa aeroespacial
gestión de una flota de aviones, cazas y helicópteros, con planificador de misiones, API REST,
configuración externa, logs, tests, Docker y CI/CD.

> Los datos de `data/*.csv` son **orientativos/ficticios**, solo para aprender. No son especificaciones oficiales.
> Comentarios de código en inglés (convención habitual); documentación en español.

## Estructura

```
aerofleet/
├── CMakeLists.txt            # raíz: opciones, estándar C++17, subdirectorios
├── CMakePresets.json         # presets debug / release / asan / ci (CLion los detecta)
├── cmake/                    # módulos: dependencias, warnings, sanitizers
├── include/aerofleet/        # CABECERAS PÚBLICAS (.h) -> la "API" de la librería
│   ├── core/                 #   tipos básicos: Position (alignas), Status, errores
│   ├── domain/               #   Aircraft (abstracta), Airplane, FighterJet, Helicopter, Fleet, Mission, MissionPlanner
│   ├── config/               #   lector de .properties
│   ├── logging/              #   wrapper de spdlog
│   ├── io/                   #   CSV + carga de flota
│   ├── net/                  #   API REST (cpp-httplib) y JSON
│   ├── utils/                #   string_view helpers, units constexpr, overloaded, ScopeTimer
│   └── examples/             #   tour de punteros y referencias
├── src/                      # IMPLEMENTACIONES (.cpp), misma estructura que include/
├── apps/main.cpp             # ejecutable aerofleet_app
├── tests/                    # GoogleTest: unitarios + integración HTTP (+ fixtures en tests/data)
├── config/app.properties     # configuración (nivel de log, rutas CSV, puerto...)
├── data/planes.csv           # aviones
├── data/helicopters.csv      # helicópteros
├── Dockerfile / docker-compose.yml
├── .github/workflows/ci.yml  # pipeline CI/CD
├── scripts/                  # smoke_test.sh, build_and_test.sh
└── docs/                     # LEARNING_GUIDE.md y Doxyfile.in
```

### ¿`include/` o `src/` para los `.h`?

Patrón recomendado ("split layout"): las cabeceras **públicas** van en `include/<proyecto>/...` (por eso se
incluyen como `#include "aerofleet/domain/fleet.h"`, con el prefijo del proyecto para evitar colisiones de nombres)
y los `.cpp` en `src/`. Si una cabecera es solo de uso interno, se deja junto a su `.cpp` en `src/`.
Aquí no hace falta ninguna privada: el truco *pimpl* de `FleetServer` mantiene `httplib.h` fuera de las cabeceras.

## Requisitos

- Compilador C++17: GCC ≥ 9, Clang ≥ 10, MSVC 2019+ (probado con GCC 13).
- CMake ≥ 3.21, Git y **acceso a internet en la primera configuración** (CMake descarga spdlog, cpp-httplib y GoogleTest con `FetchContent`).
- Opcional: Docker, Doxygen.

## Importar en CLion

1. `File > Open...` y elige la carpeta `aerofleet/` (la que contiene `CMakeLists.txt`).
2. CLion detecta `CMakePresets.json`: acepta/activa los presets (o usa el perfil *Debug* clásico).
3. Espera a que termine la primera recarga de CMake (descarga dependencias).
4. En el selector de configuraciones verás:
   - `aerofleet_app` → ejecutable (añade *Program arguments*: `--serve` o `--tour`).
   - `aerofleet_tests` → todos los tests (con icono de test por cada `TEST`, gracias a `gtest_discover_tests`).
   - `run_tests` → target CMake que lanza `ctest`.
5. El ejecutable se genera en la carpeta de build junto a copias de `config/` y `data/`, y ahí es donde CLion lo ejecuta por defecto.

## Compilar y ejecutar (línea de comandos)

```bash
cmake --preset debug && cmake --build --preset debug --parallel
./build/debug/aerofleet_app            # demo: carga CSV, planifica misiones
./build/debug/aerofleet_app --tour     # tour de punteros y referencias
./build/debug/aerofleet_app --serve    # API REST en http://127.0.0.1:8080 (Ctrl+C para parar)
```

Sin presets: `cmake -S . -B build && cmake --build build && ./build/aerofleet_app`.

## Configuración (`config/app.properties`)

| Clave | Ejemplo | Descripción |
|---|---|---|
| `log.level` | `info` | trace, debug, info, warn, error, critical, off |
| `log.console.enabled` | `true` | log por consola |
| `log.file.enabled` / `log.file.path` | `true` / `logs/aerofleet.log` | fichero rotativo |
| `data.planes` / `data.helicopters` | `data/planes.csv` | rutas de los CSV |
| `server.host` / `server.port` | `127.0.0.1` / `8080` | API REST |

Cualquier clave se puede **sobrescribir con una variable de entorno**: `log.level` → `AEROFLEET_LOG_LEVEL`
(útil en Docker): `AEROFLEET_LOG_LEVEL=debug ./aerofleet_app`.

## API REST

```bash
curl localhost:8080/health
curl localhost:8080/stats
curl localhost:8080/aircraft
curl localhost:8080/aircraft/EF-01
curl -X POST "localhost:8080/aircraft/A400M-02/refuel?liters=500"
curl -X POST "localhost:8080/missions/patrol?area=NORTE&hours=2"
curl -X POST "localhost:8080/missions/transport?cargo_kg=20000&lat=36.645&lon=-6.349"
curl -X POST "localhost:8080/aircraft/EF-01/complete"
```

Códigos: `200` ok, `400` parámetros inválidos, `404` id desconocido, `409` ningún avión disponible para la misión.

## Tests

```bash
cmake --build build --target run_tests          # target CMake (equivale a ctest)
ctest --test-dir build --output-on-failure      # directamente
./build/aerofleet_tests --gtest_filter='Fleet*' # un subconjunto
scripts/build_and_test.sh asan                  # con AddressSanitizer + UBSan
```

Incluyen un test de integración que arranca el servidor real en un puerto libre y lo consulta con un cliente HTTP,
más un test con 8 hilos concurrentes (lectores y escritores).

## Despliegue remoto: Docker y ngrok

```bash
docker compose up --build                       # API en http://localhost:8080
scripts/smoke_test.sh http://localhost:8080     # comprobación de caja negra
# in Windows use cd /mnt/c/Users/<yourUser>/CLionProjects/aerofleet

# Exponerla públicamente con un túnel ngrok (necesita cuenta/token gratuito):
NGROK_AUTHTOKEN=xxxx docker compose --profile tunnel up
# La URL pública sale en los logs de ngrok y en http://localhost:4040
```

El `Dockerfile` es *multi-stage*: compila **y ejecuta los tests** en la primera etapa (si fallan, no hay imagen) y
copia solo el binario, `config/` y `data/` a una imagen final con usuario no-root y `HEALTHCHECK`.
`docker-compose.yml` monta `data/` y `config/` como volúmenes de solo lectura: puedes editar los CSV y reiniciar sin reconstruir.

> Si expones la API con ngrok ten en cuenta que **no tiene autenticación**: es una demo, no la dejes abierta mucho tiempo.

## CI/CD (GitHub Actions)

`.github/workflows/ci.yml` se ejecuta en **cada push a `master` (es decir, al mergear)** y en cada pull request hacia `master`:

1. `build-test`: compila y pasa los tests con GCC (con `-Werror`) y Clang; sube el informe JUnit.
2. `sanitizers`: repite los tests con ASan + UBSan.
3. `docker`: construye la imagen, la arranca y le pasa `scripts/smoke_test.sh`; solo en push a `master` la publica en GHCR (`ghcr.io/<owner>/<repo>`).

Para **impedir** mergear si los tests fallan, el workflow no basta: en GitHub ve a
*Settings > Branches > Add rule* para `master`, activa *Require status checks to pass before merging* y selecciona
`build-test (gcc)`, `build-test (clang)` y `tests with ASan + UBSan`.

## Documentación de API

Las cabeceras usan comentarios `///` (Doxygen). Si tienes Doxygen instalado: `cmake --build build --target docs`
→ `build/docs/html/index.html`.

## Siguiente paso

Lee [`docs/LEARNING_GUIDE.md`](docs/LEARNING_GUIDE.md): mapa de "concepto de C++ → fichero donde verlo" y ejercicios propuestos.
