# FastCARP

Solver heurístico para o **CARP** (Capacitated Arc Routing Problem): otimização de rotas em grafos onde cada arco tem demanda e os veículos têm capacidade limitada. O objetivo é servir todos os arcos obrigatórios exatamente uma vez, com o mínimo custo total, respeitando a capacidade por rota.

O algoritmo segue a abordagem **giant tour → distritos → merge/otimiza/separa** com limite de tempo, conforme a literatura (Wøhlk, Laporte, etc.). A capacidade é interpretada como **limite de demanda** por rota; o custo é usado como métrica de qualidade da solução.

---

## Conteúdo deste repositório

- **src/** — Código fonte C++ (loader, giant tour, distritos, corte, operadores de melhoria, orquestração e CLI).
- **tests/** — Testes unitários (Catch2) e fixtures (instâncias BEN).
- **Makefile** — Build do binário e dos testes.
- **README.md** — Esta documentação.

Os binários (`fastcarp`, `test_runner`) são gerados localmente e não são versionados (estão no `.gitignore`).

---

## Requisitos

- **C++17** (g++ ou clang++)
- **make**

---

## Build e testes

```bash
# Compilar o binário (gerado na raiz: fastcarp)
make fastcarp

# Executar todos os testes unitários
make test

# Limpar binários e objeto
make clean
```

Os testes usam [Catch2](https://github.com/catchorg/Catch2) (single header em `tests/catch2.hpp`).

---

## Uso (CLI)

Depois de compilar:

```text
./fastcarp <instance_file> <capacity> [--time T] [--alpha A] [--psi P]
```

| Argumento / opção | Descrição |
|------------------|-----------|
| `instance_file`  | Caminho para o ficheiro de instância CARP (formato BEN). |
| `capacity`       | Capacidade do veículo **W**: limite de **demanda** por rota (número > 0). |
| `--time T`       | Limite de tempo de execução em segundos. **Default: 0** (apenas solução inicial, sem loop de otimização). |
| `--alpha A`      | Parâmetro de segurança para cortes (CutLimit). Default: 1.0. |
| `--psi P`        | Número de iterações internas de otimização por distrito. Default: 5. |

**Exemplos:**

```bash
# Solução inicial apenas (sem limite de tempo)
./fastcarp tests/fixtures/small.ben 10

# Otimização até 60 segundos
./fastcarp tests/fixtures/verify.ben 8 --time 60

# Com parâmetros explícitos
./fastcarp instances/foo.ben 100 --time 30 --alpha 0.9 --psi 10
```

**Comportamento:**

- **Sucesso**: exit 0; solução em stdout (formato abaixo).
- **Ficheiro em falta ou inválido**: exit 1; mensagem em stderr.
- **Instância sem arcos obrigatórios**: exit 0; saída `cost: 0`, `routes: 0`.
- **Limite de tempo**: ao atingir `--time`, o programa imprime a **melhor solução factível** obtida até ao momento.

---

## Formato de entrada (BEN / CARPLIB)

Instâncias em formato texto, compatível com BEN/CARPLIB:

- **VERTICES** : número de nós  
- **CAPACIDAD** : capacidade do veículo (demanda máxima por rota)  
- **DEPOSITO** : nó depósito (1-based)  
- **LISTA_ARISTAS_REQ** : lista de arcos obrigatórios, um por linha  
  - Formato: `( i , j ) coste demanda`  
  - Opcional: sufixo **U** (ou **u** / **1**) na mesma linha indica arco **unidirecional** (só direção i→j). Sem sufixo = bidirecional. O solver não inverte segmentos que contenham arcos unidirecionais.  
  - `i`, `j` = nós (1-based); `coste` = custo do arco; `demanda` = unidades que contam para a capacidade  

**Exemplo** (`tests/fixtures/small.ben`):

```text
NOMBRE : small
VERTICES : 4
ARISTAS_REQ : 3
ARISTAS_NOREQ : 2
VEHICULOS : 1
CAPACIDAD : 10
TIPO_COSTES_ARISTAS : EXPLICITOS
LISTA_ARISTAS_REQ :
( 1 , 2 ) 5 3
( 2 , 3 ) 4 2
( 3 , 1 ) 6 4
DEPOSITO : 1
```

O loader ignora linhas que não consegue interpretar e faz trim de keywords. Escopo atual: instâncias pequenas (ex.: <500 arcos obrigatórios).

Em `tests/fixtures/` estão **gdb1.ben** e **gdb2.ben**, convertidas do conjunto GDB (Golden et al., 1983), úteis para depuração e validação (originais em [CARPLIB/Valência](https://www.uv.es/belengue/carp.html) e [HGS-CARP](https://github.com/vidalt/HGS-CARP/tree/master/Instances/CARP)).

---

## Formato de saída

Saída em texto estruturado, fácil de parsear por script:

```text
cost: <custo_total>
routes: <número_de_rotas>
route 1: demand <d1> cost <c1>
<arc_0> <arc_1> ...
route 2: demand <d2> cost <c2>
<arc_0> <arc_1> ...
...
```

- **cost**: soma dos custos de todas as rotas.  
- **routes**: número de rotas.  
- **route k**: cabeçalho com demanda total e custo da rota k; linha seguinte = sequência de **índices de arco** (0-based, na ordem em que aparecem no ficheiro), separados por espaço.

Cada rota corresponde a um veículo que **sai do depósito, percorre os arcos listados nessa ordem e volta ao depósito**. O depósito não aparece na lista de arcos; fica implícito no início e no fim de cada rota.

Os índices referem-se à ordem dos arcos em `LISTA_ARISTAS_REQ`. Solução vazia: `cost: 0`, `routes: 0`, sem blocos `route k`.

---

## Algoritmo (resumo)

1. **Carregar instância** (BEN) → grafo, arcos obrigatórios, demanda, depósito.  
2. **Giant tour**: construir um percurso que atravessa todos os arcos obrigatórios (componentes ligadas por caminhos de custo mínimo; balanceamento de graus; Hierholzer). Se o grafo for desconexo de forma irredutível, devolve tour vazio e mensagem em stderr.  
3. **Distritos**: particionar o giant tour em segmentos contíguos cuja demanda total não exceda **W** (parâmetro α no corte).  
4. **Cortar em rotas** (CutLimit): em cada distrito, cortar por demanda (não por custo) para obter rotas com demanda ≤ W.  
5. **Opcional (se `--time > 0`)**: loop até ao limite de tempo:
   - **Merge** de dois distritos (k1, k2).  
   - **Otimizar** o distrito mergeado: CutLimit → Paste → Switch → Shorten → Split (por demanda), repetido **ψ** vezes.  
   - **Separar** de novo em dois distritos; atualizar o giant tour e os índices dos distritos.  
   - Guardar a melhor solução (menor custo total) e avançar (k1, k2) ciclicamente.  

Ao atingir o limite de tempo, é impressa a melhor solução factível encontrada.

---

## Estrutura do projeto

```text
.
├── Makefile
├── README.md
├── src/              # Código fonte (ver secção "O que cada ficheiro faz")
├── tests/
│   ├── catch2.hpp
│   ├── fixtures/     # small.ben, verify.ben, gdb1.ben, gdb2.ben, small_oneway.ben
│   └── unit/         # Testes unitários
└── .gitignore
```

---

## O que cada ficheiro faz

Descrição, a alto nível, do papel de cada módulo em `src/`.

### Tipos e grafo

- **Types.hpp**  
  Estruturas: **GiantTour** (sequência de índices de arcos que cobre todos os obrigatórios), **District** (intervalo [start, end] no giant tour + demanda total), **Route** (sequência de arcos de uma rota, com demand e duration/custo).

- **Digraph.hpp**  
  **Arc** (from, to, cost, demand, required, oneWay) e **Digraph** (n, arcs, outAdj). Grafo direcionado com lista de arcos e listas de adjacência.

### Entrada

- **InstanceLoader.hpp / InstanceLoader.cpp**  
  Carrega instância CARP a partir de ficheiro BEN/CARPLIB: keywords (VERTICES, CAPACIDAD, DEPOSITO, LISTA_ARISTAS_REQ), arcos `( i , j ) coste demanda` (e sufixo opcional U para unidirecional). Preenche o Digraph e devolve depósito e capacidade. Em falha escreve em stderr e retorna false.

### Orquestração e CLI

- **main.cpp**  
  Parse dos argumentos (ficheiro, capacidade, --time, --alpha, --psi). Instancia FastCARP, chama run() e imprime a melhor solução no formato estruturado. Trata erros de uso e ficheiro inválido.

- **FastCarp.hpp / FastCarp.cpp**  
  Orquestra o algoritmo: carregar instância, criar giant tour, criar distritos, solução inicial com CutLimit; se --time > 0, loop de merge → optimise → separate, atualizando a melhor solução até ao limite de tempo. Expõe getBestRoutes() e getBestCost() para o main imprimir.

### Giant tour e distritos

- **CreateGiantTour.hpp / CreateGiantTour.cpp**  
  Constrói o **giant tour**: componentes conexas só com arcos obrigatórios; se várias, liga com caminhos de custo mínimo (Dijkstra); balanceia graus e corre **Hierholzer**. Devolve um GiantTour (vector de índices de arcos).

- **CreateDistricts.hpp / CreateDistricts.cpp**  
  Particiona o giant tour em **distritos** (segmentos contíguos) por demanda; cortes quando a demanda acumulada atinge beta*W; opcionalmente funde os dois últimos se o último for pequeno.

### Corte em rotas

- **CutLimit.hpp / CutLimit.cpp**  
  Dado um GiantTour e um District, corta esse segmento em **rotas** que respeitam a capacidade W (por demanda), com margem de segurança α. Devolve um vector de Route.

### Operadores de melhoria

- **Paste.hpp / Paste.cpp**  
  Concatena um vector de Route numa única lista (GiantTour). Usado para recompor o giant tour a partir das rotas de um distrito.

- **Switch.hpp / Switch.cpp**  
  Operador **Switch**: procura um arco que apareça duas vezes no tour; entre as duas ocorrências inverte o segmento. Não aplica inversão se o segmento contiver arco unidirecional (oneWay). Retorna true se aplicou uma inversão, false caso contrário.

- **Shorten.hpp / Shorten.cpp**  
  Operador **Shorten**: preserva a sequência de arcos (cópia in-place). Pode ser estendido para encurtar caminhos.

- **Split.hpp / Split.cpp**  
  Classe **Split**: dada uma Route e capacidade W, corta em várias rotas por **demanda**; cada rota devolvida tem demand e duration corretos. Usado no loop de otimização após Paste/Switch/Shorten.

- **MergeDistricts.hpp / MergeDistricts.cpp**  
  Função **merge(d1, d2)**: devolve um District com start = d1.start, end = d2.end, demand = d1.demand + d2.demand.

- **SeparateDistrict.hpp / SeparateDistrict.cpp**  
  Função **separate(d)**: dado um distrito [start, end], calcula o ponto médio e devolve dois distritos. Usado após optimizar para voltar a ter dois distritos.

- **OptimiseDistricts.hpp / OptimiseDistricts.cpp**  
  Loop de otimização sobre um distrito: **ψ** iterações de CutLimit → Paste → Switch → Shorten → Split por demanda. Devolve o vector de rotas optimizado.

---

## Testes

- **make test** compila e executa todos os testes em `tests/unit/`.  
- Incluem: Digraph, InstanceLoader, CreateGiantTour, CreateDistricts, CutLimit, Paste, Switch (incluindo caso unidirecional), Shorten, Split, MergeDistricts, SeparateDistrict; testes de **factibilidade** em verify.ben e gdb1.ben (demanda ≤ capacidade, cobertura exatamente uma vez).

Para validar manualmente:

```bash
./fastcarp tests/fixtures/verify.ben 8 --time 5
./fastcarp tests/fixtures/gdb1.ben 5 --time 5
```

---

## Validação dos resultados

Para garantir que o algoritmo não tem bugs de contagem:

1. **Limitante inferior**  
   O custo total de qualquer solução factível deve ser **≥** soma dos custos de todos os arcos obrigatórios. Os testes em `test_verify_algorithm.cpp` verificam isso (ex.: gdb1: 252).

2. **Cobertura exatamente uma vez**  
   Cada arco obrigatório deve aparecer em **exatamente uma** rota. Os testes de factibilidade conferem isso.

3. **Referência gdb1 (CARPLIB)**  
   COSTE_TOTAL_REQ = 252. Exemplo de solução na literatura (DIMACS): 316, 5 rotas. O solver heurístico obtém tipicamente ~398, 9 rotas — factível e acima do mínimo, como esperado.

4. **Consistência do custo**  
   A soma das duration de todas as rotas coincide com o cost total impresso.

5. **Resumo em duas instâncias**  

   | Instância | Limitante inf. | Referência / baseline | Resultado típico | Rotas |
   |-----------|----------------|------------------------|------------------|-------|
   | **gdb1**  | 252            | 316, 5 rotas (DIMACS)  | ~398             | 9     |
   | **gdb2**  | 291            | —                      | ~446             | 10    |

   Limitante superior é mais difícil de definir; quando existe (ex.: no ficheiro .dat), os testes podem verificar custo ≤ cota. O importante é: custo ≥ limitante inferior e cada arco obrigatório servido exatamente uma vez.
