# Anotacoes de Decompilacao

## ROM alvo

- Arquivo local: `Fire Emblem (USA, Australia).gba`
- Plataforma: Game Boy Advance
- Titulo no header: `FIREEMBLEME`
- Game code: `AE7E`
- Maker code: `01`
- Product code: `AE7E01`
- Versao: `0`
- Tamanho: `16777216` bytes
- Entry point: `0xEA00002E`
- Header checksum: `0xD1`
- FNV-1a 64 local: `0xF1194373E24C9BF0`

Validacoes iniciais:

- Nintendo logo: valido
- Header checksum: valido

## Convencoes

Enderecos de ROM no GBA usam base `0x08000000`.

Conversao:

```text
offset = endereco_gba - 0x08000000
endereco_gba = 0x08000000 + offset
```

Exemplos:

```text
0x08000000 -> offset 0x000000
0x080000A0 -> offset 0x0000A0
0x08008618 -> offset 0x008618
```

Valores multi-byte na ROM sao little-endian.

## Ferramentas atuais

Inspecionar header:

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" header
```

Validar a ROM alvo esperada:

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" check-target
```

Dump hexadecimal/ASCII:

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" dump 0xA0 0x20
./build/fe_dump "Fire Emblem (USA, Australia).gba" dump 0x080000A0 0x10
```

Ler ponteiros:

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" ptr 0x08000000 4
```

Procurar sequencias de ponteiros validos:

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" scan-ptrs 0x08000000 0x100000 8
```

Exportar o mesmo scan para JSON:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" pointer-runs 0x08000000 0x100000 8 data/derived/pointer_runs_08000000_08100000.json
```

Gerar probe de uma tabela candidata:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" table-probe 0x008618 131 16 32 data/derived/probe_008618.json
```

Gerar ranking de candidatos:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" rank-pointer-runs 0x08000000 0x100000 8 16 32 data/derived/ranked_pointer_runs_08000000_08100000.json
```

Gerar ranking em stdout, sem criar JSON temporario:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" rank-pointer-runs-report 0x08000000 0x1000000 8 16 32 30
```

Exportar array `u16`:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" u16-array 0x0C5A48 64 engine_trig_sine_quarter_u12 data/derived/engine_trig_sine_quarter_u12.json
```

Regenerar todos os dados derivados promovidos:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" known-tables data/derived
```

Verificar dados derivados promovidos:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" verify-known-tables data/derived
```

Gerar relatorio seguro do Milestone 1:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" milestone1-report data/derived
```

Inspecionar bloco GBA LZ77:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" lz77-info 0x0CCD24
./build/fe_extract "Fire Emblem (USA, Australia).gba" lz77-summary 0x0CCD24
./build/fe_extract "Fire Emblem (USA, Australia).gba" lz77-tile-summary 0x0CCD24
```

Procurar blocos GBA LZ77:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" scan-lz77 0x08000000 0x1000000 0x100
```

Inspecionar candidato a paleta BGR555:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" palette-summary 0x0CCCE2 16
```

Procurar candidatos a paleta com primeira cor zero:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" scan-palettes 0x0CCC00 0x140 16 16 1
```

Procurar referencias para um ponteiro de ROM:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" find-ptr 0x0CCD24 0x08000000 0x1000000 4
```

Inspecionar tabela candidata de assets graficos sem exportar assets:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" asset-table 0xB91588 80
```

Inspecionar janela ARM:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" arm-window 0x0C57B8 8
```

## Candidatos iniciais de tabelas de ponteiros

Resultado de um scan em `0x08000000..0x08100000`, procurando sequencias de pelo menos 8 ponteiros validos:

