# Guía de aprendizaje: dónde ver cada concepto

## Lo que pediste, localizado

| Concepto | Dónde verlo |
|---|---|
| Herencia y polimorfismo | `domain/aircraft.h` (base abstracta) → `airplane.h` → `fighter_jet.h`; `helicopter.h` |
| `virtual`, `override`, `final`, destructor virtual | `aircraft.h`, `airplane.h`, `fighter_jet.h` (`final`) |
| Idioma `clone()` (copia polimórfica, evita *slicing*) | `Aircraft::clone` y sus overrides; test `CloneIsAnIndependentDeepCopy...` |
| `std::variant` + `std::visit` | `domain/mission.h/.cpp`, `Airplane::canPerform`, `Helicopter::canPerform` |
| `std::optional` | `targetOf()`, `Aircraft::callsign()`, `CsvTable::optionalCell`, `Config::get` |
| `[[nodiscard]]` | `Aircraft::refuel`, `assignMission`, getters, `MissionPlanner::assign`, casi todas las funciones libres |
| Paso por valor / `&` / `const&` / puntero | `examples/pointers_and_references.cpp` (ejecútalo con `--tour`); `applyCommonOptionals` en `io/fleet_loader.cpp` |
| `alignas` | `core/position.h` (+ test `HeapAndVectorAllocationsRespectAlignas`) |
| `this` y `this->` | `Aircraft::setCallsign/setPosition/...` (setters fluidos que devuelven `*this`) |
| `std::make_unique` / `unique_ptr` | `Airplane::clone`, `fleet_loader.cpp`, `Fleet::add` (transferencia de propiedad con `std::move`) |
| `shared_ptr` / `weak_ptr` | `examples/pointers_and_references.cpp` |
| Separación `.h` / `.cpp` | `include/aerofleet/**` vs `src/**` |
| Logging con spdlog | `logging/logging.h/.cpp` y uso en `domain/`, `io/`, `net/` |
| Fichero de propiedades | `config/app.properties`, `config/config.h/.cpp` |
| Lectura de CSV | `io/csv_reader.*` (parser) y `io/fleet_loader.*` (CSV → objetos) |
| Tests con CMake | `tests/CMakeLists.txt` (`gtest_discover_tests`, target `run_tests`) |
| Servidor HTTP | `net/fleet_server.*` |
| Docker / ngrok | `Dockerfile`, `docker-compose.yml` |
| CI/CD | `.github/workflows/ci.yml` |

## Otras características de C++17 que aparecen

| Característica | Ejemplo |
|---|---|
| Structured bindings | `utils/string_utils.h` (`from_chars`), `domain/fleet.cpp` (`try_emplace`) |
| `if` / `switch` con inicializador | `config/config.cpp` (`get`), `domain/mission_planner.cpp` |
| `if constexpr` | `utils::parseNumber<T>` |
| Fold expressions | `utils::joinWith` |
| `std::string_view` | `string_utils`, `CsvTable::cell`, `Fleet::find` |
| `inline constexpr` variables | `utils/units.h`, `kEarthRadiusKm` |
| CTAD y deduction guides | `utils/overloaded.h`, `std::shared_lock lock{mutex}` en `fleet_server.cpp` |
| `std::filesystem` | `config`, `io`, `logging` |
| `std::clamp` | `Aircraft::setFuel` |
| `std::as_const` | `net/fleet_server.cpp` |
| `std::shared_mutex` / `shared_lock` | `net/fleet_server.cpp` (varios lectores, un escritor) |
| `std::async` / `future` | `io::loadFleet` (carga ambos CSV en paralelo; las excepciones cruzan hilos) |
| `[[maybe_unused]]` | `apps/main.cpp` |
| Namespaces anidados `a::b` | todo el proyecto |
| `new` con tipos sobre-alineados | `Position` con `alignas(32)` en `make_unique`/`vector` |
| Mapa con comparador transparente | `Fleet` (`std::less<>`: buscar con `string_view` sin crear `std::string`) |
| Pimpl | `net/fleet_server.h` + `detail::ServerState` |
| RAII | `utils::ScopeTimer`, locks, `unique_ptr` |
| Jerarquía de excepciones | `core/errors.h` |

## Trampas que el proyecto te enseña a evitar

- **Slicing**: la copia de `Aircraft` es `protected`/borrada; se copia con `clone()`.
- **`string_view` colgante**: ver el aviso en `CsvTable`.
- **Referencia/puntero a un local**: ver el comentario en `pointers_and_references.cpp`.
- **Llamar a virtuales en el constructor**: comentario en `Aircraft::rangeKm`.
- **`unique_ptr` incompleto con pimpl**: destructor declarado en el `.h` y definido en el `.cpp`.
- **`spdlog::level::from_str` devuelve `off` si el nombre es desconocido**: validado en `logging.cpp`.

## Ejercicios propuestos (de menos a más difícil)

1. Añade un `TransportPlane`/`Tanker` que herede de `Airplane` y una columna `role=tanker` en el CSV que lo cree.
2. Nueva misión `RefuelMission` en el `variant`: el compilador te indicará todos los `visit` que debes actualizar.
3. Haz que `Config` soporte `${VAR}` dentro de los valores.
4. Añade `GET /aircraft?type=HELICOPTER` usando `Fleet::filter`.
5. Sustituye `std::map` por `std::unordered_map` (en C++17 pierdes la búsqueda heterogénea: ¿cómo lo resuelves?).
6. Simula el vuelo: un hilo que reduzca el combustible con `fuelBurnLph` mientras la misión está activa (cuidado con el mutex).
7. Pasa a C++20: `std::span`, `concepts` para `forEach`, designated initializers, `std::format` en lugar de fmt.
8. Añade autenticación por token en la API y un test que compruebe el `401`.
9. Persistencia: guarda el estado de la flota en CSV al apagar (`SIGINT`).
10. Añade `clang-tidy` al CI.
