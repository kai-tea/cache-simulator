# Projektbericht: Memory Cache in SystemC

## 1. Einleitung und Aufgabenstellung

Im Rahmen dieses Rechnerarchitektur Grundlagenpraktikums bestand unsere Aufgabe darin, ein mehrstufiges und inklusives Memory-Cachesystem in SystemC zu implementieren.  Das System sollte Lese- und Schreibzugriffe verarbeiten und sowohl direct-mapped als auch fully-associative Mapping ermöglichen. Zusätzlich war eine Write-Through-Strategie umzusetzen, bei der Schreibzugriffe direkt bis zum Hauptspeicher weitergeleitet werden. Cache Misses mussten korrekt behandelt und mit realistischen Latenzen simuliert werden. Ein C17-basiertes Rahmenprogramm sollte Konfigurationen über CLI-Parameter ermöglichen und Speicherzugriffe aus Tracefiles testen. Unser Ziel war es, ein testbares Cache-Modul mit möglichst realitätsnaher Funktionalität zu entwickeln. Bevor wir mit der Umsetzung beginnen konnten, mussten wir uns zunächst eingehend mit der Funktionsweise moderner Cachesysteme beschäftigen.

## 2. Literaturrecherche

Warum Caches überhaupt notwendig sind und wie sind sie aufgebaut? 

Caches sind ein zentraler Bestandteil moderner Rechnerarchitekturen. Häufige Datenübertragungen zwischen CPU und Hauptspeicher führen aufgrund begrenzter Bandbreite zu erheblichen Zeitverlusten. Um diesen Engpass, auch “Flaschenhals des Hauptspeichers”, zu überbrücken, speichern Caches häufig benötigte Daten in einem schnelleren Zwischenspeicher. Caches sind kleine Speicherbereiche, welche zwischen dem Hauptspeicher und der CPU liegen. Moderne Prozessoren nutzen typischerweise mehrere **Cache-Level** (z. B. L1, L2, L3), wobei der L1-Cache am schnellsten, aber auch am kleinsten ist. Bei Speicherzugriffe wird zuerst der L1 Cache überprüft, wenn die Daten hier nicht gefunden werden, wird in den nächsten Leveln gesucht. Bleibt auch hier die Suche erfolglos, müssen die Daten vom Hauptspeicher geholt werden, dies ist am zeitaufwendigsten und man spricht von einem **Cache Miss**. Wir haben uns für drei Level entschieden, da in modernen Mehrkernprozessoren eine dreistufige Cache-Hierarchie (L1–L3) der Industriestandard ist, wie beispielsweise in den Intel 64 and IA-32 Architectures.

## 2.1 Aufbau von Caches: Cache-Größen, Cachezeilen und Latenzen

Caches sind in sogenannte **Cachezeilen** (kleine Speicherblöcke) unterteilt, die meist. 32 oder 64 Byte groß sind.  Die **Latenz** bezeichnet die Verzögerung zwischen dem Start einer Operation und dem Moment, in dem das Ergebnis verfügbar ist. Je höher die Cache-Ebene, desto größer die Latenz.

In modernen CPUs (z. B. Intel Core oder AMD Ryzen) gelten in etwa folgende typische Größen und Zugriffszeiten:

| Cache-Level | Größe            | Zugriffslatenz (Zyklen)  | 
|-------------|------------------|--------------------------|
| L1-Cache    | 32–64 KB         | 1–5 Taktzyklen           | 
| L2-Cache    | 256 KB – 1 MB    | 4–15 Taktzyklen          | 
| L3-Cache    | 4–64 MB          | 20–60 Taktzyklen         | 

