# Gestionnaire de personnage Cyberpunk RED

## Objectif

Application de bureau pour créer, retrouver et éditer des personnages du jeu de rôle **Cyberpunk RED**, et lancer leurs jets de dés (compétences, capacité de rôle, initiative) directement depuis la fiche.

## Stack technique

- **Langage** : C++23
- **Framework** : Qt 6 (6.5 minimum), **Qt Widgets** ; formulaires `.ui` éditables dans Qt Designer (Qt Creator)
- **Build** : CMake ≥ 3.21, `qt_standard_project_setup()`, `set(CMAKE_CXX_STANDARD 23)`
- **Tests** : Qt Test (`QTest`), enregistrés dans CTest
- **Persistance** : fichiers JSON (`QJsonDocument`), un fichier par personnage
- **Plateformes cibles** : Windows et Linux (macOS si possible sans effort spécifique)

## Architecture

Le code est séparé en trois parties :

```
cyberpunk-red/
├── CMakeLists.txt
├── SPEC.md
├── src/
│   ├── core/          # bibliothèque statique, AUCUNE dépendance aux widgets (QtCore seulement)
│   │   ├── Stat.h/.cpp               # énumération des caractéristiques + noms/abréviations
│   │   ├── Role.h/.cpp               # catalogue des 10 classes et de leur capacité de rôle
│   │   ├── SkillCatalog.h/.cpp       # catalogue des compétences et caractéristique associée
│   │   ├── Character.h/.cpp          # modèle du personnage
│   │   ├── CharacterRepository.h/.cpp# lecture / écriture / suppression des fichiers JSON
│   │   ├── DiceRoller.h/.cpp         # jets de 1d10 avec règles critiques
│   │   └── RollFormatter.h/.cpp      # construction du texte détaillé des résultats
│   ├── ui/
│   │   ├── CharacterSelectDialog.h/.cpp/.ui  # fenêtre initiale
│   │   ├── CharacterSheetWindow.h/.cpp/.ui   # fenêtre principale d'édition
│   │   └── RollResultDialog.h/.cpp           # pop-up de résultat (ou QMessageBox)
│   └── main.cpp
└── tests/
    ├── tst_dice.cpp
    ├── tst_formatter.cpp
    ├── tst_character.cpp
    └── tst_repository.cpp
```

Règles :
- Toute la logique métier (règles de dés, bornes de valeurs, sérialisation) vit dans `core/` et est testée sans interface.
- `DiceRoller` reçoit sa source d'aléatoire par injection (interface ou `std::function<int()>` renvoyant 1..10), pour pouvoir tester les cas 1 et 10 de façon déterministe. L'implémentation par défaut utilise `QRandomGenerator::global()->bounded(1, 11)`.
- Les catalogues (classes, capacités, compétences) sont des données constantes (`constexpr` / `std::array`) définies en un seul endroit.

## Données du jeu

### Caractéristiques (10)

| Code | Nom affiché | Anglais |
|---|---|---|
| INT | Intelligence | Intelligence |
| REF | Réflexes | Reflexes |
| DEX | Dextérité | Dexterity |
| TECH | Technique | Technique |
| COOL | Sang-froid | Cool |
| WILL | Volonté | Willpower |
| LUCK | Chance | Luck |
| MOVE | Mouvement | Move |
| BODY | Corps | Body |
| EMP | Empathie | Empathy |

Le code est l'abréviation affichée dans les résultats de jets (ex. `4(REF)`).

### Classes et capacités de rôle (10)

| Classe (FR) | Classe (EN) | Capacité de rôle (FR) | Capacité de rôle (EN) |
|---|---|---|---|
| Rockeur | Rockerboy | Charisme irrésistible | Charismatic Impact |
| Solo | Solo | Sens du combat | Combat Awareness |
| Netrunner | Netrunner | Interface | Interface |
| Techie | Tech | Bricoleur | Maker |
| Medtech | Medtech | Médecine | Medicine |
| Média | Media | Crédibilité | Credibility |
| Corpo | Exec | Esprit d'équipe | Teamwork |
| Flic | Lawman | Renforts | Backup |
| Fixer | Fixer | Opérateur | Operator |
| Nomade | Nomad | Moto | Moto |