| Offset | Endereco GBA | Quantidade | Status |
| --- | --- | ---: | --- |
| `0x0066EC` | `0x080066EC` | 8 | nao classificado |
| `0x00722C` | `0x0800722C` | 39 | nao classificado |
| `0x007400` | `0x08007400` | 11 | nao classificado |
| `0x0078FC` | `0x080078FC` | 12 | nao classificado |
| `0x0079E8` | `0x080079E8` | 12 | nao classificado |
| `0x008618` | `0x08008618` | 131 | candidato forte |
| `0x008B9C` | `0x08008B9C` | 39 | nao classificado |
| `0x00A150` | `0x0800A150` | 132 | candidato forte |
| `0x00A3C4` | `0x0800A3C4` | 39 | nao classificado |
| `0x00A804` | `0x0800A804` | 13 | nao classificado |
| `0x00A938` | `0x0800A938` | 12 | nao classificado |
| `0x00B064` | `0x0800B064` | 9 | nao classificado |
| `0x00E3A0` | `0x0800E3A0` | 9 | nao classificado |
| `0x012800` | `0x08012800` | 10 | nao classificado |
| `0x012D04` | `0x08012D04` | 18 | nao classificado |
| `0x012E08` | `0x08012E08` | 54 | nao classificado |
| `0x016B88` | `0x08016B88` | 82 | candidato forte |
| `0x016DD4` | `0x08016DD4` | 49 | nao classificado |
| `0x01AC80` | `0x0801AC80` | 33 | nao classificado |
| `0x026D0C` | `0x08026D0C` | 82 | candidato forte |
| `0x026F68` | `0x08026F68` | 71 | candidato forte |
| `0x027124` | `0x08027124` | 55 | candidato forte |
| `0x027428` | `0x08027428` | 53 | candidato forte |
| `0x02806C` | `0x0802806C` | 62 | candidato forte |
| `0x02D048` | `0x0802D048` | 82 | candidato forte |
| `0x052B54` | `0x08052B54` | 51 | candidato forte |
| `0x0534C8` | `0x080534C8` | 84 | candidato forte |
| `0x054910` | `0x08054910` | 52 | candidato forte |
| `0x062E94` | `0x08062E94` | 66 | candidato forte |
| `0x067860` | `0x08067860` | 57 | candidato forte |
| `0x067B44` | `0x08067B44` | 66 | candidato forte |
| `0x083DAC` | `0x08083DAC` | 130 | candidato forte |
| `0x088438` | `0x08088438` | 130 | candidato forte |
| `0x095680` | `0x08095680` | 53 | candidato forte |
| `0x0A247C` | `0x080A247C` | 66 | candidato forte |
| `0x0C0374` | `0x080C0374` | 90 | candidato forte |

## Notas de investigacao

Sequencias longas de ponteiros podem ser:

- tabelas de texto
- tabelas de eventos/scripts
- tabelas de mapas
- listas de sprites/anims
- listas de rotinas ou dados compactados

Nem toda sequencia de valores que parecem ponteiros e uma tabela real. O proximo passo e abrir os destinos desses ponteiros e procurar padroes:

- texto ASCII/Shift-JIS/compressao
- cabecalhos repetidos
- dados terminados por sentinela
- alinhamento em 4 bytes
- referencias cruzadas proximas

## Probes executados

Os seguintes candidatos grandes foram amostrados com `table-probe`:

| Offset | Count | Arquivo | Resultado inicial |
| --- | ---: | --- | --- |
| `0x008618` | 131 | `data/derived/probe_008618.json` | provavel tabela de dispatch/codigo Thumb |
| `0x00A150` | 132 | `data/derived/probe_00A150.json` | provavel tabela de dispatch/codigo Thumb |
| `0x083DAC` | 130 | `data/derived/probe_083DAC.json` | provavel tabela de dispatch/codigo Thumb |
| `0x088438` | 130 | `data/derived/probe_088438.json` | misto, mas ainda parece apontar para codigo |

Resumo das heuristicas atuais:

| Offset | Ponteiros validos amostrados | LZ77 candidatos | Thumb-code candidatos | Media control-flow Thumb |
| --- | ---: | ---: | ---: | ---: |
| `0x008618` | 16 | 0 | 15 | 0.238 |
| `0x00A150` | 16 | 0 | 14 | 0.391 |
| `0x083DAC` | 16 | 0 | 15 | 0.234 |
| `0x088438` | 16 | 0 | 4 | 0.152 |

Conclusao: esses candidatos sao uteis para entender fluxo/engine, mas nao sao bons primeiros alvos para extrair dados de gameplay como itens, classes ou unidades.

## Ranking de candidatos

O primeiro ranking foi gerado em JSON apenas para a faixa inicial de `1 MiB`:

```text
data/derived/ranked_pointer_runs_08000000_08100000.json
```

Top 10 do ranking inicial:

| Rank | Offset | Count | Score | Observacao |
| ---: | --- | ---: | ---: | --- |
| 1 | `0x0B9B10` | 9 | 100.0 | aponta para dados numericos no fim da ROM e tabelas trig |
| 2 | `0x087430` | 9 | 100.0 | candidato a dados, ainda nao classificado |
| 3 | `0x0827F4` | 9 | 100.0 | candidato a dados, ainda nao classificado |
| 4 | `0x083B64` | 8 | 100.0 | candidato a dados, ainda nao classificado |
| 5 | `0x071284` | 11 | 98.3 | candidato a dados, ainda nao classificado |
| 6 | `0x012E08` | 54 | 98.0 | misto; parte parece codigo/rotina |
| 7 | `0x025C34` | 9 | 96.7 | candidato a dados, ainda nao classificado |
| 8 | `0x074214` | 10 | 96.6 | candidato a dados, ainda nao classificado |
| 9 | `0x0498E8` | 10 | 96.1 | falso positivo parcial; maioria aponta para codigo |
| 10 | `0x0546A0` | 11 | 95.9 | candidato a dados, ainda nao classificado |

Para evitar versionar analises temporarias grandes, a varredura completa deve usar o modo de relatorio em stdout:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" rank-pointer-runs-report 0x08000000 0x1000000 8 16 32 30
```

Resultado da varredura completa:

```text
scan start: 0x000000 address=0x08000000 length=0x1000000
total ranked runs: 592
top count: 30
```

Top 15 do ranking completo:

| Rank | Offset | Endereco | Count | LZ77 samples | Thumb samples | Observacao |
| ---: | --- | --- | ---: | ---: | ---: | --- |
| 1 | `0xB901B0` | `0x08B901B0` | 256 | 0 | 0 | tabela grande, dados ainda nao classificados |
| 2 | `0xCF6658` | `0x08CF6658` | 256 | 0 | 0 | tabela grande, dados ainda nao classificados |
| 3 | `0xC9C9CC` | `0x08C9C9CC` | 246 | 8 | 2 | misto; possivel tabela de assets/metadata |
| 4 | `0xBA2084` | `0x08BA2084` | 102 | 16 | 4 | forte candidato a familia grafica/asset |
| 5 | `0xBA2264` | `0x08BA2264` | 99 | 16 | 0 | forte candidato a familia grafica/asset |
| 6 | `0xBB7280` | `0x08BB7280` | 99 | 0 | 0 | dados ainda nao classificados |
| 7 | `0xBA49DC` | `0x08BA49DC` | 99 | 16 | 0 | forte candidato a familia grafica/asset |
| 8 | `0xB8972C` | `0x08B8972C` | 97 | 0 | 0 | dados ainda nao classificados |
| 9 | `0xB8B62C` | `0x08B8B62C` | 96 | 0 | 0 | dados ainda nao classificados |
| 10 | `0xB97100` | `0x08B97100` | 95 | 0 | 0 | dados ainda nao classificados |
| 11 | `0xBA29D8` | `0x08BA29D8` | 88 | 16 | 0 | forte candidato a familia grafica/asset |
| 12 | `0xBA2654` | `0x08BA2654` | 73 | 1 | 1 | misto; precisa de probe dirigido |
| 13 | `0xBDB3D0` | `0x08BDB3D0` | 69 | 16 | 5 | forte candidato a familia grafica/asset |
| 14 | `0xB98908` | `0x08B98908` | 61 | 2 | 0 | dados ainda nao classificados |
| 15 | `0xBA2420` | `0x08BA2420` | 58 | 16 | 0 | forte candidato a familia grafica/asset |

Conclusao do ranking completo: a cobertura de descoberta de sequencias de ponteiros agora e `100%` da ROM alvo. A classificacao ainda e parcial; a proxima fase e transformar os melhores candidatos em tabelas nomeadas, priorizando entradas com `lz77=16/16` e referencias cruzadas por rotina.

### Classificacao dos primeiros candidatos do ranking completo

Para tabelas lineares, use:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" ptr-table-summary 0xBA2084 102 12
```

