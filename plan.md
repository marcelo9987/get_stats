# Plan do proxecto: ferramenta de estatísticas

## 1. Obxectivo

Construír unha ferramenta que lea os contidos publicados en:

- `fsfe.org/events`
- `fsfe.org/news`

e xere estatísticas por ano, categorías, tags, series, país, cidade, autor e tradutor.

O resultado debe permitir coñecer non só cantos ficheiros existen, senón cantos contidos reais representan, evitando contar varias veces as traducións dun mesmo contido.

O scope desta fase é **total**: inclúe estruturas de datos, lectura dos ficheiros, procesamento, deduplicación, agrupación, saída, CLI, tests, documentación e eliminación progresiva da lóxica legacy que quede substituída.

---

## 2. User stories e requisitos funcionais

### 2.1 Eventos

#### Filtrar por conferencia ou serie

Como usuario, quero ver o número de eventos filtrado por conferencia ou serie para evitar que unha conferencia ou serie se conte de forma incorrecta e poder analizar unha colección concreta.

O sistema debe:

- identificar a serie/conferencia de cada evento;
- permitir filtrar por unha serie;
- mostrar a serie na saída agrupada;
- tratar as series ausentes como `unknown` ou equivalente documentado;
- non fusionar automaticamente series distintas só porque teñan nomes parecidos.

#### Agrupar por país

Como usuario, quero ver os eventos agrupados por país para obter máis detalle xeográfico.

O sistema debe:

- agrupar os eventos polo campo `country`;
- normalizar o valor antes de agrupar;
- mostrar o total de cada país;
- incluír os eventos sen país nun grupo explícito `unknown`.

#### Agrupar por cidade

Como usuario, quero ver os eventos agrupados por cidade para obter máis detalle.

**Decisión inicial:** a cidade estará incluída por defecto na saída xerárquica, despois do país:

```text
serie
  país
    cidade
```

Debe existir unha opción para desactivar este nivel se a saída é demasiado detallada:

```text
--no-city
```

#### Agrupar por tags

Como usuario, quero ver os eventos agrupados por todas as súas tags para analizar os temas tratados.

O sistema debe:

- contar un evento dentro de cada tag que lle corresponda;
- evitar contar dúas veces o mesmo evento se a mesma tag aparece repetida;
- mostrar eventos sen tags nun grupo `untagged`;
- documentar que a suma das tags pode ser superior ao total global porque un evento pode ter varias tags.

#### Deduplicación das traducións

Como usuario, quero que os eventos se conten unha soa vez a través da súa versión inglesa para que as traducións non inflen os totais.

O sistema debe:

- recoñecer a versión inglesa;
- usar a versión inglesa como identidade canónica do evento;
- contar unha única unidade por evento e país;
- ignorar as traducións para o total principal;
- conservar a información de idiomas para futuras estatísticas, se está dispoñible;
- producir un aviso ou erro explícito cando non poida determinar a identidade canónica.

Se un evento non ten versión inglesa, a regra provisional será usar unha clave estable derivada do nome/ruta do evento e rexistralo como caso incompleto para revisión.

---

### 2.2 Noticias

#### Agrupar por tipo de contido

Como usuario, quero ver as noticias agrupadas por tipo para obter unha visión máis detallada.

Os tipos soportados inicialmente serán:

- `newsletter`
- `community`
- `podcast`
- `press_release`
- `news`

O sistema debe:

- identificar o tipo a partir da ruta, metadatos ou convención do ficheiro;
- permitir engadir novos tipos sen modificar toda a lóxica de agregación;
- colocar os tipos descoñecidos en `unknown`;
- mostrar o total por tipo.

#### Agrupar por autor

Como usuario, quero ver as noticias agrupadas por autor para saber cantos artigos publicou cada persoa por ano.

O sistema debe:

- agrupar por autor normalizado;
- permitir consultar os totais por ano;
- colocar noticias sen autor en `unknown`;
- non contar unha mesma noticia varias veces polas súas traducións.

#### Agrupar por tradutor

