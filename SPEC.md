# Gestionnaire de personnage Cyberpunk RED

## Objectif

Application de bureau pour créer, retrouver et éditer des personnages du jeu de rôle **Cyberpunk RED**, et lancer leurs jets de dés (compétences, capacité de rôle, initiative) directement depuis la fiche.

## Stack technique

* **Langage** : C++23
* **Framework** : Qt 6 (6.5 minimum), **Qt Widgets** ; formulaires `.ui` éditables dans Qt Designer (Qt Creator)
* **Build** : CMake ≥ 3.21, `qt\\\_standard\\\_project\\\_setup()`, `set(CMAKE\\\_CXX\\\_STANDARD 23)`
* **Tests** : Qt Test (`QTest`), enregistrés dans CTest
* **Persistance** : fichiers JSON (`QJsonDocument`), un fichier par personnage
* **Plateformes cibles** : Windows et Linux (macOS si possible sans effort spécifique)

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
│   │   ├── RollFormatter.h/.cpp      # construction du texte détaillé des résultats
│   │   └── ColumnSplit.h/.cpp        # répartition des sections de compétences en colonnes (fonction pure)
│   ├── ui/            # bibliothèque statique cyred_ui (Qt Widgets), liée par l'application et les tests d'interface
│   │   ├── CharacterSelectDialog.h/.cpp/.ui  # fenêtre initiale
│   │   ├── CharacterSheetWindow.h/.cpp/.ui   # fenêtre principale d'édition
│   │   ├── WheelGuard.h/.cpp                 # filtre d'événements anti-molette pour QSpinBox / QComboBox
│   │   └── RollResultDialog.h/.cpp           # pop-up de résultat (ou QMessageBox)
│   └── main.cpp
└── tests/
    ├── tst\\\_dice.cpp
    ├── tst\\\_formatter.cpp
    ├── tst\\\_character.cpp
    ├── tst\\\_repository.cpp
    ├── tst\\\_columns.cpp
    └── tst\\\_sheet.cpp        # tests d'interface (plateforme offscreen)