Para testar hipoteses de layout com stride fixo:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" ptr-struct-summary 0xC9C9CC 49 5 5
```

Resumo dos candidatos ja classificados:

| Offset | Count | Unique targets | LZ77 | BGR555-like | Pointer-data | Classificacao atual |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `0xB901B0` | 256 | 256 | 0 | 11 | 0 | indice para registros fixos; alvos sobem em passos de `0x48` perto de `0xB8B9B0` |
| `0xCF6658` | 256 | 128 | 0 | 246 | 2 | pointer ladder/self-nearby; provavel falso positivo de asset |
| `0xC9C9CC` | 246 | 246 | 92 | 125 | 23 | tabela mista de metadata/assets; precisa inferir stride |
| `0xBA2084` | 102 | 64 | 102 | 0 | 0 | lista linear de blocos LZ77 graphics/tile-like |
| `0xBA2264` | 99 | 43 | 66 | 33 | 0 | lista mista de assets; graficos comprimidos mais paleta-like |
| `0xBA49DC` | 99 | 43 | 66 | 33 | 0 | duplicata/indice alternativo da familia de `0xBA2264` |
| `0xBA29D8` | 88 | 63 | 88 | 0 | 0 | lista linear de blocos LZ77 graphics/tile-like |
| `0xBDB3D0` | 69 | 27 | 46 | 23 | 0 | lista mista graphics/palette-like |

Histogramas uteis de tamanhos LZ77:

| Offset | Tamanhos descompactados |
| --- | --- |
| `0xBA2084` | `1200=51`, `3072=5`, `5120=8`, `6144=25`, `7168=13` |
| `0xBA2264` | `1200=33`, `2048=9`, `4096=3`, `4608=3`, `5120=12`, `6144=6` |
| `0xBA49DC` | mesmo histograma de `0xBA2264` |
| `0xBA29D8` | `1200=44`, `3072=2`, `4096=37`, `5120=3`, `6144=2` |
| `0xBDB3D0` | `1200=23`, `8192=23` |

Conclusao: os ranges `0xBA2084`, `0xBA29D8`, `0xBA2264`, `0xBA49DC` e `0xBDB3D0` sao fortes familias de assets comprimidos/paleta-like. O range `0xC9C9CC` tem mistura suficiente para ser o proximo alvo de inferencia de layout estruturado. O range `0xB901B0` deve ser investigado como indice de registros fixos, nao como asset table simples.

Hipotese atual para `0xC9C9CC`:

- O resumo linear mostra `246` ponteiros ROM validos, com `92` LZ77, `125` BGR555-like e `23` pointer-data.
- O resumo estruturado com `5` ponteiros por entrada (`20` bytes) deixa o inicio mais legivel:
  `large LZ77 graphics`, `palette-like`, `secondary LZ77 graphics`, `small LZ77 metadata/tilemap-like`, `optional palette/unclassified`.
- Ainda nao ha evidencia de rotina suficiente para promover esse stride como contrato final.
- Para Milestone 1, o range fica documentado como `mixed_structured_asset_metadata_candidate` no manifesto.

## Primeiras tabelas identificadas

O candidato `0x0B9B10` aponta para tabelas numericas usadas pelo engine. Duas delas foram exportadas:

| Nome | Offset | Endereco | Tipo | Count | Arquivo |
| --- | --- | --- | --- | ---: | --- |
| `engine_trig_sine_quarter_u12` | `0x0C5A48` | `0x080C5A48` | `u16_le` | 64 | `data/derived/engine_trig_sine_quarter_u12.json` |
| `engine_trig_cosine_quarter_u12` | `0x0C5AC8` | `0x080C5AC8` | `u16_le` | 64 | `data/derived/engine_trig_cosine_quarter_u12.json` |

Essas tabelas parecem ser seno/cosseno de um quadrante em escala `0x1000`:

- seno: comeca em `0`, termina em `4094`
- cosseno: comeca em `4096`, termina em `100`

## Blocos LZ77 candidatos

A varredura LZ77 no ROM inteiro encontrou uma sequencia de blocos validos a partir de `0x0CCD24`. Muitos descompactam para `20480` bytes, o que sugere uma familia de dados graficos/tilemaps comprimidos.

Primeiros blocos observados:

| Offset | Endereco | Compressed | Decompressed | Entropia | Fit provavel | Status |
| --- | --- | ---: | ---: | ---: | --- | --- |
| `0x0CCD24` | `0x080CCD24` | 15058 | 20480 | 6.078 | 640 tiles 4bpp ou 320 tiles 8bpp | candidato a asset comprimido |
| `0x0D0DAC` | `0x080D0DAC` | 14964 | 20480 | 6.473 | 640 tiles 4bpp ou 320 tiles 8bpp | candidato a asset comprimido |
| `0x0D4DD4` | `0x080D4DD4` | 13527 | 20480 | 5.689 | 640 tiles 4bpp ou 320 tiles 8bpp | candidato a asset comprimido |
| `0x0D8960` | `0x080D8960` | 13013 | 20480 | TBD | TBD | candidato a asset comprimido |
| `0x0DC5EC` | `0x080DC5EC` | 13687 | 20480 | TBD | TBD | candidato a asset comprimido |

Esses dados ainda nao devem ser exportados/versionados como assets. O proximo passo e criar visualizacao/decodificacao de tiles ou metadados resumidos, sem commitar dumps brutos da ROM.

Resumo tile-safe dos tres primeiros blocos:

| Offset | 4bpp tiles | 4bpp unique | 4bpp blank | 4bpp palette indices | 8bpp tiles | 8bpp unique | 8bpp blank | 8bpp palette indices |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `0x0CCD24` | 640 | 603 | 38 | 16/16 | 320 | 303 | 18 | 211/256 |
| `0x0D0DAC` | 640 | 554 | 40 | 16/16 | 320 | 293 | 20 | 226/256 |
| `0x0D4DD4` | 640 | 537 | 104 | 16/16 | 320 | 269 | 52 | 226/256 |

Conclusao atual: os blocos sao muito provaveis como dados graficos/tile-like. A diferenca entre 4bpp e 8bpp ainda nao esta resolvida; precisamos localizar paletas ou contexto de carregamento de VRAM antes de classificar.

## Paletas candidatas

O scanner bruto de paletas e ruidoso se aceitar qualquer sequencia `u16`. Usando `require-zero-first=1`, surgem candidatos mais plausiveis perto dos blocos LZ77:

| Offset | Endereco | Cores | Unicas | Zero colors | High-bit set | Average RGB | Observacao |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| `0x0CCCE2` | `0x080CCCE2` | 16 | 16 | 1 | 0 | `174,126,87` | imediatamente antes do bloco `0x0CCD24` |
| `0x0CBEA2` | `0x080CBEA2` | 16 | 16 | 1 | 0 | `130,133,123` | candidato proximo da mesma regiao grafica |
| `0x0DC20C` | `0x080DC20C` | 16 | 16 | 1 | 0 | `54,83,164` | sequencia de paletas antes de `0x0DC5EC` |
| `0x0DC22C` | `0x080DC22C` | 16 | 16 | 1 | 0 | `55,62,149` | sequencia de paletas antes de `0x0DC5EC` |
| `0x0DC24C` | `0x080DC24C` | 16 | 16 | 1 | 0 | `43,69,148` | sequencia de paletas antes de `0x0DC5EC` |
| `0x0DC2EA` | `0x080DC2EA` | 16 | 16 | 1 | 0 | `187,114,58` | candidato antes de `0x0DC5EC` |

Conclusao atual: existem paletas BGR555 plausiveis na vizinhanca dos blocos LZ77. Isso torna a hipotese 4bpp mais forte para pelo menos parte desses dados, mas ainda precisamos ligar cada paleta a um bloco por referencias ou por contexto de carregamento.

## Referencias encontradas

Busca por ponteiros na ROM inteira encontrou referencias diretas aos blocos LZ77 em uma tabela perto de `0xB91588`.

Comandos:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" find-ptr 0x0CCD24 0x08000000 0x1000000 4
./build/fe_extract "Fire Emblem (USA, Australia).gba" find-ptr 0x0D0DAC 0x08000000 0x1000000 4
./build/fe_extract "Fire Emblem (USA, Australia).gba" find-ptr 0x0D4DD4 0x08000000 0x1000000 4
./build/fe_extract "Fire Emblem (USA, Australia).gba" find-ptr 0x0D8960 0x08000000 0x1000000 4
./build/fe_extract "Fire Emblem (USA, Australia).gba" find-ptr 0x0DC5EC 0x08000000 0x1000000 4
```

