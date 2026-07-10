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