```

Règles :

* Toute la logique métier (règles de dés, bornes de valeurs, sérialisation) vit dans `core/` et est testée sans interface.
* `DiceRoller` reçoit sa source d'aléatoire par injection (interface ou `std::function<int()>` renvoyant 1..10), pour pouvoir tester les cas 1 et 10 de façon déterministe. L'implémentation par défaut utilise `QRandomGenerator::global()->bounded(1, 11)`.
* Les catalogues (classes, capacités, compétences) sont des données constantes (`constexpr` / `std::array`) définies en un seul endroit.

## Données du jeu

### Caractéristiques (10)

|Code|Nom affiché|Anglais|
|-|-|-|
|INT|Intelligence|Intelligence|
|REF|Réflexes|Reflexes|
|DEX|Dextérité|Dexterity|
|TECH|Technique|Technique|
|COOL|Sang-froid|Cool|
|WILL|Volonté|Willpower|
|LUCK|Chance|Luck|
|MOVE|Mouvement|Move|
|BODY|Corps|Body|
|EMP|Empathie|Empathy|

Le code est l'abréviation affichée dans les résultats de jets (ex. `4(REF)`).

### Classes et capacités de rôle (10)

|Classe (FR)|Classe (EN)|Capacité de rôle (FR)|Capacité de rôle (EN)|
|-|-|-|-|
|Rockeur|Rockerboy|Charisme irrésistible|Charismatic Impact|
|Solo|Solo|Sens du combat|Combat Awareness|
|Netrunner|Netrunner|Interface|Interface|
|Techie|Tech|Bricoleur|Maker|
|Medtech|Medtech|Médecine|Medicine|
|Média|Media|Crédibilité|Credibility|
|Corpo|Exec|Esprit d'équipe|Teamwork|
|Flic|Lawman|Renforts|Backup|
|Fixer|Fixer|Opérateur|Operator|
|Nomade|Nomad|Moto|Moto|

> Les libellés français sont à aligner sur l'édition française officielle ; ils doivent être modifiables à un seul endroit (catalogue `Role`).

### Compétences (66) et caractéristique associée

**Vigilance**

* Concentration (Concentration) — WILL
* Dissimuler / Révéler un objet (Conceal/Reveal Object) — INT
* Lecture sur les lèvres (Lip Reading) — INT
* Perception (Perception) — INT
* Pistage (Tracking) — INT

**Corps**

* Athlétisme (Athletics) — DEX
* Contorsionnisme (Contortionist) — DEX
* Danse (Dance) — DEX
* Endurance (Endurance) — WILL
* Résistance à la torture / aux drogues (Resist Torture/Drugs) — WILL
* Discrétion (Stealth) — DEX

**Contrôle**

* Conduite de véhicule terrestre (Drive Land Vehicle) — REF
* Pilotage de véhicule aérien (Pilot Air Vehicle) — REF
* Pilotage de véhicule maritime (Pilot Sea Vehicle) — REF
* Équitation (Riding) — REF

**Éducation**

* Comptabilité (Accounting) — INT
* Dressage (Animal Handling) — INT
* Bureaucratie (Bureaucracy) — INT
* Affaires (Business) — INT
* Composition (Composition) — INT
* Criminologie (Criminology) — INT
* Cryptographie (Cryptography) — INT
* Déduction (Deduction) — INT
* Éducation (Education) — INT
* Jeu (Gamble) — INT
* Langue (Language) — INT
* Recherche documentaire (Library Search) — INT
* Expert local (Local Expert) — INT
* Science (Science) — INT
* Tactique (Tactics) — INT
* Survie en milieu sauvage (Wilderness Survival) — INT

**Combat**

* Bagarre (Brawling) — DEX
* Esquive (Evasion) — DEX
* Arts martiaux (Martial Arts) — DEX
* Arme de mêlée (Melee Weapon) — DEX

**Représentation**

* Comédie (Acting) — COOL
* Jouer d'un instrument (Play Instrument) — TECH

**Armes à distance**

* Archerie (Archery) — REF
* Tir automatique (Autofire) — REF
* Arme de poing (Handgun) — REF
* Armes lourdes (Heavy Weapons) — REF
* Arme d'épaule (Shoulder Arms) — REF

**Social**

* Corruption (Bribery) — COOL
* Conversation (Conversation) — EMP
* Perception humaine (Human Perception) — EMP
* Interrogatoire (Interrogation) — COOL
* Persuasion (Persuasion) — COOL
* Soins personnels (Personal Grooming) — COOL
* Connaissance de la rue (Streetwise) — COOL
* Commerce (Trading) — COOL
* Garde-robe et style (Wardrobe \& Style) — COOL

**Technique**

* Technique véhicule aérien (Air Vehicle Tech) — TECH
* Technique de base (Basic Tech) — TECH
* Cybertechnique (Cybertech) — TECH
* Démolition (Demolitions) — TECH
* Électronique / Sécurité (Electronics/Security Tech) — TECH
* Premiers soins (First Aid) — TECH
* Contrefaçon (Forgery) — TECH
* Technique véhicule terrestre (Land Vehicle Tech) — TECH
* Peinture / Dessin / Sculpture (Paint/Draw/Sculpt) — TECH
* Soins paramédicaux (Paramedic) — TECH
* Photo / Film (Photography/Film) — TECH
* Crochetage (Pick Lock) — TECH
* Vol à la tire (Pick Pocket) — TECH
* Technique véhicule maritime (Sea Vehicle Tech) — TECH
* Armurerie (Weaponstech) — TECH

> **Compétences mères** : Langue, Science, Expert local et Jouer d'un instrument n'ont pas de niveau propre. Elles contiennent une liste de **sous-compétences** nommées (ex. Langue → Japonais), qui utilisent la caractéristique de leur mère. La liste de ces compétences est définie à un seul endroit (`kParentSkillKeys` dans `SkillCatalog.h`). Arts martiaux reste une compétence simple (voir « Hors périmètre »).

## Modèle de données

`Character` :

* `name` : `QString`, non vide, unique (comparaison insensible à la casse)
* `role` : identifiant de classe (une des 10), par défaut Rockeur
* `roleRank` : entier 0–10
* `stats` : une valeur 0–10 par caractéristique. **Chance (LUCK)** et **Empathie (EMP)** ont deux valeurs, une valeur **actuelle** et une valeur **initiale** :
  * `stat(Stat)` renvoie la valeur actuelle, c'est elle que tous les jets utilisent (ex. Conversation et Perception humaine utilisent EMP actuelle ; l'affichage reste `4(EMP)`) ;
  * `statInitial(Stat)` et `setStatInitial(Stat, int)` ne sont significatifs que pour LUCK et EMP. Pour les autres caractéristiques, `statInitial` renvoie `stat` et `setStatInitial` ne fait rien ;
  * les deux valeurs sont indépendantes, sans contrainte entre elles (l'actuelle peut dépasser l'initiale).
* `skills` : un niveau 0–10 par compétence simple du catalogue. Une compétence mère n'a pas de niveau : `skill()` renvoie 0 et `setSkill()` ne fait rien.
* `subSkills` : pour chaque compétence mère, une liste ordonnée de `SubSkill { name: QString, level: int 0–10 }`. Les noms ne sont ni obligatoires ni uniques. Les opérations sont `addSubSkill`, `setSubSkillName`, `setSubSkillLevel` et `removeSubSkill` ; elles ne font rien sur une compétence simple ou une position invalide.

Toutes les valeurs sont bornées à \[0, 10] par le modèle lui-même (un setter hors bornes est ramené dans l'intervalle), pas seulement par l'interface. Valeur par défaut d'un nouveau personnage : 0 partout (y compris les valeurs initiales de LUCK et EMP), aucune sous-compétence, nom fourni.

### Persistance

* Dossier : `QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/characters/"`, créé si absent.
* Un fichier `<identifiant>.json` par personnage. L'identifiant est un UUID (`QUuid`) stocké dans le fichier, pour que renommer un personnage ne change pas son fichier.
* Format :