Resultados principais:

| Target | Referencias |
| --- | --- |
| `0x080CCD24` | `0x08B91588` |
| `0x080D0DAC` | `0x08B91594` |
| `0x080D4DD4` | `0x08B915A0`, `0x08B915AC` |
| `0x080D8960` | `0x08B915B8`, `0x08B915C4`, `0x08B915D0`, `0x08B915DC`, `0x08B915E8` |
| `0x080DC5EC` | `0x08B915F4` |

Trecho da tabela em `0xB91588`:

| Offset | Valor | Hipotese |
| --- | --- | --- |
| `0xB91588` | `0x080CCD24` | LZ77 graphics/tile-like block |
| `0xB9158C` | `0x080D07F8` | palette-like data, 16 cores, sem bit alto |
| `0xB91590` | `0x080D0CAC` | palette-like data, 16 cores, primeira cor zero |
| `0xB91594` | `0x080D0DAC` | LZ77 graphics/tile-like block |
| `0xB91598` | `0x080D4820` | palette-like data, 16 cores, sem bit alto |
| `0xB9159C` | `0x080D4CD4` | palette-like data, 16 cores, primeira cor zero |
| `0xB915A0` | `0x080D4DD4` | LZ77 graphics/tile-like block |

Conclusao atual: `0xB91588` e uma candidata forte a tabela de assets graficos. O padrao agrupa bloco LZ77, dados TSA/tilemap-like e dados de paleta.