> Les libellés français sont à aligner sur l'édition française officielle ; ils doivent être modifiables à un seul endroit (catalogue `Role`).

### Compétences (66) et caractéristique associée

**Vigilance**
- Concentration (Concentration) — WILL
- Dissimuler / Révéler un objet (Conceal/Reveal Object) — INT
- Lecture sur les lèvres (Lip Reading) — INT
- Perception (Perception) — INT
- Pistage (Tracking) — INT

**Corps**
- Athlétisme (Athletics) — DEX
- Contorsionnisme (Contortionist) — DEX
- Danse (Dance) — DEX
- Endurance (Endurance) — WILL
- Résistance à la torture / aux drogues (Resist Torture/Drugs) — WILL
- Discrétion (Stealth) — DEX

**Contrôle**
- Conduite de véhicule terrestre (Drive Land Vehicle) — REF
- Pilotage de véhicule aérien (Pilot Air Vehicle) — REF
- Pilotage de véhicule maritime (Pilot Sea Vehicle) — REF
- Équitation (Riding) — REF

**Éducation**
- Comptabilité (Accounting) — INT
- Dressage (Animal Handling) — INT
- Bureaucratie (Bureaucracy) — INT
- Affaires (Business) — INT
- Composition (Composition) — INT
- Criminologie (Criminology) — INT
- Cryptographie (Cryptography) — INT
- Déduction (Deduction) — INT
- Éducation (Education) — INT
- Jeu (Gamble) — INT
- Langue (Language) — INT
- Recherche documentaire (Library Search) — INT
- Expert local (Local Expert) — INT
- Science (Science) — INT
- Tactique (Tactics) — INT
- Survie en milieu sauvage (Wilderness Survival) — INT

**Combat**
- Bagarre (Brawling) — DEX
- Esquive (Evasion) — DEX
- Arts martiaux (Martial Arts) — DEX
- Arme de mêlée (Melee Weapon) — DEX

**Représentation**
- Comédie (Acting) — COOL
- Jouer d'un instrument (Play Instrument) — TECH

**Armes à distance**
- Archerie (Archery) — REF
- Tir automatique (Autofire) — REF
- Arme de poing (Handgun) — REF
- Armes lourdes (Heavy Weapons) — REF
- Arme d'épaule (Shoulder Arms) — REF

**Social**
- Corruption (Bribery) — COOL
- Conversation (Conversation) — EMP
- Perception humaine (Human Perception) — EMP
- Interrogatoire (Interrogation) — COOL
- Persuasion (Persuasion) — COOL
- Soins personnels (Personal Grooming) — COOL
- Connaissance de la rue (Streetwise) — COOL
- Commerce (Trading) — COOL
- Garde-robe et style (Wardrobe & Style) — COOL

**Technique**
- Technique véhicule aérien (Air Vehicle Tech) — TECH
- Technique de base (Basic Tech) — TECH
- Cybertechnique (Cybertech) — TECH
- Démolition (Demolitions) — TECH
- Électronique / Sécurité (Electronics/Security Tech) — TECH
- Premiers soins (First Aid) — TECH
- Contrefaçon (Forgery) — TECH
- Technique véhicule terrestre (Land Vehicle Tech) — TECH
- Peinture / Dessin / Sculpture (Paint/Draw/Sculpt) — TECH
- Soins paramédicaux (Paramedic) — TECH
- Photo / Film (Photography/Film) — TECH
- Crochetage (Pick Lock) — TECH
- Vol à la tire (Pick Pocket) — TECH
- Technique véhicule maritime (Sea Vehicle Tech) — TECH
- Armurerie (Weaponstech) — TECH