Como usuario, quero ver as noticias agrupadas por tradutor para saber cantos artigos traduciu cada persoa por ano.

O sistema debe:

- contar unha noticia unha soa vez por tradutor;
- ignorar tradutores repetidos no mesmo contido;
- colocar noticias sen tradutor nun grupo `untranslated` ou `unknown`, segundo o contexto;
- distinguir entre “número de noticias traducidas” e “número de idiomas de tradución”.

---

## 3. Modelo de saída

### 3.1 Saída humana por defecto

O formato por defecto seguirá esta xerarquía:

```text
Year 2026:

    Events: 10 items
        Series A: 6 items
            tag 1: 4 items
                Belgium: 3 items
                    Brussels: 2 items
                    Ghent: 1 item
                France: 1 item
                    Paris: 1 item
            tag 2: 3 items
                Belgium: 3 items
                    Brussels: 3 items

    News: 20 items
        news: 12 items
            tag 1: 7 items
                Author 1: 4 items
                Author 2: 3 items
        press_release: 8 items
            tag 2: 8 items
                Author 1: 8 items

    Translators: 4 persons
        Translator 1: 5 items
        Translator 2: 3 items

    Total events: 10
    Total news: 20
```

### 3.2 Regras dos totais

- `Total events` conta entidades de evento deduplicadas, non ficheiros nin traducións.
- `Total news` conta entidades de noticia deduplicadas.
- Os totais de tags, países e cidades son dimensións de análise e poden sumar máis ca o total global.
- Un evento con varias tags aparece en varias ramas de tags, pero só conta unha vez no total global.
- Unha noticia con varios tradutores pode aparecer unha vez por tradutor na sección de traducións.

### 3.3 Formatos adicionais

Despois do formato humano, engadiranse:

- `--format=text` — formato humano por defecto;
- `--format=json` — saída para scripts e integracións;
- `--format=csv` — saída tabular para follas de cálculo.

O modelo interno de estatísticas non debe depender do formato de saída.

---

## 4. Modelo de datos

### 4.1 `EVENT`

`EVENT` será un tipo opaco e conterá como mínimo:

- ano;
- serie/conferencia;
- país;
- cidade;
- tags;
- identidade canónica;
- idioma;
- ruta de orixe.

Debe manterse a separación entre:

- datos do contido;
- metadatos de lectura;
- claves calculadas para deduplicación.

### 4.2 `NEWS`

`NEWS` será un tipo opaco e conterá como mínimo:

- ano;
- tipo de contido;
- autor;
- tradutores;
- tags;
- identidade canónica;
- idioma;
- ruta de orixe.

### 4.3 Coleccións

Manteranse vectores específicos:

- `EVENT_VECTOR`;
- `NEWS_VECTOR`.

Ambos deben:

- almacenar punteiros a tipos opacos;
- facer copia profunda ao inserir;
- ser propietarios dos elementos almacenados;
- permitir acceso non propietario por índice;
- permitir clonación independente;
- devolver erros sen chamar a `exit`.

### 4.4 Índices e agrupacións

Para non acoplar a agregación á implementación dos vectores, crearase unha capa de índices/contadores capaz de agrupar por:

- ano;
- serie;
- tipo;
- tag;
- país;
- cidade;
- autor;
- tradutor.

As claves normalizadas deberán ter ownership claro e non depender de punteiros a buffers temporais.

---

## 5. Normalización e identidade

### 5.1 Normalización

Antes de agrupar, os valores textuais deben:

- eliminar espazos laterais;
- aplicar a política definida para maiúsculas/minúsculas;
- tratar valores baleiros como `unknown`;
- conservar o valor orixinal para presentación cando sexa necesario;
- evitar que dúas grafías equivalentes creen grupos diferentes.

### 5.2 Identidade canónica

Cada contido debe ter:

- unha clave estable;
- un idioma;
- unha ruta de orixe;
- información suficiente para localizar a versión inglesa;
- estado de deduplicación.

O algoritmo debe ser determinista e probarse con:

- varias traducións;
- ausencia da versión inglesa;
- nomes duplicados en directorios distintos;
- ficheiros incompletos;
- versións inglesas e non inglesas do mesmo contido.

---

## 6. Lectura dos ficheiros

### Pasos

1. Validar o directorio raíz recibido.
2. Localizar:

   ```text
   <root>/fsfe.org/events
   <root>/fsfe.org/news
   ```

3. Percorrer anos e ficheiros dentro das dúas árbores.
4. Extraer:
   - data/ano;
   - idioma;
   - tipo;
   - identidade canónica;
   - serie, país, cidade e tags dos eventos;
   - autor, tradutores e tags das noticias.
5. Ignorar ficheiros que non cumpran o patrón documentado.
6. Rexistrar os ficheiros inválidos cun diagnóstico explícito.
7. Inserir os elementos válidos nos vectores correspondentes.
8. Deduplicar antes de calcular os totais.

### Criterios de aceptación

- Os ficheiros válidos son procesados unha soa vez.
- Os ficheiros inválidos non provocan un crash nin se converten silenciosamente en datos válidos.
- Os erros de lectura indican ruta e motivo.
- O procesamento pode operar con eventos e noticias de forma independente.

---

## 7. CLI

### Opcións obrigatorias

```text
-d, --directory DIR       Raíz do checkout do sitio web
-b, --begin DATE          Data inicial
-e, --end DATE            Data final
```

### Opcións de contido

```text
-E, --events              Procesar eventos
-N, --news                Procesar noticias
--series NAME             Filtrar eventos por serie
--no-city                 Non mostrar o nivel cidade
--type TYPE               Filtrar noticias por tipo
```

### Opcións de saída

```text
--format FORMAT           text, json ou csv
-v, --verbose             Mostrar diagnósticos
--strict                  Fallar ante datos inválidos
--help                    Mostrar axuda
--version                 Mostrar versión
```

Comportamentos que deben quedar decididos e documentados:

- por defecto procesar ambos tipos ou manter a compatibilidade actual;
- se `--series` acepta unha ou varias series;
- se os erros de ficheiros inválidos son fatais só con `--strict`;
- se a cidade se mostra por defecto. A proposta inicial é **si**.

---

## 8. Fases de implementación

### Fase 0 — Acordar o contrato funcional

1. Validar as user stories.
2. Confirmar as regras de deduplicación.
3. Confirmar os tipos de noticia.
4. Confirmar a saída por defecto e o comportamento de cidade.
5. Fixar exemplos reais de nomes e estruturas de ficheiros.

### Fase 1 — Estruturas de datos

1. Manter `EVENT` e `NEWS` opacos.
2. Completar getters, setters, clonado e impresión.
3. Manter `EVENT_VECTOR` e `NEWS_VECTOR`.
4. Engadir identidade, idioma e metadatos de orixe.
5. Crear estruturas para claves normalizadas e contadores agrupados.
6. Documentar ownership nos headers.

### Fase 2 — Parser e lector

1. Separar descubrimento de ficheiros, extracción de metadatos e creación de tipos.
2. Implementar un parser independente para eventos.
3. Implementar un parser independente para noticias.
4. Definir erros de parseo.
5. Engadir fixtures pequenas representativas.

### Fase 3 — Deduplicación

1. Definir a identidade canónica.
2. Detectar versión inglesa.
3. Agrupar traducións por identidade.
4. Contar só a unidade canónica nos totais.
5. Manter diagnósticos para casos ambiguos.
6. Probar eventos e noticias con varias traducións.

### Fase 4 — Agregación

1. Implementar contadores por ano.
2. Engadir agrupación de eventos por serie.
3. Engadir tags, país e cidade.
4. Engadir tipos, tags e autores para noticias.
5. Engadir contadores de tradutores.
6. Separar totais globais de dimensións que poden solaparse.

### Fase 5 — Saída

