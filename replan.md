# Replan do proxecto: ferramenta de estatísticas

## 1. Obxectivo

Construír unha ferramenta que lea os contidos publicados en:

- `fsfe.org/events`;
- `fsfe.org/news`.

O programa debe xerar estatísticas por ano, serie, tag, país, cidade,
autor, idioma, tradución e tradutor cando esa información estea dispoñible.

O resultado debe distinguir entre:

- **contidos canónicos**, que se contan unha soa vez;
- **versións lingüísticas**, que se conservan e se poden contar aparte;
- **dimensións solapadas**, como tags e clasificacións derivadas das tags.

---

## 2. Decisións funcionais

### 2.1 Contidos e traducións

Un ficheiro representa unha versión lingüística dun contido.

Exemplo:

```text
event-20260101-en.xml
event-20260101-gl.xml
event-20260101-de.xml
```

Resultado:

```text
contidos canónicos: 1
versións: 3
traducións: 2
idiomas: en, gl, de
```

As traducións **non se eliminan**. Agrúpanse baixo a identidade canónica e
contabilízanse separadamente.

### 2.2 Noticias e tipos

`NEWS` **non terá un campo único `type`**.

As categorías das noticias están presentes nas súas tags e unha noticia pode
ter varias delas á vez:

```text
tags:
    news
    community
    podcast
```

Estas tags coñecidas funcionarán como dimensións de clasificación:

```text
newsletter
community
podcast
press_release
news
```

Unha noticia pode aparecer en varias clasificacións. Polo tanto:

```text
News: 1 item
    news: 1 item
    community: 1 item
    podcast: 1 item
```

O total continúa sendo:

```text
Total news: 1
```

A suma das clasificacións pode ser superior ao total porque son dimensións
solapadas.

Debe distinguirse entre:

- **tags de clasificación**, como `news` ou `podcast`;
- **tags temáticas**, que representan temas ou materias.

As clasificacións non deben duplicarse automaticamente como tags temáticas.

### 2.3 Eventos

Os eventos agrúpanse por:

```text
serie
    tag
        país
            cidade
```

A cidade móstrase por defecto e poderá desactivarse con:

```text
--no-city
```

Un evento con varias tags aparece en varias ramas, pero conta unha soa vez no
total global.

### 2.4 Campos ausentes

Os valores ausentes ou baleiros normalízanse a:

```text
unknown
```

As noticias sen clasificación coñecida deben aparecer en:

```text
unknown
```

As noticias sen tradución deben poder distinguirse de noticias cuxa
información de tradutor non está dispoñible.

---

## 3. Modelo de datos

### 3.1 Versión de contido

Crear unha representación común para a información da versión:

```text
CONTENT_VERSION
    canonical_id
    original_identifier
    language
    source_path
    date
    is_english
    parse_status
```

### 3.2 Evento

`EVENT` seguirá sendo opaco e conterá como mínimo:

```text
ano/data
serie
país
cidade
tags
identidade canónica
idioma
ruta de orixe
```

### 3.3 Noticia

`NEWS` seguirá sendo opaco e conterá como mínimo:

```text
ano/data
autor
tags
identidade canónica
idioma
ruta de orixe
tradutores, cando estean dispoñibles
```

Non conterá `news_type`.

### 3.4 Contidos canónicos

Crear estruturas de agrupación independentes dos vectores:

VEr como isto pode encaixar na strutura atual

```text
EVENT_CONTENT
    canonical_id
    canonical_event
    versions[]
    languages[]
    deduplication_status

NEWS_CONTENT
    canonical_id
    canonical_news
    versions[]
    languages[]
    translators[]
    deduplication_status
```

Os vectores poden conservar todas as versións lidas. A agregación traballará
cos contidos canónicos e consultará as versións para as métricas lingüísticas.

---

## 4. Identidade e normalización

### 4.1 Identidade canónica

Para nomes convencionais:

```text
event-20260101-en.xml -> event-20260101
event-20260101-gl.xml -> event-20260101
```

A identidade definitiva debe incluír contexto suficiente para evitar colisións
entre rutas ou anos:

```text
events/2026/event-20260101
news/2026/news-20260101
```

Se non existe versión inglesa:

1. usar unha clave estable derivada da ruta e do identificador;
2. marcar o contido como incompleto;
3. producir un diagnóstico explícito.

Debe producirse diagnóstico tamén para:

- identidade ausente;
- idioma ausente ou descoñecido;
- máis dunha versión inglesa;
- varias versións co mesmo idioma;
- colisións entre rutas.

### 4.2 Normalización

Para agrupar:

- eliminar espazos laterais;
- aplicar unha política consistente de maiúsculas/minúsculas;
- tratar valores baleiros como `unknown`;
- conservar o texto orixinal para presentación;
- facer que as claves de agrupación teñan ownership propio.

As claves normalizadas non deben apuntar a buffers temporais do lector.

---

## 5. Lectura e parsers

### Paso 1: descubrimento

1. Validar o directorio raíz.
2. Localizar:
   ```text
   <root>/fsfe.org/events/<year>
   <root>/fsfe.org/news/<year>
   ```
3. Percorrer os ficheiros.
4. Validar extensión e patrón do nome.
5. Extraer data, idioma e identificador.

### Paso 2: parseo

1. Parsear eventos e noticias en módulos independentes.
2. Extraer os campos específicos.
3. Extraer todas as tags sen converter unha noticia a un tipo único.
4. Gardar a ruta de orixe.
5. Devolver códigos de erro explícitos.

### Paso 3: inserción

1. Inserir todas as versións válidas nos vectores.
2. Construír ou actualizar o grupo canónico.
3. Asociar idioma e metadatos á versión.
4. Rexistrar diagnósticos sen facer fallar o proceso, salvo en `--strict`.

---

## 6. Agregación

Crear unha capa de agregación que non dependa da representación interna de
`EVENT`, `NEWS` nin dos vectores.

### 6.1 Métricas globais por ano

Para eventos e noticias:

```text
total de contidos canónicos
total de versións
total de traducións non inglesas
versións por idioma
```

### 6.2 Dimensións de eventos

```text
ano
serie
tag
país
cidade
```

As tags son dimensións solapadas.

### 6.3 Dimensións de noticias

```text
ano
clasificación derivada das tags
tag temática
autor
```

Unha noticia pode aparecer simultaneamente en varias clasificacións.

### 6.4 Idiomas

As métricas lingüísticas deben ser independentes das dimensións principais:

```text
Events: 10 items
Event versions: 24
Event translations: 14
Languages:
    English: 10
    Galician: 8
    German: 6
```

Os valores de idiomas representan versións, non contidos canónicos.

### 6.5 Tradutores

Os tradutores só se agregarán cando exista unha fonte fiable:

```text
Translator 1: 5 items
Translator 2: 3 items
```

Unha noticia conta unha soa vez por tradutor. Un tradutor repetido dentro do
mesmo contido non incrementa o contador dúas veces.

Se a fonte non permite extraer tradutores, debe mostrarse un diagnóstico claro
en vez de inventar datos.

---

## 7. Modelo interno da saída

Crear unha estrutura de informe común:

```text
REPORT
    years[]

YEAR_REPORT
    year
    event_totals
    event_languages
    event_dimensions
    news_totals
    news_languages
    news_classifications
    news_dimensions
    translators
    diagnostics
```

Os renderers non calcularán estatísticas. Só transformarán `REPORT` en:

- texto;
- JSON;
- CSV.

---

## 8. Saída humana

Formato previsto:

```text
Year 2026:

    Events: 10 items
        Event versions: 24
        Event translations: 14
        Languages:
            English: 10
            Galician: 8
            German: 6

        Series A: 6 items
            tag 1: 4 items
                Belgium: 3 items
                    Brussels: 2 items
                    Ghent: 1 item

    News: 20 items
        News versions: 42
        News translations: 22
        Languages:
            English: 20
            French: 12

        news: 12 items
            community: 4 items
            tag 1: 7 items
                Author 1: 4 items
                Author 2: 3 items

    Translators: 4 persons
        Translator 1: 5 items
        Translator 2: 3 items

    Total events: 10
    Total news: 20
```

As clasificacións de noticias son dimensións paralelas, non necesariamente
unha xerarquía obrigatoria dentro de `news`.

---

## 9. CLI

Manter e ampliar:

```text
-d, --directory DIR
-b, --begin DATE
-e, --end DATE
-E, --events
-N, --news
--series NAME
--no-city
--format FORMAT       text, json ou csv
-v, --verbose
--strict
--help
--version
```

Decisións:

- eventos e noticias por defecto;
- `--no-city` só afecta á presentación;
- `--series` poderá repetirse para seleccionar varias series;
- `--strict` converte diagnósticos de datos en erros fatais;
- as clasificacións por tags móstranse sempre na saída de texto;
- `unknown` é explícito e non se oculta.

---

## 10. Fases de implementación

### Fase 1 — Modelo e metadatos

1. Engadir idioma, identidade e ruta de orixe aos tipos.
2. Completar getters, setters, clonado e impresión.
3. Manter ownership documentado nos vectores.
4. Crear `CONTENT_VERSION` e estruturas canónicas.

### Fase 2 — Identidade e normalización

1. Implementar normalización de claves.
2. Implementar identidade a partir de nome e ruta.
3. Detectar versión inglesa, duplicados e casos incompletos.
4. Emitir diagnósticos estruturados.

### Fase 3 — Agrupación canónica

1. Agrupar versións por identidade.
2. Conservar todas as linguas.
3. Separar contido canónico de versión.
4. Garantir que os totais principais non contan traducións.

### Fase 4 — Agregación

1. Agregar por ano.
2. Agregar eventos por serie, tags, país e cidade.
3. Agregar noticias por tags de clasificación, tags temáticas e autor.
4. Agregar idiomas e traducións separadamente.
5. Engadir tradutores cando haxa fonte fiable.

### Fase 5 — Saída

1. Construír o modelo `REPORT`.
2. Implementar renderer de texto.
3. Implementar `--no-city`.
4. Implementar JSON.
5. Implementar CSV.
6. Garantir que todos os formatos usan o mesmo `REPORT`.

### Fase 6 — CLI e integración

1. Integrar lector, agrupación, agregación e renderer.
2. Engadir filtros.
3. Manter compatibilidade coas opcións existentes.
4. Definir códigos de saída.
5. Eliminar progresivamente a saída legacy.

### Fase 7 — Calidade e documentación

1. Tests unitarios das estruturas.
2. Tests de normalización e identidade.
3. Tests de agrupación de versións.
4. Tests de tags múltiples e clasificacións múltiples.
5. Tests de métricas lingüísticas.
6. Tests de saída text, JSON e CSV.
7. Actualizar README e formato de entrada.
8. Documentar solapamento de tags e clasificacións.

---

## 11. Criterios de aceptación

O sistema estará listo cando:

- conte contidos canónicos unha soa vez;
- conserve e conte as versións lingüísticas;
- mostre idiomas e traducións separadamente;
- permita varias tags por evento ou noticia;
- permita varias clasificacións derivadas das tags dunha mesma noticia;
- non use un campo único `type` para `NEWS`;
- agrupe eventos por serie, tag, país e cidade;
- agrupe noticias por clasificación, tag temática e autor;
- mostre `unknown` cando falten datos;
- permita `--no-city`;
- produza texto, JSON e CSV desde o mesmo modelo interno;
- rexistre identidades ambiguas e ficheiros inválidos;
- non aborte desde as librerías por erros de datos ou memoria.