> v1 : chaque compétence existe en un seul exemplaire. Les compétences à spécialisation multiple (Langue, Expert local, Arts martiaux, Jouer d'un instrument, Science) sont prévues pour une version ultérieure (voir « Hors périmètre »).

## Modèle de données

`Character` :
- `name` : `QString`, non vide, unique (comparaison insensible à la casse)
- `role` : identifiant de classe (une des 10), par défaut Rockeur
- `roleRank` : entier 0–10
- `stats` : une valeur 0–10 par caractéristique
- `skills` : un niveau 0–10 par compétence du catalogue

Toutes les valeurs sont bornées à [0, 10] par le modèle lui-même (un setter hors bornes est ramené dans l'intervalle), pas seulement par l'interface. Valeur par défaut d'un nouveau personnage : 0 partout, sauf le nom.

### Persistance

- Dossier : `QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/characters/"`, créé si absent.
- Un fichier `<identifiant>.json` par personnage. L'identifiant est un UUID (`QUuid`) stocké dans le fichier, pour que renommer un personnage ne change pas son fichier.
- Format :

```json
{
  "version": 1,
  "id": "3f2a…",
  "name": "Johnny",
  "role": "rockerboy",
  "roleRank": 4,
  "stats": { "INT": 5, "REF": 4, "DEX": 6, "TECH": 3, "COOL": 7, "WILL": 5, "LUCK": 4, "MOVE": 5, "BODY": 6, "EMP": 7 },
  "skills": { "autofire": 2, "persuasion": 5 }
}
```

- Les clés de rôle et de compétence sont des identifiants stables en anglais `snake_case`, jamais les libellés affichés.
- Une compétence absente du fichier vaut 0 ; une clé inconnue est ignorée ; une valeur hors bornes est ramenée dans [0, 10].
- Sauvegarde automatique à chaque modification (et à la fermeture de la fenêtre). Écriture atomique via `QSaveFile`.

## Écrans

### 1. Fenêtre de sélection (`CharacterSelectDialog`)

- Liste des personnages existants, triée par nom.
- Champ texte « Nom » + bouton **Créer** : crée un personnage avec ce nom et ouvre la fiche. Refus avec message clair si le nom est vide ou déjà pris.
- Bouton **Ouvrir** (et double-clic sur un élément) : ouvre la fiche du personnage sélectionné.
- Bouton **Supprimer** : demande confirmation (« Supprimer définitivement <nom> ? ») puis supprime le fichier.
- **Ouvrir** et **Supprimer** sont désactivés tant qu'aucun personnage n'est sélectionné.
- À l'ouverture d'une fiche, cette fenêtre se ferme ; fermer la fiche la rouvre.

### 2. Fiche de personnage (`CharacterSheetWindow`)

Mise en page inspirée de la fiche officielle de Cyberpunk RED :

- **En-tête**
  - **Nom** : `QLineEdit` éditable (renommage, même contrôle d'unicité ; en cas de conflit, le nom précédent est restauré avec un message).
  - **Classe** : `QComboBox` avec les 10 classes.
  - **Capacité de rôle** : bouton dont le libellé est le nom de la capacité de la classe choisie. Le libellé change automatiquement quand la classe change ; il n'est pas éditable.
  - **Rang** : `QSpinBox` 0–10 à côté de la capacité.
  - **Initiative** : bouton.
- **Caractéristiques** : grille de 10 `QSpinBox` (0–10), chacun libellé « Nom (CODE) ».
- **Compétences** : regroupées par catégorie (sections ou `QGroupBox`), dans une zone défilante. Chaque ligne contient :
  - un bouton cliquable libellé « Nom de la compétence (CODE) » qui lance le jet ;
  - un `QSpinBox` 0–10 pour le niveau.

## Jets de dés

### Règle commune du 1d10 (critiques)

Pour **tout** jet de 1d10 de l'application :

1. Lancer 1d10 → `d1`.
2. Si `d1 == 10` : lancer **une seule fois** un autre 1d10 → `d2`, et l'**ajouter** au total.
3. Si `d1 == 1` : lancer **une seule fois** un autre 1d10 → `d2`, et le **soustraire** du total.
4. Le second dé n'est jamais lui-même relancé, quelle que soit sa valeur.

`DiceRoller` renvoie une structure :

```cpp
struct D10Roll {
    int first;                       // 1..10
    std::optional<int> bonus;        // présent si first == 10
    std::optional<int> malus;        // présent si first == 1
    int value() const;               // first + bonus - malus
};
```

Le total final peut être négatif ou nul ; il est affiché tel quel.

### Jet de compétence

Total = 1d10 (avec critiques) + valeur de la caractéristique associée + niveau de la compétence.

Format :
- Normal : `Résultat pour la compétence Tir automatique : 6(1d10) + 4(REF) + 2(Niveau compétence) = 12`
- Critique 10 : `Résultat pour la compétence Tir automatique : 10(1d10) + 3(1d10) + 4(REF) + 2(Niveau compétence) = 19`
- Échec critique 1 : `Résultat pour la compétence Tir automatique : 1(1d10) - 5(1d10) + 4(REF) + 2(Niveau compétence) = 2`

### Jet de capacité de rôle

Total = 1d10 (avec critiques) + rang de la capacité.

Format : `Résultat de Charisme irrésistible(Rockeur) : 4(1d10) + 4(Rang) = 8`
(mêmes variantes `+ X(1d10)` / `- X(1d10)` en cas de 10 ou de 1)

### Initiative

Total = 1d10 (avec critiques) + REF.

Format : `Initiative : 9(1d10) + 4(REF) = 13`
(mêmes variantes en cas de 10 ou de 1)

### Affichage

- Chaque jet ouvre une pop-up modale (`QMessageBox::information` ou `RollResultDialog`) avec en titre le type de jet et, en corps, la ligne détaillée ci-dessus. Le total est mis en évidence (gras).
- Les chaînes de résultat sont produites uniquement par `RollFormatter` (testable sans UI).

## Tests attendus (Qt Test)

- **Dés** (avec source aléatoire simulée) :
  - jet normal (ex. 6) → pas de second dé ;
  - 10 puis 3 → valeur 13 ;
  - 1 puis 5 → valeur -4 ;
  - 10 puis 10 → valeur 20, pas de troisième jet ;
  - 1 puis 1 → valeur 0, pas de troisième jet ;
  - la source par défaut ne renvoie que des valeurs entre 1 et 10 (échantillon de 10 000 tirages).
- **Formatage** : les trois formats (compétence, capacité de rôle, initiative) × trois cas (normal, 10, 1) produisent exactement les chaînes de la section « Jets de dés ».
- **Personnage** : bornes 0–10 appliquées ; changement de classe → capacité de rôle mise à jour ; chaque compétence du catalogue a une caractéristique associée.
- **Persistance** : aller-retour JSON sans perte ; suppression ; nom en double refusé ; fichier avec clés inconnues ou valeurs hors bornes chargé proprement ; renommage sans changement de fichier.

## Critères de réussite de la v1

- `cmake -B build && cmake --build build && ctest --test-dir build` passe sans erreur ni avertissement (`-Wall -Wextra` / `/W4`).
- On peut créer un personnage, fermer l'application, la relancer, le retrouver avec toutes ses valeurs, et le supprimer.
- Chaque bouton de compétence, la capacité de rôle et l'initiative affichent un résultat au format exact décrit ci-dessus.

## Hors périmètre (v1)

- Points de vie, humanité, armure, armes, cyberware, équipement, eddies.
- Compétences à spécialisations multiples (plusieurs Langues, Experts locaux, etc.).
- Coût en points des compétences et des caractéristiques, règles de création officielles (bornes du jeu 2–8, etc.).
- Historique des jets, jets avec modificateurs situationnels.
- Export PDF ou impression de la fiche.

## Ordre de réalisation suggéré

1. Squelette CMake (cible `core`, cible application, cible tests) qui compile avec une fenêtre vide.
2. `core/` : catalogues, `Character`, `DiceRoller`, `RollFormatter` + leurs tests.
3. `CharacterRepository` + tests.
4. Fenêtre de sélection.
5. Fiche de personnage (en-tête, caractéristiques, compétences).
6. Branchement des jets et des pop-ups.