Layout candidato medido com `asset-table`:

| Campo | Offset relativo | Tipo observado | Evidencia |
| --- | ---: | --- | --- |
| `slot0` | `+0x00` | ponteiro para GBA LZ77 | 80/80 entradas amostradas descompactam para `20480` bytes |
| `slot1` | `+0x04` | ponteiro para TSA/tilemap-like | os bytes parecem BGR555, mas o codigo passa esse slot para `0x0800043C` |
| `slot2` | `+0x08` | ponteiro para dados palette/attribute-like | os bytes parecem BGR555 e o codigo copia para `0x02022860 + offset` via `0x08001084` |

Resumo da amostra:

| Inicio | Entradas | LZ77 | BGR555-like | Non-ROM | Unclassified |
| --- | ---: | ---: | ---: | ---: | ---: |
| `0xB91588` | 80 | 80 | 160 | 0 | 0 |

Primeiras entradas no stride de 12 bytes:

| Entry | Offset | Slot0 | Slot1 | Slot2 |
| ---: | --- | --- | --- | --- |
| 0 | `0xB91588` | `0x080CCD24` LZ77, 20480 bytes | `0x080D07F8` TSA/tilemap candidate | `0x080D0CAC` palette candidate |
| 1 | `0xB91594` | `0x080D0DAC` LZ77, 20480 bytes | `0x080D4820` TSA/tilemap candidate | `0x080D4CD4` palette candidate |
| 2 | `0xB915A0` | `0x080D4DD4` LZ77, 20480 bytes | `0x080D82AC` TSA/tilemap candidate | `0x080D8760` palette candidate |
| 3 | `0xB915AC` | `0x080D4DD4` LZ77, 20480 bytes | `0x080D82AC` TSA/tilemap candidate | `0x080D8860` palette candidate |

Fluxo de argumentos observado em `thumb-window 0x00B820 40`:

| Codigo | Papel |
| --- | --- |
| `0x0800B822..0x0800B826` | calcula `entry_index * 12` |
| `0x0800B82A` | carrega `slot0` |
| `0x0800B83A..0x0800B83C` | passa `slot0` para `0x08013168`, o dispatcher de descompressao/copia |
| `0x0800B842..0x0800B846` | carrega `slot1` |
| `0x0800B840..0x0800B84C` | passa destino `0x02024460`, `slot1` e addend de screen-entry `0x8000` para `0x080C57B4` / `0x0800043C` |
| `0x0800B850..0x0800B854` | carrega `slot2` |
| `0x0800B856..0x0800B85C` | passa `slot2` para `0x08001084` com offset `0x100` e tamanho `0x100` |

