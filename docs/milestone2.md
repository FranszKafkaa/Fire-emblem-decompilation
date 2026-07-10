# Milestone 2: Engine Model

Milestone 2 turns documented ROM discoveries into native C++ data contracts and pure logic. The renderer and SDL app should consume these contracts later; they should not own game rules.

Status: complete for the first native engine slice.

## Current Scope

The first committed slice is a minimal combat model:

- `fe::engine::StatBlock`
- `fe::engine::GrowthRates`
- `fe::engine::ClassDefinition`
- `fe::engine::CharacterDefinition`
- `fe::engine::Unit`
- `fe::engine::ItemDefinition`
- `fe::engine::Weapon`
- `fe::engine::Terrain`
- `fe::engine::TerrainDefinition`
- `fe::engine::MapDefinition`
- `fe::engine::ChapterDefinition`
- `fe::engine::BattleStats`
- `fe::engine::CombatForecast`
- `fe::engine::TriangleResult`
- `fe::engine::TriangleBonus`
- `fe::engine::GameCatalog`
- `fe::engine::ProjectMetadata`
- `fe::engine::U16TableFixture`
- `fe::engine::QuarterTrigTables`

Implemented calculations:

- weapon burden: `max(weight - constitution, 0)`
- attack speed: `max(speed - burden, 0)`
- attack power: `strength + weapon might`
- weapon/magic triangle: `+1 might, +15 hit` on advantage and `-1 might, -15 hit` on disadvantage
- physical defense: `defense + terrain defense`
- magical defense: `resistance + terrain defense`
- hit: `weapon hit + skill * 2 + luck / 2`
- avoid: `defender attack speed * 2 + luck + terrain avoid`
- crit: `weapon crit + skill / 2`
- damage floor: `max(attack - defense, 0)`
- stat addition and stat caps
- unit instantiation from character and class definitions
- item classification as weapon/non-weapon
- row-major map tile indexing
- catalog lookup by id
- loading `data/derived/known_metadata.json`
- loading promoted `u16_le` table fixtures
- validating the promoted quarter-wave sine/cosine table pair shape
- displayed hit and crit
- follow-up detection from attack speed difference

The current model intentionally does not include support bonuses, effectiveness, status effects, skills, rescue penalties, Reaver inversion, weapon-rank triangle scaling, or RNG. Those should be added only when a testable source example exists.

## Data Contracts

The engine can now load promoted derived data without depending on the CLI implementation:

- `ProjectMetadata` loads `data/derived/known_metadata.json`.
- `U16TableFixture` loads promoted `u16_le` table JSON.
- `QuarterTrigTables` loads `engine_trig_sine_quarter_u12.json` and `engine_trig_cosine_quarter_u12.json`.

The promoted trig pair is validated as a 64-entry quarter-wave `u12` lookup:

- sine starts at `0`, reaches `2896` at index `32`, and ends at `4094`
- cosine starts at `4096`, reaches `2896` at index `32`, and ends at `100`
- sine is monotonic non-decreasing
- cosine is monotonic non-increasing

## Tests

Run:

```sh
cmake --build build
./build/fe_engine_tests
ctest --test-dir build --output-on-failure
```

The tests currently cover:

- weapon weight burden
- attack speed
- terrain defense
- defender avoid using defender equipped weapon
- magical damage using resistance
- damage floor at zero
- character/class instantiation
- stat caps
- item definitions
- map tile lookup and chapter metadata
- catalog lookup
- promoted metadata fixture loading
- promoted numeric fixture loading from `engine_trig_*_quarter_u12.json`
- weapon triangle and magic triangle bonuses
- displayed hit/crit and follow-up

## Completion Boundary

Milestone 2 is complete as a native model milestone. It does not claim that real gameplay tables have been fully decoded. The remaining data work is to identify and promote concrete character, class, item, chapter, and map tables from `AE7E01 Rev.0`, then replace placeholder test definitions with ROM-backed fixtures.

Next work:

1. Move stable ROM validation and promoted-data loading into the SDL app.
2. Add an SDL-facing status view for target validation, metadata verification, and engine fixture loading.
3. Continue table discovery for real character/class/item/map fixtures.
4. Add effectiveness, supports, statuses, rescue penalties, and RNG only when each has a verifiable fixture.
