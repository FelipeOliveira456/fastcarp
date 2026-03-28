# FastCARP

Implementacao em C++17 de um solver heuristico para CARP (Capacitated Arc Routing Problem), com suporte a:

- arcos direcionados e nao direcionados;
- custo de travessia e custo de servico;
- capacidade por veiculo/rota;
- numero de veiculos (`#Vehicles`) nas instancias `.dat`;
- saida por veiculo em formato de tuplas `(from, to, T/S)`.

O fluxo principal segue a ideia da literatura FastCARP: **giant tour -> distritos -> otimizacao local -> separacao em rotas**.

---

## Estrutura do projeto

```text
.
├── Makefile
├── README.md
├── format.dat
├── instances/                  # instancias de entrada (.dat)
├── results/                    # saidas geradas pelo solver
├── scripts/
│   └── verify_results.py       # verificador de factibilidade dos resultados
├── src/                        # codigo C++
└── tests/
    ├── catch2.hpp
    ├── fixtures/
    └── unit/
```

---

## O que cada arquivo faz

### Arquivos raiz

- `Makefile`: compila binarios (`fastcarp`, `test_runner`) e roda testes.
- `format.dat`: exemplo/especificacao do formato de instancia esperado.
- `README.md`: esta documentacao.

### `src/` (codigo principal)