Chamadas observadas de `slot2` para `0x08001084`:

| Caller | Source | Offset em `0x02022860` | Tamanho |
| --- | --- | ---: | ---: |
| `0x0800B85C` | `slot2` | `0x100` | `0x100` |
| `0x08010A18` | `slot2` | `0x100` | `word[obj+0x44] << 5` |
| `0x08010C38` | `slot2` | `0x000` | `word[obj+0x44] << 5` |

Flush observado do staging buffer:

| Codigo | Papel |
| --- | --- |
| `0x08001790..0x0800179A` | checa estado em torno de `0x03002870 + 0x68` antes do flush |
| `0x0800105C` | marca `0x0300000D = 1` depois de copiar para o staging buffer |
| `0x08001070` | limpa `0x0300000D = 0` |
| `0x0800179C` | carrega source `0x02022860` |
| `0x0800179E..0x080017A0` | constroi destino `0x05000000` |
| `0x080017A2..0x080017A6` | chama `CpuFastSet` |

Chamadas observadas de `slot1` para `0x0800043C`:

| Caller | Destino | Source | Addend de screen-entry |
| --- | --- | --- | --- |
| `0x0800B84C`, `0x0800B8D8` | `0x02024460` | `slot1` | `0x8000` |
| `0x080109FE` | `0x02024460` | `slot1` | `0x8000` |
| `0x08010C20` | `0x02023C60` | `slot1` | `0x0080` |

Conclusao revisada: a tabela `0x08B91588` muito provavelmente usa entradas de 12 bytes com `slot0 = graphics LZ77`, `slot1 = TSA/tilemap-like` e `slot2 = palette/attribute-like staged data`. O terceiro argumento de `0x0800043C` parece ser um addend de screen-entry BG: `0x0080` funciona como base de tile index, enquanto `0x8000` cai nos bits altos de atributo/paleta. O buffer `0x02022860` tem pelo menos um caminho confirmado para PALRAM (`0x05000000`) via `CpuFastSet`, embora o buffer inteiro ainda tenha outros consumidores.

## Rotinas relacionadas

As notas detalhadas de rotinas ficam em `docs/routines.md`.

Resumo atual:

| Endereco | Nome de trabalho | Confianca | Evidencia curta |
| --- | --- | --- | --- |
| `0x08013168` | `dispatch_decompress_or_copy` | alta | usa tabela `0x08B928BC` com wrappers BIOS de descompressao |
| `0x0800043C` | `apply_tsa_with_screen_entry_addend` | alta | le dimensoes, percorre `ldrh`, soma addend de screen-entry e escreve `strh` |
| `0x08001084` | `copy_to_ewram_02022860` | media-alta | copia para `0x02022860 + offset`, chama `CpuSet`/`CpuFastSet` e marca `0x0300000D` |
| `0x0800179C` | `flush_palette_staging_to_palram` | alta | copia `0x02022860` para `0x05000000` via `CpuFastSet` |
| `0x08001398` | `read_runtime_state_bits` | baixa-media | calcula bits/estado e aparece no fluxo grafico |

Wrappers BIOS confirmados por `thumb-window 0x0BFA00 24`:

| Wrapper | BIOS |
| --- | --- |
| `0x080BFA0C` | `CpuFastSet` |
| `0x080BFA10` | `CpuSet` |
| `0x080BFA20` | `HuffUnComp` |
| `0x080BFA24` | `LZ77UnCompVram` |
| `0x080BFA28` | `LZ77UnCompWram` |
| `0x080BFA38` | `RLUnCompVram` |
| `0x080BFA3C` | `RLUnCompWram` |

Referencias ao inicio da tabela candidata `0x08B91588`:

| Referencia | Endereco |
| --- | --- |
| `0x00B874` | `0x0800B874` |
| `0x00B900` | `0x0800B900` |
| `0x010A20` | `0x08010A20` |
| `0x010C40` | `0x08010C40` |

Essas referencias devem ser investigadas para entender a rotina que escolhe/carrega os assets.