```json
{
  "version": 2,
  "id": "3f2a…",
  "name": "Johnny",
  "role": "rockerboy",
  "roleRank": 4,
  "stats": { "INT": 5, "REF": 4, "DEX": 6, "TECH": 3, "COOL": 7, "WILL": 5,
             "LUCK": { "current": 3, "initial": 6 },
             "MOVE": 5, "BODY": 6,
             "EMP": { "current": 5, "initial": 7 } },
  "skills": { "autofire": 2, "persuasion": 5 },
  "subSkills": {
    "language":        [ { "name": "Streetslang", "level": 2 }, { "name": "Japonais", "level": 3 } ],
    "science":         [ { "name": "Chimie", "level": 1 } ],
    "local_expert":    [ { "name": "Watson", "level": 4 } ],
    "play_instrument": []
  }
}
```

* Les clés de rôle et de compétence sont des identifiants stables en anglais `snake\\\_case`, jamais les libellés affichés.
* `skills` ne contient que les compétences simples de niveau non nul. `subSkills` contient toujours les 4 compétences mères, y compris celles dont la liste est vide.
* Une compétence absente du fichier vaut 0 ; une clé inconnue est ignorée ; une valeur hors bornes est ramenée dans \[0, 10].
* Pour une sous-compétence, un `name` absent vaut `""`, un `level` absent vaut 0 et un `level` hors bornes est ramené dans \[0, 10]. Une entrée `subSkills` sous une clé qui n'est pas une compétence mère est ignorée.
* **Migration depuis la version 1** (lecture d'un ancien fichier) :
  * une valeur simple de `LUCK` ou `EMP` devient `{ "current": v, "initial": v }` ;
  * une ancienne valeur dans `skills` pour `language`, `science`, `local_expert` ou `play_instrument` devient, si elle est supérieure à 0, une sous-compétence `{ "name": "", "level": v }`. Elle disparaît de `skills` ;
  * le fichier est réécrit en version 2 à la prochaine sauvegarde.
* Sauvegarde automatique à chaque modification (et à la fermeture de la fenêtre). Écriture atomique via `QSaveFile`.

## Écrans

### 1\. Fenêtre de sélection (`CharacterSelectDialog`)

* Liste des personnages existants, triée par nom.
* Champ texte « Nom » + bouton **Créer** : crée un personnage avec ce nom et ouvre la fiche. Refus avec message clair si le nom est vide ou déjà pris.
* Bouton **Ouvrir** (et double-clic sur un élément) : ouvre la fiche du personnage sélectionné.
* Bouton **Supprimer** : demande confirmation (« Supprimer définitivement <nom> ? ») puis supprime le fichier.
* **Ouvrir** et **Supprimer** sont désactivés tant qu'aucun personnage n'est sélectionné.
* À l'ouverture d'une fiche, cette fenêtre se ferme ; fermer la fiche la rouvre.

### 2\. Fiche de personnage (`CharacterSheetWindow`)

Mise en page inspirée de la fiche papier de Cyberpunk RED. Disposition verticale (`QVBoxLayout`), de haut en bas :

1. **Identité** : bloc fixe, il ne défile pas.

   * **Nom** : `QLineEdit` éditable (renommage, même contrôle d'unicité ; en cas de conflit, le nom précédent est restauré avec un message).
   * **Classe** : `QComboBox` avec les 10 classes.
   * **Capacité de rôle** : bouton dont le libellé est le nom de la capacité de la classe choisie. Le libellé change automatiquement quand la classe change ; il n'est pas éditable.
   * **Rang** : `QSpinBox` 0–10 à côté de la capacité.
   * **Initiative** : bouton.
2. **Caractéristiques** : bloc fixe, il ne défile pas. Grille `QGridLayout` de 2 lignes × 5 colonnes de même largeur :

   |         | Col. 1 | Col. 2 | Col. 3 | Col. 4 | Col. 5 |
   |-|-|-|-|-|-|
   | Ligne 1 | INT    | REF    | DEX    | TECH   | COOL   |
   | Ligne 2 | WILL   | LUCK   | MOVE   | BODY   | EMP    |

   Chaque cellule contient le libellé « Nom (CODE) » puis un `QSpinBox` 0–10, centré verticalement. LUCK et EMP ont deux `QSpinBox` empilés, chacun précédé de son libellé court : « Actuelle » et « Initiale ».
3. **Compétences** : dans une `QScrollArea` (`widgetResizable`) qui prend toute la hauteur restante. C'est la **seule** zone défilante, et seulement verticalement : barre horizontale `ScrollBarAlwaysOff`, barre verticale `ScrollBarAsNeeded`.

#### Taille minimale et redimensionnement

* **Aucune taille n'est codée en dur en pixels** : tout dérive des `sizeHint` / `minimumSizeHint`, des `QFontMetrics` et des métriques du style.
* **Identité et caractéristiques** sont toujours entièrement visibles, sans texte tronqué ni masqué. Leurs layouts sont en `QLayout::SetMinimumSize`. Les champs (nom, classe, capacité, rang) s'élargissent avec la fenêtre jusqu'à une largeur maximale raisonnable et peuvent rétrécir jusqu'à leur `minimumSizeHint()`, jamais en dessous. La largeur minimale du bouton de capacité correspond au **libellé le plus long** des 10 capacités : changer de classe n'agrandit pas la fenêtre et ne tronque rien.
* **Zone des compétences** : les 3 colonnes sont toujours entièrement visibles en largeur. La largeur minimale de la `QScrollArea` vaut `minimumSizeHint().width()` du contenu, plus `PM_ScrollBarExtent`, plus le cadre. Elle est recalculée à chaque `LayoutRequest` du contenu (ajout ou suppression d'une sous-compétence, par exemple). La hauteur minimale permet de voir environ 5 lignes de compétences.
* **Fenêtre** : sa taille minimale découle des layouts (`SetMinimumSize`). Un `resize()` plus petit est refusé. À l'ouverture, elle prend sa taille minimale, agrandie si possible pour montrer toutes les compétences sans défilement, dans la limite de `availableGeometry()` de l'écran.

#### Compétences : trois colonnes à remplissage indépendant

* Les sections (Vigilance, Corps, Contrôle, Éducation, Combat, Représentation, Armes à distance, Social, Technique) gardent l'ordre du catalogue. Chaque section est une `QGroupBox`.
* Elles sont réparties dans **3 colonnes indépendantes** : trois `QVBoxLayout` côte à côte, chacun terminé par un `addStretch()`. Ce n'est pas une grille : les sections ne sont pas alignées d'une colonne à l'autre.
* **Répartition** : `splitIntoColumns` (`core/ColumnSplit`) est une fonction pure. Elle reçoit la hauteur de chaque section, comptée en lignes (1 pour le titre, 1 par compétence, 1 par sous-compétence existante), et renvoie l'indice de colonne de chaque section. Parmi tous les découpages contigus, elle retient celui qui minimise la colonne la plus haute, puis l'écart entre la plus haute et la plus basse. Une section n'est jamais coupée. Aucune colonne n'est vide s'il y a au moins 3 sections.
* La répartition est calculée **une fois, à l'ouverture de la fiche**. Ajouter ou supprimer une sous-compétence modifie la section sur place, sans redistribuer les sections. La fiche suivante rééquilibre les colonnes.
* **Compétence simple** : un bouton « Nom (CODE) » qui lance le jet, puis un `QSpinBox` 0–10 pour le niveau.
* **Compétence mère** (Langue, Science, Expert local, Jouer d'un instrument) :
  * un libellé « Nom (CODE) » **non cliquable** (`QLabel`), qui ne lance aucun jet, et pas de `QSpinBox` ;
  * à la place du `QSpinBox`, un bouton **« + »** (`QToolButton`, de la largeur d'un `QSpinBox` pour garder l'alignement). Il ajoute une sous-compétence vide **sous la mère, après ses sous-compétences existantes**, et donne le focus clavier au champ du nom ;
  * chaque ligne de sous-compétence contient, de gauche à droite et **dans cet ordre exact** :
    1. un retrait d'environ deux largeurs de caractère (`QFontMetrics`) ;
    2. un `QLineEdit` pour le nom, avec le texte indicatif « Nom… ». Il prend l'espace disponible ;
    3. un bouton **« − »** (`QToolButton`) ;
    4. un `QSpinBox` 0–10 pour le niveau (mêmes règles que les autres) ;
    5. un bouton **« Jet »** (`QToolButton`, infobulle « Lancer le dé »).
  * Le nom est enregistré sur `editingFinished` (perte de focus ou Entrée), puis la sauvegarde automatique se déclenche.
  * **Clic sur « − »** : si la sous-compétence a un nom non vide ou un niveau supérieur à 0, une confirmation est demandée : « Supprimer la sous-compétence Langue (Japonais) ? » (`QMessageBox::question`, Oui / Non, Non par défaut ; la fonction de confirmation est injectable via `setConfirmHandler` pour les tests). Une sous-compétence vide est supprimée sans confirmation. Après suppression, les autres sous-compétences gardent leur ordre, la sauvegarde se déclenche et la largeur minimale de la zone est recalculée.

#### Molette de la souris

* La molette ne modifie **jamais** la valeur d'un `QSpinBox` (caractéristiques, rang, niveaux de compétence et de sous-compétence), ni la classe dans la `QComboBox`, que le champ ait le focus ou non.
* La mise en œuvre est un seul filtre d'événements réutilisable, `WheelGuard`. Il est installé sur chaque `QSpinBox` à sa création (y compris pour les sous-compétences ajoutées) et sur la `QComboBox`, qui passent en `Qt::StrongFocus`. Il intercepte `QEvent::Wheel` et l'envoie au viewport de la `QScrollArea` parente s'il y en a une : la liste des compétences défile normalement au-dessus d'un `QSpinBox`. Dans les blocs fixes, l'événement est ignoré.
* Le clavier (flèches, saisie) et les flèches des `QSpinBox` restent actifs.

#### Perte de focus au clic dans le vide

* Un clic dans un espace vide de la fiche (fond, marges, titres de section, libellés) retire le focus du `QLineEdit` actif (nom du personnage ou d'une sous-compétence). Cela déclenche les mêmes traitements qu'un `editingFinished` : validation du renommage, enregistrement du nom de la sous-compétence.
* La mise en œuvre passe par le widget central et le contenu de la `QScrollArea`, qui sont en `Qt::ClickFocus`. Les `QLabel` ne prennent jamais le focus. Les boutons et les `QSpinBox` fonctionnent normalement.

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

* Normal : `Résultat pour la compétence Tir automatique : 6(1d10) + 4(REF) + 2(Niveau compétence) = 12`
* Critique 10 : `Résultat pour la compétence Tir automatique : 10(1d10) + 3(1d10) + 4(REF) + 2(Niveau compétence) = 19`
* Échec critique 1 : `Résultat pour la compétence Tir automatique : 1(1d10) - 5(1d10) + 4(REF) + 2(Niveau compétence) = 2`

### Jet de sous-compétence

Total = 1d10 (avec critiques) + valeur actuelle de la caractéristique de la **compétence mère** (INT pour Langue, Science et Expert local ; TECH pour Jouer d'un instrument) + niveau de la sous-compétence.

Le nom affiché combine la mère et la sous-compétence :

* `Résultat pour la compétence Langue (Japonais) : 6(1d10) + 5(INT) + 3(Niveau compétence) = 14`
* nom vide (ou fait uniquement d'espaces) : `Résultat pour la compétence Langue (sans nom) : …`

(mêmes variantes `+ X(1d10)` / `- X(1d10)` en cas de 10 ou de 1)

### Jet de capacité de rôle

Total = 1d10 (avec critiques) + rang de la capacité.

Format : `Résultat de Charisme irrésistible(Rockeur) : 4(1d10) + 4(Rang) = 8`
(mêmes variantes `+ X(1d10)` / `- X(1d10)` en cas de 10 ou de 1)

### Initiative

Total = 1d10 (avec critiques) + REF.

Format : `Initiative : 9(1d10) + 4(REF) = 13`
(mêmes variantes en cas de 10 ou de 1)

### Affichage

* Chaque jet ouvre une pop-up modale (`QMessageBox::information` ou `RollResultDialog`) avec en titre le type de jet et, en corps, la ligne détaillée ci-dessus. Le total est mis en évidence (gras).
* Les chaînes de résultat sont produites uniquement par `RollFormatter` (testable sans UI).

## Tests attendus (Qt Test)

* **Dés** (avec source aléatoire simulée) :

  * jet normal (ex. 6) → pas de second dé ;
  * 10 puis 3 → valeur 13 ;
  * 1 puis 5 → valeur -4 ;
  * 10 puis 10 → valeur 20, pas de troisième jet ;
  * 1 puis 1 → valeur 0, pas de troisième jet ;
  * la source par défaut ne renvoie que des valeurs entre 1 et 10 (échantillon de 10 000 tirages).
* **Formatage** : les formats compétence, sous-compétence (`Langue (Japonais)` et `Langue (sans nom)`), capacité de rôle et initiative, chacun dans les trois cas (normal, 10, 1), produisent exactement les chaînes de la section « Jets de dés ». Un jet de sous-compétence utilise la caractéristique de la mère.
* **Personnage** :
  * bornes 0–10 appliquées ;
  * changement de classe → capacité de rôle mise à jour ;
  * chaque compétence du catalogue a une caractéristique associée ;
  * LUCK et EMP gardent deux valeurs bornées et indépendantes ;
  * un jet de Conversation utilise EMP actuelle ;
  * une compétence mère n'a pas de niveau ;
  * sous-compétences : ajout, ordre conservé, niveau borné, suppression.
* **Répartition en colonnes** (`tst_columns`) :
  * l'ordre du catalogue est respecté colonne par colonne ;
  * une section n'est jamais coupée ;
  * aucune colonne n'est vide s'il y a au moins 3 sections ;
  * l'écart entre la plus haute et la plus basse colonne est au plus la hauteur de la plus grande section.
* **Persistance** :
  * aller-retour JSON v2 sans perte (y compris LUCK/EMP et les sous-compétences) ;
  * suppression ;
  * nom en double refusé ;
  * fichier avec clés inconnues ou valeurs hors bornes chargé proprement, sous-compétences mal formées comprises ;
  * renommage sans changement de fichier ;
  * migration d'un fichier v1 (LUCK/EMP, anciennes valeurs des compétences mères).
* **Interface** (`tst_sheet`, `QTest` sur la fenêtre, plateforme `offscreen`) :
  * ordre identité / caractéristiques / compétences et grille 2 × 5 ;
  * un `QWheelEvent` sur un `QSpinBox` ou sur la `QComboBox` ne change pas leur valeur ;
  * un clic sur le fond ou sur un libellé retire le focus du nom ;
  * « + » ajoute une ligne en retrait sous la bonne mère, avec les contrôles dans l'ordre nom, « − », niveau, jet ;
  * « − » supprime sans confirmation une sous-compétence vide, et demande confirmation (via `setConfirmHandler`) pour une sous-compétence renseignée ;
  * à la taille minimale, les 3 colonnes tiennent dans le viewport sans barre horizontale, et chaque `QLabel`, `QPushButton` et `QComboBox` de l'identité et des caractéristiques est entièrement visible et au moins à sa `minimumSizeHint()` ;
  * la fenêtre refuse un `resize()` plus petit que sa taille minimale.

## Critères de réussite de la v1

* `cmake -B build \\\&\\\& cmake --build build \\\&\\\& ctest --test-dir build` passe sans erreur ni avertissement (`-Wall -Wextra` / `/W4`).
* On peut créer un personnage, fermer l'application, la relancer, le retrouver avec toutes ses valeurs, et le supprimer.
* Chaque bouton de compétence et de sous-compétence, la capacité de rôle et l'initiative affichent un résultat au format exact décrit ci-dessus.
* En réduisant la fenêtre au maximum, l'identité et les caractéristiques restent lisibles sans texte coupé, les 3 colonnes de compétences restent visibles en largeur, et seule la zone des compétences défile verticalement. La molette ne modifie aucune valeur.
* On peut ajouter « Japonais » sous Langue, lui donner un niveau, lancer son jet, fermer l'application, le retrouver, puis le supprimer avec « − ». Un personnage enregistré au format v1 s'ouvre sans perte.

## Hors périmètre (v1)

* Points de vie, humanité, armure, armes, cyberware, équipement, eddies.
* Sous-compétences pour Arts martiaux. Réordonnancement des sous-compétences (glisser-déposer, flèches). Langue « Streetslang » gratuite à la création.
* Contrainte « actuelle ≤ initiale » pour LUCK et EMP, et calcul automatique de l'Empathie à partir de l'Humanité.
* Redistribution dynamique des colonnes de compétences pendant l'édition.
* Coût en points des compétences et des caractéristiques, règles de création officielles (bornes du jeu 2–8, etc.).
* Historique des jets, jets avec modificateurs situationnels.
* Export PDF ou impression de la fiche.

## Ordre de réalisation suggéré

1. Squelette CMake (cible `core`, cible application, cible tests) qui compile avec une fenêtre vide.
2. `core/` : catalogues, `Character`, `DiceRoller`, `RollFormatter` + leurs tests.
3. `CharacterRepository` + tests.
4. Fenêtre de sélection.
5. Fiche de personnage (en-tête, caractéristiques, compétences).
6. Branchement des jets et des pop-ups.

