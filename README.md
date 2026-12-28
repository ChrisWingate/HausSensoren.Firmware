# HausSensoren Firmware

Diese Firmware liest Klimadaten und optional Anwesenheit für einen einzelnen
Knoten. Die Sensor-Auswahl und die Node-ID werden beim Kompilieren über
PlatformIO-Umgebungen festgelegt.

## RS485-Requests

Eine Anfrage muss als einzelne Zeile gesendet werden:

```text
GET <node-id> <resource>
```

- Die Anfrage beginnt exakt mit `GET `.
- Nach der Node-ID muss ein Leerzeichen stehen.
- Mehrere Leerzeichen zwischen Node-ID und Resource sind erlaubt.
- Die Zeile muss mit `\r` oder `\n` beendet werden.
- Node-ID und Resource dürfen jeweils höchstens 31 Zeichen lang sein.
- Groß-/Kleinschreibung wird beachtet.

Für einen anderen Knoten wird keine Antwort gesendet. Eine unbekannte oder
unvollständige Resource erzeugt eine Fehlerantwort.

## Unterstützte Requests

### Klimadaten

```text
GET wohnzimmer climate
```

Antwort mit SCD41:

```json
{"node":"wohnzimmer","type":"climate","temperature_c":22.35,"humidity_pct":47.6,"co2_ppm":842}
```

Antwort mit SHT40, beispielsweise für die Küche:

```text
GET kueche climate
```

```json
{"node":"kueche","type":"climate","temperature_c":22.35,"humidity_pct":47.6}
```

Die Antwort enthält CO₂ nur, wenn der ausgewählte Sensor CO₂ liefern kann.

### Nur CO₂

```text
GET wohnzimmer climate.co2
```

```json
{"node":"wohnzimmer","type":"climate","co2_ppm":842}
```

Diese Resource ist nur für SCD41 verfügbar. Bei SHT40 lautet der Fehler:

```json
{"node":"wohnzimmer","type":"error","code":"field_unavailable"}
```

### Nur Temperatur

```text
GET wohnzimmer climate.temperature
```

```json
{"node":"wohnzimmer","type":"climate","temperature_c":22.35}
```

### Nur Luftfeuchtigkeit

```text
GET wohnzimmer climate.humidity
```

```json
{"node":"wohnzimmer","type":"climate","humidity_pct":47.6}
```

### Anwesenheit

```text
GET wohnzimmer presence
```

oder:

```text
GET wohnzimmer presence.detected
```

Beide Requests liefern dieselbe Antwort:

```json
{"node":"wohnzimmer","type":"presence","present":true}
```

Wenn keine Anwesenheit erkannt wird:

```json
{"node":"wohnzimmer","type":"presence","present":false}
```

### Sensor-Information

```text
GET wohnzimmer info
```

```json
{"node":"wohnzimmer","type":"info","sensor":"scd41","status":"ok"}
```

`sensor` ist entweder `scd41` oder `sht40`. `status` ist `ok`, wenn der
Klimasensor erfolgreich initialisiert wurde, sonst `error`.

## Fehlerantworten

Unbekannte oder ungültige Resources:

```json
{"node":"wohnzimmer","type":"error","code":"invalid_request"}
```

Wenn noch kein gültiger Klimawert vorliegt:

```json
{"node":"wohnzimmer","type":"error","code":"sensor_unavailable"}
```

Wenn der Anwesenheitssensor nicht verfügbar oder noch kein gültiger Wert
vorhanden ist:

```json
{"node":"wohnzimmer","type":"error","code":"presence_unavailable"}
```

Wenn die Antwort nicht in den vorgesehenen Ausgabepuffer passt:

```json
{"type":"error","code":"response_too_long"}
```

## Node-ID und Sensor-Auswahl

Die aktuell angelegten PlatformIO-Umgebungen sind:

| Umgebung | Node-ID | Klimasensor | Anwesenheit |
|---|---|---|---|
| `seeed_xiao_esp32s3_wohnzimmer` | `wohnzimmer` | SCD41 | ja |
| `seeed_xiao_esp32s3_schlafzimmer` | `schlafzimmer` | SCD41 | ja |
| `seeed_xiao_esp32s3_arbeitszimmer` | `arbeitszimmer` | SCD41 | ja |
| `seeed_xiao_esp32s3_kinderzimmer` | `kinderzimmer` | SCD41 | ja |
| `seeed_xiao_esp32s3_kueche` | `kueche` | SHT40 | ja |
| `seeed_xiao_esp32s3_bad` | `bad` | SHT40 | ja |
| `seeed_xiao_esp32s3_gang` | `gang` | SHT40 | ja |
| `seeed_xiao_esp32s3_flur` | `flur` | SHT40 | ja |
| `seeed_xiao_esp32s3_naehzimmer` | `naehzimmer` | SHT40 | ja |

Die Node-ID muss in jeder Request exakt so geschrieben werden. Für die
Nähzimmer-Umgebung ist deshalb `naehzimmer` die erwartete Node-ID.