Inspecao Thumb:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x00B820 48
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x00B8A0 48
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x0109C0 48
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x010BE0 48
```

Literais resolvidos:

| Instrucao | Registrador | Literal pool | Valor carregado | Classificacao |
| --- | --- | --- | --- | --- |
| `0x0800B820` | `r5` | `0x0800B874` | `0x08B91588` | ponteiro ROM para tabela |
| `0x0800B8AC` | `r5` | `0x0800B900` | `0x08B91588` | ponteiro ROM para tabela |
| `0x080109D6` | `r4` | `0x08010A20` | `0x08B91588` | ponteiro ROM para tabela |
| `0x08010BFA` | `r4` | `0x08010C40` | `0x08B91588` | ponteiro ROM para tabela |
| `0x080109E4` | `r1` | `0x08010A24` | `0x06008000` | VRAM |
| `0x08010C08` | `r1` | `0x08010C44` | `0x06001000` | VRAM |
| `0x0800B840` | `r0` | `0x0800B878` | `0x02024460` | EWRAM |
| `0x0800B866` | `r1` | `0x0800B87C` | `0x02022860` | EWRAM |

Chamadas longas resolvidas nas mesmas janelas:

| Caller | Target | Observacao |
| --- | --- | --- |
| `0x0800B82E`, `0x0800B8BA` | `0x08001398` | helper perto de acesso a IWRAM/estado do sistema |
| `0x0800B83C`, `0x0800B8C8`, `0x080109E6`, `0x08010C0A` | `0x08013168` | dispatcher de descompressao/copia via tabela `0x08B928BC` |
| `0x0800B84C`, `0x0800B8D8`, `0x080109FE`, `0x08010C20` | `0x080C57B4` | stub Thumb/ARM; entra em `BX PC` e desvia pelo bloco ARM em `0x080C57B8` |
| `0x0800B85C`, `0x0800B8E8`, `0x08010A18`, `0x08010C38` | `0x08001084` | copia/stage para `0x02022860 + offset` via `CpuSet`/`CpuFastSet` |
| `0x0800B862`, `0x0800B8EE` | `0x08000FFC` | helper perto do runtime inicial |

Inspecao ARM do stub:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" arm-window 0x0C57B8 8
```

Resultado relevante:

| Offset ARM | Palavra | Alvo | Observacao |
| --- | --- | --- | --- |
| `0x0C57B8` | `0xEAFCEB1F` | `0x0800043C` | branch ARM usado pelo stub chamado em `0x080C57B4` |
| `0x00043C` | `0xE92D00F0` | n/a | inicio de rotina ARM com salvamento de registradores |
| `0x000474` | `0x5AFFFFF8` | `0x0800045C` | loop interno |
| `0x000484` | `0x5AFFFFF3` | `0x08000458` | loop externo |
| `0x00048C` | `0xE12FFF1E` | n/a | retorno via `BX LR` |

Conclusao da inspecao:

- `0x00B874`, `0x00B900`, `0x010A20` e `0x010C40` ficam em literal pools, nao em instrucoes.
- As rotinas proximas carregam explicitamente `0x08B91588` via `ldr-literal`.
- As mesmas janelas contem chamadas longas (`F0xx/F7xx`) e constantes de EWRAM/VRAM, sugerindo copia/descompressao para RAM/VRAM.
- A chamada para `0x080C57B4` passa por um stub Thumb/ARM e cai em uma rotina ARM com loops de transferencia/copia em `0x0800043C`.
- Isso reforca que `0x08B91588` e uma tabela usada por rotinas de carregamento grafico.

Proximo passo: nomear os helpers com evidencias e inferir quais argumentos representam tiles, paletas, tilemap e destino VRAM.

## Proximos comandos uteis

Inspecionar uma tabela candidata:

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" ptr 0x008618 16
```

Inspecionar o destino do primeiro ponteiro retornado:

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" dump <endereco-ou-offset> 0x80
```

Comparar tabelas de tamanho parecido:

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" ptr 0x008618 8
./build/fe_dump "Fire Emblem (USA, Australia).gba" ptr 0x00A150 8
./build/fe_dump "Fire Emblem (USA, Australia).gba" ptr 0x083DAC 8
./build/fe_dump "Fire Emblem (USA, Australia).gba" ptr 0x088438 8
```