- `main.cpp`: CLI (`single instance` e `--batch`), escrita de resultados e relatorio.
- `FastCarp.hpp`, `FastCarp.cpp`: orquestracao do algoritmo, aplicacao de limites (`Capacity`, `#Vehicles`) e selecao da melhor solucao.
- `InstanceLoader.hpp`, `InstanceLoader.cpp`: parser de `.dat` (Name, Capacity, Depot, #Vehicles, secoes ReE/EDGE/ReA/ARC).
- `Digraph.hpp`: modelo de grafo e arcos.
- `Types.hpp`: tipos de dominio (`GiantTour`, `District`, `Route`, `RouteStep`).
- `CreateGiantTour.hpp`, `CreateGiantTour.cpp`: construcao da giant tour.
- `CreateDistricts.hpp`, `CreateDistricts.cpp`: cria distritos a partir da giant tour.
- `CutLimit.hpp`, `CutLimit.cpp`: split por capacidade.
- `OptimiseDistricts.hpp`, `OptimiseDistricts.cpp`: loop de melhoria local por distrito.
- `MergeDistricts.hpp`, `MergeDistricts.cpp`: merge de distritos adjacentes.
- `SeparateDistrict.hpp`, `SeparateDistrict.cpp`: separacao de distrito apos merge/otimizacao.
- `Paste.hpp`, `Paste.cpp`: concatenacao de rotas em tour.
- `Switch.hpp`, `Switch.cpp`: operador de inversao com respeito a arcos one-way.
- `Shorten.hpp`, `Shorten.cpp`: operador de encurtamento.
- `Split.hpp`, `Split.cpp`: split auxiliar de rotas.
- `RouteSerialization.hpp`, `RouteSerialization.cpp`: serializacao em tuplas `(u, v, T/S)` e validacao de factibilidade.
- `ReportGenerator.hpp`, `ReportGenerator.cpp`: gera relatorio consolidado no batch.
- `Preprocessing.hpp`, `GraphPreprocessing.hpp`, `GraphPreprocessing.cpp`, `Utils.hpp`: suporte auxiliar/preprocessamento.

### `tests/`

- `tests/unit/*.cpp`: testes unitarios por modulo.
- `tests/fixtures/*.dat`: instancias pequenas para teste.
- `tests/catch2.hpp`: header unico do Catch2.

### `scripts/`

- `scripts/verify_results.py`: verifica cada `results/lavras*.dat` contra `instances/lavras*.dat`.
  Ele checa:
  - numero de rotas = `#Vehicles` (quando definido),
  - cada rota comeca/termina no deposito,
  - capacidade por rota respeitada,
  - cada arco/aresta requerida e servida **uma e somente uma vez** no conjunto,
  - todas as travessias (`S` ou `T`) existem no grafo,
  - continuidade da caminhada em cada rota.

---

## Requisitos

- Linux/macOS com `bash`
- `g++` com suporte a C++17
- `make`
- `python3` (para o verificador)

---

## Build e execucao

### 1) Compilar

```bash
make fastcarp
```

### 2) Rodar uma instancia

```bash
./fastcarp <arquivo.dat> <capacity> [--time T] [--alpha A] [--psi P]
```

Exemplo:

```bash
./fastcarp instances/lavras06.dat 5400 --time 0
```

### 3) Rodar em lote (`instances/*.dat`)

```bash
./fastcarp --batch [--time T] [--alpha A] [--psi P]
```

Exemplo:

```bash
./fastcarp --batch --time 0
```

Esse comando gera/atualiza `results/lavrasXX.dat`.

---

## Parametros da CLI

- `--time T`: limite de tempo da otimizacao (segundos).
  - `--time 0`: usa construcao inicial + reparos/factibilidade (sem loop longo de melhoria).
- `--alpha A`: parametro do corte (`CutLimit`).
- `--psi P`: iteracoes internas de otimizacao por distrito.

No modo `--batch`, `Capacity` e `#Vehicles` sao lidos diretamente de cada instancia.

---

## Formato de entrada (`.dat`)

Campos importantes:

- `Capacity`: capacidade do veiculo.
- `#Vehicles`: numero de veiculos/rotas desejado.
- `Depot` ou `Depot Node`: deposito.
- secoes:
  - `ReE.`: arestas requeridas,
  - `EDGE`: arestas nao requeridas,
  - `ReA.`: arcos requeridos,
  - `ARC`: arcos nao requeridos.

Para arestas (`ReE`/`EDGE`), o loader cria duas direcoes (ida/volta).
Para arcos (`ReA`/`ARC`), respeita direcionalidade.

---

## Formato de saida (`results/lavrasXX.dat`)

Cabecalho:

```text
giant_tour_cost <valor>
initial_solution_cost <valor>
final_cost <valor>
cost <valor>
routes <N>
```

Depois, uma secao por veiculo/rota:

```text
vehicle 1: demand <d1> cost <c1>
(u1, v1, T/S), (u2, v2, T/S), ...

vehicle 2: demand <d2> cost <c2>
(u1, v1, T/S), (u2, v2, T/S), ...
```

Onde:

- `S` = servico (arco/aresta requerida servida);
- `T` = travessia;
- `demand` = soma das demandas servidas (`S`) naquela rota;
- cada rota comeca e termina no deposito;
- no conjunto das rotas, cada aresta/arco requerido deve ser servido exatamente uma vez.

---

## Factibilidade (regras atendidas)

A solucao valida deve satisfazer:

1. se `#Vehicles = N`, existem exatamente `N` rotas;
2. toda rota comeca e termina no deposito;
3. toda rota respeita `demand <= Capacity`;
4. cada aresta/arco requerido recebe `S` exatamente uma vez no total;
5. toda aresta/arco percorrido (`T` ou `S`) existe no grafo;
6. sequencia de tuplas e contigua (`to` anterior = `from` seguinte).

---

## Como verificar os resultados

### Verificador dedicado

```bash
python3 scripts/verify_results.py
```

Ele percorre `instances/lavras*.dat` e `results/lavras*.dat`, imprimindo:

- `[OK]` com demandas por rota, ou
- `[FAIL]` com os motivos da violacao.

### Testes unitarios

```bash
make test
```

ou, explicitamente:

```bash
make test_runner
./test_runner
```

---

## Fluxo recomendado de uso

1. Ajustar codigo.
2. `make fastcarp`
3. `./fastcarp --batch --time 0` (ou tempo maior)
4. `python3 scripts/verify_results.py`
5. `make test`

Se todos passarem, as saidas em `results/` estao consistentes com as regras de factibilidade.