1. Implementar saída humana xerárquica.
2. Implementar `--no-city`.
3. Implementar filtros de serie e tipo.
4. Engadir saída JSON.
5. Engadir saída CSV.
6. Testar que as tres saídas representan os mesmos datos.

### Fase 6 — CLI e integración

1. Integrar o lector co executable.
2. Manter o modo simulado mentres non existan fixtures suficientes.
3. Substituír progresivamente a lóxica legacy.
4. Manter compatibilidade coas opcións existentes cando non haxa conflito.
5. Engadir erros de usuario claros e códigos de saída consistentes.

### Fase 7 — Tests e calidade

1. Tests unitarios de `EVENT`, `NEWS` e os dous vectores.
2. Tests de normalización.
3. Tests de parser con ficheiros válidos e inválidos.
4. Tests de deduplicación.
5. Tests de agrupación.
6. Tests de saída text, JSON e CSV.
7. Tests de CLI.
8. CTest en build normal.
9. AddressSanitizer e UndefinedBehaviorSanitizer.
10. Tests de regresión sobre o resultado legacy coñecido.

### Fase 8 — Documentación e limpeza

1. Actualizar `README.md`.
2. Documentar formato de entrada.
3. Documentar as regras de identidade e deduplicación.
4. Documentar as regras de totais e solapamento por tags.
5. Documentar os formatos de saída.
6. Eliminar APIs legacy sen consumidores.
7. Eliminar demos temporais cando existan fixtures reais.

---

## 9. Plan de tests

### Estruturas

- creación, limpeza e destrución;
- setters e getters;
- copias profundas;
- listas baleiras;
- índices inválidos;
- erros de memoria;
- ownership dos vectores;
- capacidade inicial cero;
- crecemento dos vectores;
- destrución sen double-free.

### Deduplicación

- evento inglés + varias traducións;
- noticia inglesa + varias traducións;
- contido sen inglés;
- dúas rutas con nomes iguais;
- idioma descoñecido;
- identidade ausente ou ambigua.

### Agregación

- varios anos;
- varias series;
- varios países e cidades;
- varias tags por contido;
- tags repetidas;
- varios autores;
- varios tradutores;
- tipos descoñecidos;
- campos ausentes.

### Saída

- total global correcto;
- xerarquía correcta;
- cidades activadas por defecto;
- `--no-city`;
- filtros;
- JSON válido;
- CSV con cabeceiras consistentes;
- valores `unknown` visibles e non silenciosos.

---

## 10. Criterios globais de aceptación

O proxecto considerarase listo cando:

- procese as carpetas `fsfe.org/events` e `fsfe.org/news`;
- conte entidades canónicas, non ficheiros de tradución;
- permita as agrupacións definidas nas user stories;
- mostre eventos por serie, tag, país e cidade;
- mostre noticias por tipo, tag, autor e tradutor;
- produza totais globais coherentes;
- permita desactivar a cidade;
- teña saída humana e formatos para máquinas;
- non dependa da representación interna dos tipos;
- non aborte por erros de datos ou memoria;
- teña tests unitarios, integración e regresión;
- pase build, CTest e sanitizers;
- teña documentación suficiente para reproducir o procesamento.

## 11. Decisións pendentes para revisión

Estas decisións deben confirmarse antes de pechar o parser:

1. A saída por defecto debe incluír cidade? A proposta deste plan é **si**.
2. O programa debe procesar eventos e noticias por defecto, ou manter `news` como comportamento inicial?
3. Como se identifica exactamente a versión inglesa nos nomes de ficheiro?
4. Cal é a identidade estable dun contido sen versión inglesa?
5. Os ficheiros inválidos deben ser avisos ou erros fatais?
6. Os tipos de noticias extraeranse da ruta, do front matter ou doutra convención?
7. Os totais por tag deben aparecer sempre, sabendo que poden solaparse?
8. A agrupación por serie debe ser unha dimensión por defecto ou só estar dispoñible mediante filtro?

Estas cuestións non bloquean a implementación das estruturas de datos, pero si deben resolverse antes de dar por finalizado o lector e a agregación.