Quelle: [Agner Fog – The microarchitecture of Intel, AMD and VIA CPUs](https://www.agner.org/optimize/microarchitecture.pdf)

## 2.2 Mapping-Strategien

Wo Daten im Cache gespeichert werden, hängt von der sogenannten **Mapping-Strategie** ab. 

- **Direct-Mapped**:  
  Hier wird jeder Speicherblock einer eindeutigen Cachezeile zugeordnet. Die Position ergibt sich aus der Adresse. Diese Strategie ist schnell und einfach umzusetzen, kann aber zu häufigen Konflikten führen, wenn verschiedene Speicherblöcke dieselbe Cachezeile belegen wollen.

- **Fully-Associative**:  
  In diesem Fall kann jeder Speicherblock in jede Cachezeile gelegt werden. Diese Flexibilität reduziert Konflikte, erfordert jedoch eine aufwendige Suche und eine **Replacement-Strategie**, um zu entscheiden, welche Cachezeile ersetzt wird, wenn der Cache voll ist.

## 2.3 Ersetzungsstrategien

Der effizienteste Algorithmus besteht darin, die Informationen zu verwerfen, die am längsten nicht mehr benötigt werden; dies ist als optimaler Algorithmus von Bélády bekannt. Da es im Allgemeinen (leider) unmöglich ist, vorherzusagen, wie lange in der Zukunft Informationen benötigt werden, ist dies in der Praxis nicht realisierbar.

Schauen wir uns nun einige reelle Ersetzungsstrategien an:

### LRU (Least Recently Used)

Die am häufigsten verwendete Strategie in modernen Systemen. Der am längsten nicht verwendete Cache-Eintrag wird ersetzt.  
**Annahme**: Daten, die lange nicht genutzt wurden, werden auch in naher Zukunft nicht gebraucht.

- **Pro**: Gute Ausnutzung zeitlicher Lokalität; weit verbreitet  
- **Contra**: Verwaltung ist aufwendig – vergangene Zugriffe müssen verfolgt werden

### LFU (Least Frequently Used)

Ersetzt den Cache-Block mit der **geringsten Zugriffshäufigkeit**.  
**Annahme**: Häufig genutzte Daten werden auch weiterhin benötigt.

- **Pro**: Gut bei regelmäßig benötigten Daten  
- **Contra**: Erfordert Zugriffszähler für jeden Block

### RR (Random Replacement)

Ein **zufällig ausgewählter** Block wird ersetzt. Wird beispielsweise bei ARM-Prozessoren verwendet.

- **Pro**: Extrem einfach und schnell; keine Verwaltungsstruktur nötig  
- **Contra**: Schlechte Ausnutzung räumlicher und zeitlicher Lokalität

---
In modernen Systemen wird typischerweise **LRU oder approximierte Varianten** (z. B. NRU, PLRU) verwendet. Bei **kleinen Caches mit extrem kurzer Zugriffszeit**, wie L1-Caches, wird teilweise auch **Random Replacement (RR)** eingesetzt. 
 
> Für unser Projekt ist **LRU** eine sinnvolle Wahl, da es die reale Speicherzugriffslokalität gut ausnutzt und typische Zugriffsmuster abbildet. 

## 3.Aufbau des Moduls

Das System besteht aus folgenden zentralen Komponenten:

- **`Cache`**: Koordiniert Zugriffe zwischen L1-L3 und Hauptspeicher, verantwortlich für das Miss-Handling, das Weiterreichen von Anfragen und die Implementierung der Write-Through-Strategie.

- **`CacheStorage`**: Simulieren den eigentlichen Cache-Speicher inkl. Ersetzungsstrategie (LRU) und Mapping-Strategie. 

- **`MainMemory`**: Modelliert den Hauptspeicher. Beantwortet Zugriffe, wenn alle Caches einen Miss verzeichnen.

- **`Simulation`**: Steuert den Ablauf der gesamten Simulation, wertet die CSV-Trace-Dateien aus, initialisiert die Speicherhierarchie und berechnet  Cache-Hitrate oder Zugriffszeit.

- **`Cli und Csv Parsing`**: cli_parsing analysiert die Kommandozeilenargumente, während das csv_parsing die Trace-Dateien einliest und in strukturierte Request-Objekte umwandelt. 

## 3.1 Funktionsweise

1. **Trace-Input**
   - Die Simulation liest CSV-Dateien ein, die Speicherzugriffe enthalten
   Diese Zugriffe werden über csv_parsing.c in ein Request übersetzt
2. **Initialisierung**
    - Das Simulation-Modul instanziiert die Cache-Hierachie sowie MainMemory
    - Die Konfiguration (z. B. Cache-Größe, Anzahl der Zyklen) kann über CLI eingestellt werden
3. **Zugriffsverarbeitung**
    - Jeder Request wird von **Simulation** and das Cache-Modul weitergeleitet
    - Der Cache verarbeitet den Zugriff wie folgt:
     1. Zuerst wird L1 überprüft
     2. Bei einem Miss wird L2, danach ggf. L3
     3. Bei einem vollständigem Miss wird auf **MainMemory** zugegriffen
     - Wird ein Lesezugriff ausgeführt, liefert der erste Cache mit Treffer die Daten
     - Bei Schreibzugriffen wird nach dem Write-Through in allen Caches sowie dem Hauptspeicher geschrieben
4. **LRU Ersetzung**
    - Falls der Cache voll ist wird nach LRU ersetzt
5. **Logging**
    - Alle Zugriffe werden getrackt
    - Anzahl Hits, Miss und Anzahl  Zyklen werden berechnet und ausgegeben.
  


## 4.Aufgabenteilung und Fazit

Die Projektarbeit wurde im Team durchgeführt. Die Aufgaben wurden wie folgt verteilt:

- **Alwin Wu**:
    - Literaturrecherche, Verfassen dieses Projektberichtes
    - Implementierung Cache storage
    - Testen und Analyse Speicherzugriffverhelten
- **Kaite Zhou**:
    - Rahmenprogramm
    - Test Framework
    - Csv, Cli parsing
    - Testen und Debugging
- **Xingye Sheng**:
    - Cache und CacheStorage
    - LRU implementation
    - Simulation
    - Präsentation
    - Testen und Debugging


### Fazit

Durch das Projekt konnten wir nicht nur ein grundlegendes Verständnis für den Aufbau und die Funktionsweise von Cache-Speichern gewinnen, sondern hat uns auch die Wichtigkeit von Testen und Debugging in der Softwareentwicklung verdeutlicht.



