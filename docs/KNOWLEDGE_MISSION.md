# Universal Analyzer — The Knowledge Mission

**Version:** 3.1.0  
**Project:** MayuuniX Universal Analyzer  
**Document:** Developer Architecture & Strategic Purpose

## 1. The Mission

Universal Analyzer is not merely an application inspector or diagnostic
utility.

Its deeper purpose is to study software applications, understand their
structure and implementation, extract useful technical knowledge, and
transform that knowledge into structured data that can be reused by
MayuuniX tools and local AI systems.

The application is designed to turn software inspection into a knowledge
acquisition process.

**Study software. Extract knowledge. Build intelligence.**

## 2. Why Universal Analyzer Studies Applications

Every application contains knowledge:

- Its architecture and internal organisation.
- Programming languages and build systems.
- Dependencies and external libraries.
- Interfaces, features and application behaviour.
- Storage formats and data structures.
- Implementation decisions and technical relationships.
- Build, packaging and distribution information.

Universal Analyzer investigates these characteristics so that software
knowledge can become searchable, traceable and reusable.

The objective is not simply to report what an application contains.
The objective is to preserve what can be learned from studying it.

## 3. The Knowledge Acquisition Pipeline

The intended knowledge flow is:

APPLICATION
    |
    v
INSPECTION
    |
    v
INTERROGATION
    |
    v
HARVESTING
    |
    v
STRUCTURED CORPUS
    |
    v
RETRIEVAL / FUTURE MODEL TRAINING

Each stage contributes a different kind of information.

### Application inspection

Discover project files, source languages, binaries, documentation,
configuration files and other resources.

### Interrogation

Investigate project characteristics and collect structured answers
about implementation, ownership, licensing and build information.

### Harvesting

Extract source material and technical information into structured
records suitable for indexing and corpus construction.

### Corpus construction

Preserve extracted material in reusable data files, with the longer-term
goal of improving provenance, deduplication and validation.

### Retrieval and training

Make collected knowledge available to local retrieval systems and,
after suitable validation, genuine model-training pipelines.

## 4. Main Engine Responsibilities

The following source files represent important parts of the current
implementation.

| Component | Responsibility |
| --- | --- |
| `engine_projects.c` | Project discovery and file classification |
| `engine_interrogate.c` | Project interrogation and structured questions |
| `engine_harvest.c` | System and source harvesting |
| `engine_rag.c` | Corpus keyword retrieval |
| `engine_grobe.c` | Grobe context retrieval integration |
| `engine_trainer.c` | Experimental adapter-training implementation |
| `engine_report.c` | Reporting |
| `engine_blueprint.c` | Project assessments and blueprint functionality |

These components should develop toward a coherent knowledge pipeline,
rather than becoming unrelated inspection utilities.

## 5. Knowledge Destinations

The current harvesting implementation writes to these locations:

- `~/mayuunix/forkextractor/harvest/system-harvest.tsv`
- `~/mayuunix/universal-forge/modules/harvester/index/system-harvest.tsv`
- `~/mayuunix/universal-forge/modules/ai/data-index.tsv`
- `~/mayuunix/universal-forge/modules/ai/corpus.jsonl`
- `~/GUFF/datasets/mayuunix-corpus.jsonl`

These destinations connect Universal Analyzer to the wider MayuuniX
software and local-AI environment.

The files are currently written using replacement mode during harvesting.
They should not be treated as an automatically preserved historical
archive.

## 6. Relationship With Other MayuuniX Projects

Universal Analyzer is part of a wider independent software ecosystem.

### ForkExtractor

A specialised harvesting and extraction project. It provides its own
repository and package resources.

### Universal Analyzer

Studies applications and software projects, interrogates their
characteristics, extracts technical material and produces structured
knowledge.

### Universal Forge

Provides a broader desktop development and resource-management
environment, including its own harvesting, AI data processing and
corpus-generation functionality.

Universal Forge creates AI corpus chunks from collected material.
It is therefore an active knowledge-production component, not merely
a destination or consumer of Universal Analyzer output.

Its corpus-generation work complements Universal Analyzer's
application-study and technical-knowledge extraction pipeline.

### Grobe and GUFF

Provide the local knowledge and AI environment into which collected
corpus material from Universal Analyzer and Universal Forge can be
made available for retrieval and further development.

These applications remain independent projects. Their shared data
locations are integration points, not a reason to merge their identities
or implementations.

## 7. Knowledge Integrity and Provenance

Extracted knowledge is only useful when its origin and meaning can be
established.

Future improvements should preserve:

- Original project and file path.
- File type and programming language.
- Extraction timestamp.
- Source line ranges where applicable.
- Extraction method.
- Duplicate identification.
- Record validation status.
- Relationships between extracted records.

Corpus generation should avoid repeatedly harvesting its own generated
outputs. Generated data, indexes and corpus destinations need explicit
exclusion rules.

Structured output must also be valid. JSONL records should correctly
escape paths and text so that quotes, backslashes and special characters
cannot corrupt the dataset.

## 8. Current Implementation Boundaries

The developer mission must distinguish implemented functionality from
future objectives.

At the current implementation stage:

1. The harvesting engine extracts source chunks and writes JSONL data.
2. The harvesting engine indexes selected AI-related files.
3. The RAG implementation performs basic keyword matching. It is not
   vector-based semantic retrieval.
4. The trainer uses synthetic matrices and simulated loss calculations.
   It is not genuine LoRA training and should not be presented as a
   production model-training system.
5. Interrogation findings are not yet fully integrated into the corpus
   pipeline.
6. Harvesting outputs are overwritten when the corresponding files are
   opened in write mode.

These boundaries are documented so developers can improve the actual
system without confusing experimental functionality with completed
capabilities.

## 9. Development Direction

The long-term development direction is to build a reliable local
software-knowledge factory in which Universal Analyzer and Universal
Forge both contribute to corpus production through their distinct
responsibilities.

Priorities include:

1. Improve application and project interrogation.
2. Integrate interrogation results into structured corpus records.
3. Strengthen source provenance and line-level references.
4. Add robust JSONL validation and escaping.
5. Prevent recursive harvesting of generated data.
6. Improve duplicate detection and corpus quality controls.
7. Develop retrieval beyond basic keyword matching.
8. Connect validated datasets to genuine local model-training tools.

The system should remain practical for local machines and should not
depend on compulsory cloud services.

## 10. Developer Principle

Universal Analyzer should be developed around one central principle:

**An application is not only something to inspect. It is a source of
technical knowledge that can be studied, extracted, organised and
reused.**

Every new engine should contribute to that mission or clearly serve a
supporting role.

---

**MayuuniX — Independent software. Practical computing. Local control.**
