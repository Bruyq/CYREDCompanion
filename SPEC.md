# Gestionnaire de personnage Cyberpunk RED

## Objectif

Application de bureau pour créer, retrouver et éditer des personnages du jeu de rôle **Cyberpunk RED**, et lancer leurs jets de dés (compétences, capacité de rôle, initiative, attaques et dégâts des armes) directement depuis la fiche.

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
│   │   ├── DiceRoller.h/.cpp         # jets de 1d10 avec règles critiques, jets de d6
│   │   ├── RollFormatter.h/.cpp      # construction du texte détaillé des résultats
│   │   ├── ColumnSplit.h/.cpp        # répartition des sections de compétences en colonnes (fonction pure)
│   │   ├── WeaponCatalog.h/.cpp      # catalogue des armes, tranches et tables de portée
│   │   └── WeaponAttack.h/.cpp       # règles des armes (munitions, visée, portées touchées, blessure critique)
│   ├── ui/            # bibliothèque statique cyred_ui (Qt Widgets), liée par l'application et les tests d'interface
│   │   ├── MainFrame.h/.cpp                  # fenêtre principale : menu Fichier + une fiche par onglet
│   │   ├── CharacterSelectDialog.h/.cpp/.ui  # dialogue de sélection (modal)
│   │   ├── CharacterSheetWindow.h/.cpp/.ui   # fiche d'édition, affichée dans un onglet
│   │   ├── WheelGuard.h/.cpp                 # filtre d'événements anti-molette pour QSpinBox / QComboBox
│   │   ├── ArrowSpinBox.h/.cpp               # QSpinBox à flèches ▲▼ superposées, utilisé par tous les champs numériques
│   │   ├── StatPairEditor.h/.cpp             # valeurs actuelle + initiale de LUCK / EMP
│   │   └── RollResultDialog.h/.cpp           # pop-up de résultat (ou QMessageBox)
│   └── main.cpp
└── tests/
    ├── tst\\\_dice.cpp
    ├── tst\\\_formatter.cpp
    ├── tst\\\_character.cpp
    ├── tst\\\_repository.cpp
    ├── tst\\\_columns.cpp
    ├── tst\\\_weapons.cpp
    └── tst\\\_sheet.cpp        # tests d'interface (plateforme offscreen)
```

Règles :

* Toute la logique métier (règles de dés, bornes de valeurs, sérialisation) vit dans `core/` et est testée sans interface.
* `DiceRoller` reçoit ses sources d'aléatoire par injection (`std::function<int()>` renvoyant 1..10 pour le d10, et une seconde renvoyant 1..6 pour le d6), pour pouvoir tester les cas 1 et 10 de façon déterministe. Les implémentations par défaut utilisent `QRandomGenerator::global()->bounded(1, 11)` et `bounded(1, 7)`.
* Les catalogues (classes, capacités, compétences, armes) sont des données constantes (`constexpr` / `std::array`) définies en un seul endroit.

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
|Justicier|Lawman|Renforts|Backup|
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
* Instrument (Play Instrument) — TECH

**Armes à distance**

* Tir à l'arc (Archery) — REF
* Tir automatique (Autofire) — REF
* Pistolet (Handgun) — REF
* Armes lourdes (Heavy Weapons) — REF
* Armes d'épaule (Shoulder Arms) — REF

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

> **Compétences mères** : Langue, Science, Expert local et Instrument n'ont pas de niveau propre. Elles contiennent une liste de **sous-compétences** nommées (ex. Langue → Japonais), qui utilisent la caractéristique de leur mère. La liste de ces compétences est définie à un seul endroit (`kParentSkillKeys` dans `SkillCatalog.h`). Arts martiaux reste une compétence simple (voir « Hors périmètre »).

### Cybermatériel (12 sections)

Le catalogue (`CyberwareCatalog`, tableau `kCyberSections`) définit les sections de cybermatériel. Chaque section est décrite par sa **pièce mère** (installée ou non) et offre un nombre fixe d'**emplacements** pour des implants. L'ordre du catalogue est l'ordre d'affichage.

|Id|Pièce mère|Emplacements|
|-|-|-|
|`cyberaudio`|Kit cyberaudio|3|
|`right_cybereye`|Cyberœil droit|3|
|`left_cybereye`|Cyberœil gauche|3|
|`right_cyberarm`|Cyberbras droit|4|
|`left_cyberarm`|Cyberbras gauche|4|
|`neural_link`|Câblage neural|5|
|`right_cyberleg`|Cyberjambe droite|3|
|`left_cyberleg`|Cyberjambe gauche|3|
|`internal`|Cyberimplants internes|7|
|`external`|Cyberimplants externes|7|
|`fashionware`|Cyberfashion|7|
|`borgware`|Cyborgimplants|7|

> Des `static_assert` vérifient que les identifiants sont uniques et que chaque section a au moins un emplacement.

### Armes (23)

Le catalogue (`WeaponCatalog`, tableau `kWeapons`) reprend les types d'armes non exotiques du livre de base. Les armes de mêlée y sont déclinées en **armes nommées** : chacune a les statistiques de sa classe (légère, moyenne, lourde, très lourde), seul le nom affiché change. Les armes à distance gardent le nom de leur type. L'ordre du catalogue est celui de la liste d'ajout : mêlée d'abord, puis distance.

**Armes de mêlée** (12 ; compétence : Arme de mêlée, caractéristique : DEX)

|Id|Nom affiché|Classe|Mains|Dégâts|Attaques/round (CdT)|Dissimulable|
|-|-|-|-|-|-|-|
|`light_melee_cut`|Couteau de combat|Légère|1|1d6|2|Oui|
|`light_melee_tomahawk`|Tomahawk|Légère|1|1d6|2|Oui|
|`medium_melee_rod1`|Batte de baseball|Moyenne|1|2d6|2|Non|
|`medium_melee_rod2`|Pied de biche|Moyenne|1|2d6|2|Non|
|`medium_melee_machette`|Machette|Moyenne|1|2d6|2|Non|
|`heavy_melee_rod3`|Tuyeau en plomb|Lourde|2|3d6|2|Non|
|`heavy_melee_sword`|Épée|Lourde|2|3d6|2|Non|
|`heavy_melee_rod4`|Batte cloutée|Lourde|2|3d6|2|Non|
|`very_heavy_melee_chainsaw`|Tronçonneuse|Très lourde|2|4d6|1|Non|
|`very_heavy_melee_pickaxe`|Pioche|Très lourde|2|4d6|1|Non|
|`very_heavy_melee_turbine`|Pale d'hélicoptère|Très lourde|2|4d6|1|Non|
|`very_heavy_melee_naginata`|Naginata|Très lourde|2|4d6|1|Non|

> Les anciens identifiants génériques (`light_melee`, `medium_melee`, `heavy_melee`, `very_heavy_melee`) n'existent plus : une arme enregistrée sous l'un d'eux est ignorée au chargement (voir « Persistance »).

**Armes à distance** (11 ; caractéristique : REF)

|Id|Nom affiché|Compétence|Mains|Dégâts|CdT|Dissimulable|Chargeur|Modes alternatifs|Table de portée|
|-|-|-|-|-|-|-|-|-|-|
|`medium_pistol`|Pistolet moyen|Pistolet|1|2d6|2|Oui|12|—|Pistolet|
|`heavy_pistol`|Pistolet lourd|Pistolet|1|3d6|2|Oui|8|—|Pistolet|
|`very_heavy_pistol`|Pistolet très lourd|Pistolet|1|4d6|1|Non|8|—|Pistolet|
|`smg`|Pistolet-mitrailleur|Pistolet|1|2d6|1|Oui|30|Tir automatique (×3), Tir de suppression|PM|
|`heavy_smg`|Pistolet-mitrailleur lourd|Pistolet|1|3d6|1|Non|40|Tir automatique (×3), Tir de suppression|PM|
|`shotgun`|Fusil à pompe|Armes d'épaule|2|5d6|1|Non|4|Cartouche de chevrotine|Fusil à pompe (balle)|
|`assault_rifle`|Fusil d'assaut|Armes d'épaule|2|5d6|1|Non|25|Tir automatique (×4), Tir de suppression|Fusil d'assaut|
|`sniper_rifle`|Fusil de précision|Armes d'épaule|2|5d6|1|Non|4|—|Fusil de précision|
|`bow`|Arc / Arbalète|Tir à l'arc|2|4d6|1|Non|— (flèches)|—|Arc|
|`grenade_launcher`|Lance-grenades|Armes lourdes|2|6d6|1|Non|2|— (zone d'explosion 10 m × 10 m)|Lance-grenades|
|`rocket_launcher`|Lance-roquettes|Armes lourdes|2|8d6|1|Non|1|— (zone d'explosion 10 m × 10 m)|Lance-roquettes|

> Les libellés français sont à aligner sur l'édition française officielle ; ils sont définis à un seul endroit (catalogue `WeaponCatalog`). Des `static_assert` vérifient que les identifiants sont uniques, que chaque compétence existe dans `kSkills` et que chaque arme à distance a une table de portée.

#### Seuils de difficulté (DV) selon la portée

Tranches de portée (en mètres) : 0–6, 7–12, 13–25, 26–50, 51–100, 101–200, 201–400, 401–800. « — » signifie hors de portée (impossible de toucher).

**Tir normal**

|Table|0–6|7–12|13–25|26–50|51–100|101–200|201–400|401–800|
|-|-|-|-|-|-|-|-|-|
|Pistolet|13|15|20|25|30|30|—|—|
|PM|15|13|15|20|25|25|30|—|
|Fusil à pompe (balle)|13|15|20|25|30|35|—|—|
|Fusil d'assaut|17|16|15|13|15|20|25|30|
|Fusil de précision|30|25|25|20|15|16|17|20|
|Arc|15|13|15|17|20|22|—|—|
|Lance-grenades|16|15|15|17|20|22|25|—|
|Lance-roquettes|17|16|15|15|20|20|25|30|

**Tir automatique**

|Table|0–6|7–12|13–25|26–50|51–100|au-delà|
|-|-|-|-|-|-|-|
|PM / PM lourd|20|17|20|25|30|—|
|Fusil d'assaut|22|20|17|20|25|—|

**Cartouche de chevrotine** : DV 13, uniquement dans la tranche 0–6 m.

**Règle de réussite** : une attaque à distance touche une tranche de portée si le **total est strictement supérieur** au DV de cette tranche (en cas d'égalité, le défenseur l'emporte, donc l'attaque échoue).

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
* `weapons` : liste ordonnée (ordre d'ajout) de `WeaponInstance { typeId: QString, ammo: int }` :
  * `typeId` est l'identifiant du catalogue (ex. `heavy_pistol`). Toutes les autres statistiques sont lues dans le catalogue ; elles ne sont pas copiées dans le personnage ;
  * `ammo` : munitions actuelles, bornées à \[0, taille du chargeur] ; toujours 0 pour les armes de mêlée et l'arc / arbalète (pas de chargeur) ;
  * on peut posséder plusieurs exemplaires de la même arme, chacun avec son propre compteur ;
  * opérations : `addWeapon(typeId)` (chargeur plein ; renvoie -1 pour un type inconnu), `removeWeapon`, `setWeaponAmmo` (bornée), `reloadWeapon` (chargeur plein) et `consumeAmmo(pos, n)`, qui renvoie `false` sans rien retirer s'il n'y a pas assez de munitions (une arme sans chargeur réussit toujours sans rien consommer). Elles ne font rien sur une position invalide.
* `inventory` : liste ordonnée (ordre d'ajout) d'`InventoryItem { title: QString, description: QString }`, objets libres sans lien avec un catalogue. Opérations : `addItem(title, description)` (ajout en fin, renvoie la position) et `removeItem(pos)` (ne fait rien sur une position invalide). Le modèle n'impose rien sur le contenu ; le titre non vide est garanti par la pop-up d'ajout.
* `eddies` : argent disponible ; `rent` : loyer à payer chaque mois. Deux entiers bornés à \[0, 999 999 999] (`kMaxMoney`) par le modèle (`setEddies`, `setRent`) : pas de dette.
* **Cybermatériel** : pour chaque section du catalogue, un booléen « pièce mère installée » (`cyberSectionActive`, faux par défaut) et une liste ordonnée d'`Implant { name: QString, humanityLoss: int 0–100, description: QString }` :
  * un implant ne peut exister que dans une section **active**, et dans la limite de ses emplacements : `addImplant(section, name, humanityLoss, description)` renvoie -1 sinon ; la perte d'humanité est bornée à \[0, 100] (`kMaxHumanityLoss`) ;
  * `setCyberSectionActive(section, false)` est **refusé** (renvoie `false`) tant que la section contient des implants ; l'activation réussit toujours ;
  * `removeImplant(section, pos)` ne fait rien sur une position invalide ;
  * `totalHumanityLoss()` : somme des pertes d'humanité de tous les implants. Elle n'est pas reportée automatiquement sur l'Empathie.
* `stories` : liste ordonnée (ordre d'ajout) de `Story { title: QString, description: QString }`, le passé et les récits du personnage. Le modèle impose ses règles :
  * le titre est stocké sans espaces aux extrémités, la description sans espaces ni lignes vides finales ; **aucun des deux n'est vide** (ni blanc) ;
  * les titres sont **uniques**, comparés sans les espaces aux extrémités et **sans tenir compte de la casse** (« Enfance » et « enfance » sont le même titre) ; `hasStoryTitle(title, exceptPos = -1)` dit si une autre histoire que celle en `exceptPos` utilise déjà le titre ;
  * `addStory(title, description)` renvoie la position, ou -1 (rien n'est ajouté) si un champ est vide ou le titre déjà pris ;
  * `setStoryTitle(pos, title)` et `setStoryDescription(pos, description)` renvoient `false` sans rien changer sur une position invalide, une valeur vide ou, pour le titre, un titre déjà pris par une *autre* histoire (changer seulement la casse de son propre titre est accepté) ;
  * `removeStory(pos)` ne fait rien sur une position invalide.

Toutes les valeurs sont bornées à \[0, 10] par le modèle lui-même (un setter hors bornes est ramené dans l'intervalle), pas seulement par l'interface (sauf les eddies et le loyer, bornés à \[0, `kMaxMoney`]). Valeur par défaut d'un nouveau personnage : 0 partout (y compris les valeurs initiales de LUCK et EMP), aucune sous-compétence, aucune arme, inventaire vide, 0 eddie et loyer à 0, aucune pièce mère installée, aucune histoire, nom fourni.

### Persistance

* Dossier : `QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/characters/"`, créé si absent.
* Un fichier `<identifiant>.json` par personnage. L'identifiant est un UUID (`QUuid`) stocké dans le fichier, pour que renommer un personnage ne change pas son fichier.
* Format :

```json
{
  "version": 5,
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
  },
  "weapons": [
    { "type": "heavy_pistol", "ammo": 6 },
    { "type": "assault_rifle", "ammo": 25 },
    { "type": "medium_melee_rod1" }
  ],
  "inventory": [
    { "title": "Medkit", "description": "Soigne 2d6 PV.\nUsage unique." },
    { "title": "Lampe torche", "description": "" }
  ],
  "eddies": 2500,
  "rent": 1000,
  "cyberware": {
    "right_cyberarm": { "active": true, "implants": [
      { "name": "Lance-grappin", "humanityLoss": 7, "description": "Portée 30 m." }
    ] },
    "cyberaudio": { "active": false, "implants": [] },
    "…": "une entrée par section du catalogue"
  },
  "stories": [
    { "title": "Enfance", "description": "Née à Watson.\nOrpheline à 10 ans." }
  ]
}
```

* Les clés de rôle et de compétence sont des identifiants stables en anglais `snake\\\_case`, jamais les libellés affichés.
* `skills` ne contient que les compétences simples de niveau non nul. `subSkills` contient toujours les 4 compétences mères, y compris celles dont la liste est vide.
* Une compétence absente du fichier vaut 0 ; une clé inconnue est ignorée ; une valeur hors bornes est ramenée dans \[0, 10].
* Pour une sous-compétence, un `name` absent vaut `""`, un `level` absent vaut 0 et un `level` hors bornes est ramené dans \[0, 10]. Une entrée `subSkills` sous une clé qui n'est pas une compétence mère est ignorée.
* **Migration depuis la version 1** (lecture d'un ancien fichier) :
  * une valeur simple de `LUCK` ou `EMP` devient `{ "current": v, "initial": v }` ;
  * une ancienne valeur dans `skills` pour `language`, `science`, `local_expert` ou `play_instrument` devient, si elle est supérieure à 0, une sous-compétence `{ "name": "", "level": v }`. Elle disparaît de `skills` ;
  * le fichier est réécrit dans la version courante à la prochaine sauvegarde.
* **Armes** (`weapons`, depuis la version 3) :
  * `ammo` n'est écrit que pour les armes qui ont un chargeur (pas pour la mêlée ni l'arc / arbalète) ;
  * une arme au `type` inconnu (ou absent) est ignorée au chargement, et retirée à la prochaine sauvegarde ;
  * un `ammo` absent vaut le chargeur plein ; une valeur hors bornes est ramenée dans \[0, chargeur] ;
  * le mode de tir sélectionné et l'état de « Viser » ne sont pas sauvegardés.
* **Migration depuis la version 2** : `weapons` absent → liste vide ; le fichier est réécrit en version 3 à la prochaine sauvegarde.
* **Inventaire** (`inventory`, depuis la version 4) :
  * toujours écrit, y compris vide ;
  * un `title` ou une `description` absent vaut `""` ; une entrée qui n'est pas un objet JSON est ignorée.
* **Eddies et loyer** (`eddies`, `rent`, depuis la version 4) : toujours écrits ; une valeur absente ou non numérique vaut 0 ; une valeur décimale est arrondie ; une valeur hors bornes est ramenée dans \[0, `kMaxMoney`].
* **Cybermatériel** (`cyberware`, depuis la version 4) : objet indexé par l'identifiant de section, toujours écrit avec les 12 sections (`active` et `implants`, liste éventuellement vide). Au chargement :
  * une section inconnue, ou dont la valeur n'est pas un objet, est ignorée ; une section absente est inactive et vide ;
  * une section qui contient au moins un implant est **active**, quelle que soit la valeur de `active` ;
  * `name` et `description` absents valent `""` ; `humanityLoss` absent vaut 0, est arrondi et ramené dans \[0, 100] ; une entrée qui n'est pas un objet est ignorée ;
  * les implants au-delà du nombre d'emplacements sont ignorés, et retirés à la prochaine sauvegarde.
* **Migration depuis la version 3** : `inventory` absent → inventaire vide, `eddies` et `rent` absents → 0, `cyberware` absent → aucune pièce mère ; le fichier est réécrit en version 4 à la prochaine sauvegarde.
* **Histoires** (`stories`, depuis la version 5) : toujours écrit, y compris vide. Au chargement, une entrée qui n'est pas un objet JSON, dont le titre ou la description est absent ou blanc, ou dont le titre reprend celui d'une histoire précédente, est ignorée (et retirée à la prochaine sauvegarde).
* **Migration depuis la version 4** : `stories` absent → aucune histoire ; le fichier est réécrit en version 5 à la prochaine sauvegarde.
* Sauvegarde automatique à chaque modification (et à la fermeture de la fenêtre), y compris après l'ajout ou la suppression d'une arme, une attaque qui consomme des munitions et un rechargement, ainsi qu'après l'ajout ou la suppression d'un objet d'inventaire et chaque modification des eddies ou du loyer, de l'installation d'une pièce mère et de l'ajout ou du retrait d'un implant, ainsi qu'après l'ajout, la modification ou la suppression d'une histoire. Écriture atomique via `QSaveFile`.

## Écrans

### 0\. Fenêtre principale (`MainFrame`)

* Ouverte **maximisée** au démarrage ; c'est la seule fenêtre de l'application. La fermer (croix de la fenêtre ou **Fichier › Quitter**) quitte l'application, après avoir fermé (et donc sauvegardé) toutes les fiches ouvertes.
* Barre de menus avec un unique menu **« Fichier »** :
  * **« Créer un personnage… »** (Ctrl+N) : demande le nom dans une boîte de saisie. Annuler ne crée rien ; un nom vide ou déjà pris affiche le message d'erreur et redemande le nom. En cas de succès, la fiche s'ouvre dans un nouvel onglet.
  * **« Sélectionner un personnage… »** (Ctrl+O) : ouvre la fenêtre de sélection en **modal** (la fenêtre principale reste visible mais inaccessible tant que le dialogue est ouvert). Le personnage choisi (ou créé) s'ouvre dans un onglet et le dialogue se ferme.
  * **« Quitter »** (Ctrl+Q) : ferme l'application.
* Zone centrale : un `QTabWidget`, un onglet par fiche ouverte (plusieurs fiches simultanées), dont le titre est le **nom du personnage** (mis à jour au renommage). Chaque onglet a une **croix** qui ferme la fiche (avec sauvegarde). Les onglets peuvent être réordonnés. Sans fiche ouverte, la zone est vide.
* Ouvrir un personnage dont la fiche est déjà ouverte active simplement son onglet.

### 1\. Fenêtre de sélection (`CharacterSelectDialog`)

* Liste des personnages existants, triée par nom.
* Champ texte « Nom » + bouton **Créer** : crée un personnage avec ce nom et ouvre la fiche. Refus avec message clair si le nom est vide ou déjà pris.
* Bouton **Ouvrir** (et double-clic sur un élément) : ouvre la fiche du personnage sélectionné.
* Bouton **Supprimer** : demande confirmation (« Supprimer définitivement <nom> ? ») puis supprime le fichier.
* **Ouvrir** et **Supprimer** sont désactivés tant qu'aucun personnage n'est sélectionné.
* **Supprimer** est refusé (« Fermez d'abord la fiche de <nom>. ») si la fiche du personnage est ouverte dans un onglet.
* À l'ouverture (ou la création) d'un personnage, ce dialogue se ferme et la fiche s'ouvre dans un onglet de la fenêtre principale.

### 2\. Fiche de personnage (`CharacterSheetWindow`)

Mise en page inspirée de la fiche papier de Cyberpunk RED. Disposition verticale (`QVBoxLayout`), de haut en bas :

1. **Identité** : bloc fixe, il ne défile pas.

   * **Nom** : `QLineEdit` éditable (renommage, même contrôle d'unicité ; en cas de conflit, le nom précédent est restauré avec un message).
   * **Classe** : `QComboBox` avec les 10 classes.
   * **Capacité de rôle** : bouton dont le libellé est le nom de la capacité de la classe choisie. Le libellé change automatiquement quand la classe change ; il n'est pas éditable.
   * **Rang** : `ArrowSpinBox` 0–10 à côté de la capacité.
   * **Initiative** : bouton.
2. **Caractéristiques** : bloc fixe, il ne défile pas. Grille `QGridLayout` de 2 lignes × 5 colonnes de même largeur :

   |         | Col. 1 | Col. 2 | Col. 3 | Col. 4 | Col. 5 |
   |-|-|-|-|-|-|
   | Ligne 1 | INT    | REF    | DEX    | TECH   | COOL   |
   | Ligne 2 | WILL   | LUCK   | MOVE   | BODY   | EMP    |

   Chaque cellule contient le libellé « Nom (CODE) » puis un `ArrowSpinBox` 0–10, centré verticalement. LUCK et EMP utilisent le contrôle `StatPairEditor`, sur une seule ligne : « Actuelle : » [valeur actuelle][▲▼] « Initiale : » [valeur initiale][▲▼]. Chaque champ est un `ArrowSpinBox` (voir « Champs numériques »). Les deux valeurs sont indépendantes : la valeur actuelle peut dépasser la valeur initiale.
3. **Compétences, armes, inventaire, cybermatériel et histoires** : un `QTabWidget` (`skillsTabs`) qui prend toute la hauteur restante (facteur d'étirement 1), avec cinq onglets dans cet ordre :
   * **« Compétences »** : les compétences (voir plus bas) dans une `QScrollArea` (`widgetResizable`) ;
   * **« Armes »** : la page des armes (voir « Onglet Armes »), elle aussi dans une `QScrollArea` (`widgetResizable`) ;
   * **« Inventaire »** : la page de l'inventaire (voir « Onglet Inventaire »), elle aussi dans une `QScrollArea` (`widgetResizable`) ;
   * **« Cybermatériel »** : la page du cybermatériel (voir « Onglet Cybermatériel »), elle aussi dans une `QScrollArea` (`widgetResizable`) ;
   * **« Histoires »** : la page des histoires (voir « Onglet Histoires »), elle aussi dans une `QScrollArea` (`widgetResizable`).

   Ces cinq zones sont les **seules** zones défilantes, et seulement verticalement : barre horizontale `ScrollBarAlwaysOff`, barre verticale `ScrollBarAsNeeded`. L'onglet actif à l'ouverture est « Compétences » ; il n'est pas sauvegardé.

#### Taille minimale et redimensionnement

* **Aucune taille n'est codée en dur en pixels** : tout dérive des `sizeHint` / `minimumSizeHint`, des `QFontMetrics` et des métriques du style.
* **Identité et caractéristiques** sont toujours entièrement visibles, sans texte tronqué ni masqué. Leurs layouts sont en `QLayout::SetMinimumSize`. Les champs (nom, classe, capacité, rang) s'élargissent avec la fenêtre jusqu'à une largeur maximale raisonnable et peuvent rétrécir jusqu'à leur `minimumSizeHint()`, jamais en dessous. La largeur minimale du bouton de capacité correspond au **libellé le plus long** des 10 capacités : changer de classe n'agrandit pas la fenêtre et ne tronque rien.
* **Zone des compétences** : les 3 colonnes sont toujours entièrement visibles en largeur. La largeur minimale de la `QScrollArea` vaut `minimumSizeHint().width()` du contenu, plus `PM_ScrollBarExtent`, plus le cadre. Elle est recalculée à chaque `LayoutRequest` du contenu (ajout ou suppression d'une sous-compétence, par exemple). La hauteur minimale permet de voir environ 5 lignes de compétences.
* **Zone des armes** : même règle, avec le contenu de la page « Armes » (recalculée à l'ajout ou à la suppression d'une arme).
* **Zone de l'inventaire** : même règle, avec le contenu de la page « Inventaire ». Les titres et descriptions longs passent à la ligne au lieu d'élargir la fenêtre.
* **Zone du cybermatériel** : même règle, avec le contenu de la page « Cybermatériel » (recalculée à chaque modification). Les noms et descriptions d'implants passent à la ligne.
* **Zone des histoires** : même règle, avec le contenu de la page « Histoires ». Les titres et descriptions longs passent à la ligne au lieu d'élargir la fenêtre.
* **Onglets** : la largeur minimale du `QTabWidget` est le maximum de celles de ses pages (son `QStackedLayout` tient compte de la page masquée). Changer d'onglet ne redimensionne jamais la fenêtre et ne fait jamais apparaître de défilement horizontal.
* **Fenêtre** : sa taille minimale découle des layouts (`SetMinimumSize`). Un `resize()` plus petit est refusé. À l'ouverture, elle prend sa taille minimale, agrandie si possible pour montrer toutes les compétences sans défilement, dans la limite de `availableGeometry()` de l'écran.

#### Compétences : trois colonnes à remplissage indépendant

* Les sections (Vigilance, Corps, Contrôle, Éducation, Combat, Représentation, Armes à distance, Social, Technique) gardent l'ordre du catalogue. Chaque section est une `QGroupBox`.
* Elles sont réparties dans **3 colonnes indépendantes** : trois `QVBoxLayout` côte à côte, chacun terminé par un `addStretch()`. Ce n'est pas une grille : les sections ne sont pas alignées d'une colonne à l'autre.
* **Répartition** : `splitIntoColumns` (`core/ColumnSplit`) est une fonction pure. Elle reçoit la hauteur de chaque section, comptée en lignes (1 pour le titre, 1 par compétence, 1 par sous-compétence existante), et renvoie l'indice de colonne de chaque section. Parmi tous les découpages contigus, elle retient celui qui minimise la colonne la plus haute, puis l'écart entre la plus haute et la plus basse. Une section n'est jamais coupée. Aucune colonne n'est vide s'il y a au moins 3 sections.
* La répartition est calculée **une fois, à l'ouverture de la fiche**. Ajouter ou supprimer une sous-compétence modifie la section sur place, sans redistribuer les sections. La fiche suivante rééquilibre les colonnes.
* **Compétence simple** : un bouton « Nom (CODE) » qui lance le jet, puis un `ArrowSpinBox` 0–10 pour le niveau.
* **Compétence mère** (Langue, Science, Expert local, Instrument) :
  * un libellé « Nom (CODE) » **non cliquable** (`QLabel`), qui ne lance aucun jet, et pas de `QSpinBox` ;
  * à la place du `QSpinBox`, un bouton **« + »** (`QToolButton`, de la largeur d'un `QSpinBox` pour garder l'alignement). Il ajoute une sous-compétence vide **sous la mère, après ses sous-compétences existantes**, et donne le focus clavier au champ du nom ;
  * chaque ligne de sous-compétence contient, de gauche à droite et **dans cet ordre exact** :
    1. un retrait d'environ deux largeurs de caractère (`QFontMetrics`) ;
    2. un `QLineEdit` pour le nom, avec le texte indicatif « Nom… ». Il prend l'espace disponible ;
    3. un bouton **« − »** (`QToolButton`) ;
    4. un `ArrowSpinBox` 0–10 pour le niveau (mêmes règles que les autres) ;
    5. un bouton **« Jet »** (`QToolButton`, infobulle « Lancer le dé »).
  * Le nom est enregistré sur `editingFinished` (perte de focus ou Entrée), puis la sauvegarde automatique se déclenche.
  * **Clic sur « − »** : si la sous-compétence a un nom non vide ou un niveau supérieur à 0, une confirmation est demandée : « Supprimer la sous-compétence Langue (Japonais) ? » (`QMessageBox::question`, Oui / Non, Non par défaut ; la fonction de confirmation est injectable via `setConfirmHandler` pour les tests). Une sous-compétence vide est supprimée sans confirmation. Après suppression, les autres sous-compétences gardent leur ordre, la sauvegarde se déclenche et la largeur minimale de la zone est recalculée.

#### Onglet Armes

**Barre d'ajout** (en haut de page) :

* Une `QComboBox` (`weaponTypeCombo`) liste toutes les armes du catalogue, **groupées par catégorie** : « Mêlée » (de la plus légère à la plus lourde), puis « Distance » (dans l'ordre du catalogue). Les titres de catégorie sont des éléments **non sélectionnables** (désactivés, en gras, dans le `QStandardItemModel` de la liste) ; la navigation au clavier les saute. Le premier élément sélectionnable est choisi par défaut.
* Un bouton **« Ajouter l'arme sélectionnée »** (`QToolButton`, `addWeapon`) juste à côté ajoute au personnage l'arme sélectionnée, avec un **chargeur plein** pour une arme à distance.

**Table des armes** : sous la barre d'ajout, deux `QGroupBox`, **« Armes de mêlée »** puis **« Armes à distance »**. Chacune contient une ligne d'en-tête (titres des colonnes) puis une ligne par arme, dans l'ordre d'ajout ; les colonnes sont alignées (`QGridLayout`). Une section vide affiche « Aucune arme » en gris (rôle `PlaceholderText`).

Les champs non éditables sont des `QLineEdit` en `readOnly` avec `Qt::NoFocus` : ils ne prennent jamais le focus clavier. L'infobulle du nom de l'arme indique sa compétence, sa table de portée et ses modes alternatifs.

* **Ligne d'une arme de mêlée**, de gauche à droite : Nom, Mains, Dégâts (ex. « 2d6 »), Attaques/round, Dissimulable (« Oui » / « Non »), case à cocher **« Viser »**, bouton **« Attaquer »**, bouton **« Dégâts »**, bouton **« − »**.
* **Ligne d'une arme à distance**, de gauche à droite : Nom, Mains, Dégâts, Attaques/round, Dissimulable, Munitions actuelles, Munitions max, bouton **« Recharger »**, **Mode** (`QComboBox` avec « Normal » puis les modes alternatifs de l'arme ; seulement si l'arme en a au moins un, sinon la cellule reste vide), « Viser », « Attaquer », « Dégâts », « − ».
* Pour l'arc / arbalète, les deux champs de munitions affichent « — » et la cellule « Recharger » est vide.

**Suppression (« − »)** : une confirmation est toujours demandée : « Supprimer l'arme Pistolet lourd ? » (`QMessageBox::question`, Oui / Non, Non par défaut ; même fonction de confirmation injectable que pour les sous-compétences, `setConfirmHandler`). Après suppression, la ligne disparaît, les autres armes gardent leur ordre et la sauvegarde se déclenche.

**Munitions et « Recharger »** :

* Le compteur de munitions n'est modifiable que par les attaques et par « Recharger ».
* « Recharger » remet les munitions au maximum du chargeur ; il est désactivé quand le chargeur est déjà plein.
* Coût d'une attaque : 1 munition en mode Normal et en Cartouche de chevrotine ; 10 en Tir automatique et en Tir de suppression. L'arc / arbalète ne consomme rien.
* S'il n'y a pas assez de munitions pour le mode choisi, « Attaquer » est désactivé, avec l'infobulle « Munitions insuffisantes — rechargez ».
* Les munitions sont décomptées au clic sur « Attaquer », avant l'affichage du résultat ; le compteur se met à jour aussitôt.

**Mode, Viser, Dégâts** :

* « Viser » est désactivé (et décoché) en Tir automatique, Tir de suppression et Cartouche de chevrotine.
* En Tir de suppression, « Dégâts » est désactivé, avec l'infobulle « Le tir de suppression n'inflige pas de dégâts ».
* « Dégâts » ne consomme pas de munitions et ne dépend pas d'une attaque précédente.
* Le mode et l'état de « Viser » de chaque ligne ne sont pas sauvegardés (Normal et décoché à l'ouverture). Ils sont conservés quand une autre arme est ajoutée ou supprimée.

#### Onglet Inventaire

* **En haut de page**, un bouton **« Ajouter un objet dans l'inventaire »** (`QToolButton`, `addItem`, infobulle « Ajouter un objet ») ouvre une pop-up modale **« Ajouter un objet »** (`InventoryItemDialog`) :
  * « Titre : » `QLineEdit` (obligatoire) et « Description : » `QPlainTextEdit` multiligne (facultative), puis OK / Annuler ;
  * **OK** est désactivé tant que le titre est vide ou ne contient que des espaces ;
  * à la validation, l'objet est ajouté en fin de liste (titre sans espaces aux extrémités, description sans espaces ni lignes vides finales) et la sauvegarde se déclenche ; si la pop-up est annulée ou fermée, **rien n'est créé** ;
  * la pop-up est injectable via `setItemEditor` pour les tests.
* **Tableau** : une `QGroupBox` « Objets » contenant une ligne d'en-tête (« Titre », « Description ») puis une ligne par objet, dans l'ordre d'ajout (`QGridLayout`, colonnes alignées). Chaque ligne contient, de gauche à droite : un bouton **« − »** (`QToolButton`), le **titre**, puis la **description**. Titre et description sont des `QLabel` encadrés, en texte brut, avec retour à la ligne automatique, sélectionnables à la souris ; la colonne description prend l'espace restant. Un inventaire vide affiche « Aucun objet » en gris (rôle `PlaceholderText`).
* **Suppression (« − »)** : une confirmation est toujours demandée : « Supprimer l'objet Medkit ? » (même fonction de confirmation injectable, `setConfirmHandler`). Après suppression, les autres objets gardent leur ordre et la sauvegarde se déclenche.
* Les objets ne sont pas modifiables après création (les supprimer puis les recréer).
* **Finances**, en bas de page (sous les objets, après l'espace extensible) : une `QGroupBox` « Finances » avec un `QFormLayout` de deux champs modifiables, dans cet ordre :
  * « Eddies : » (`eddiesSpin`) : l'argent disponible, en Eurodollars (infobulle « Argent disponible, en Eurodollars (aussi appelé ED ou eddies) ») ;
  * « Loyer mensuel : » (`rentSpin`) : le montant à payer chaque mois.

  Ce sont des `ArrowSpinBox` de 0 à 999 999 999, suffixe « ED », séparateurs de milliers affichés, protégés par `WheelGuard`. Toute modification est enregistrée. Aucun calcul automatique (le loyer n'est jamais déduit des eddies).

#### Onglet Cybermatériel

* **En haut de page**, en gras : « Perte d'humanité totale : N » (`humanityTotal`), somme des pertes d'humanité de tous les implants, mise à jour à chaque ajout ou retrait.
* **Sections** : les 12 sections du catalogue, dans son ordre, dans une **grille de 3 colonnes** (4 lignes : Kit cyberaudio, Cyberœil droit, Cyberœil gauche ; Cyberbras droit, Cyberbras gauche, Câblage neural ; Cyberjambe droite, Cyberjambe gauche, Cyberimplants internes ; Cyberimplants externes, Cyberfashion, Cyborgimplants). Les colonnes ont la même largeur et chaque section est alignée en haut de sa cellule. Chaque section est une `QGroupBox` (`cyber_<id>`) qui contient :
  * une ligne d'en-tête : une **case à cocher** portant le nom de la pièce mère, en gras (cochée = pièce mère installée), le nombre d'emplacements occupés « 1/4 », puis un bouton **« + »** (`QToolButton`) ;
  * une ligne par emplacement : pour chaque implant, dans l'ordre d'ajout, un bouton **« − »**, le **nom** (retour à la ligne automatique) et la **perte d'humanité** alignée à droite (« −7 HUM », infobulle « Perte d'humanité »), puis, si elle n'est pas vide, la **description** sous le nom, en gris ; puis « Emplacement libre » en gris pour chaque emplacement restant.
* **Pièce mère non installée** : les emplacements sont affichés grisés (désactivés) et « + » est désactivé (infobulle « Installez d'abord la pièce mère »).
* **Cocher** la case installe la pièce mère : « + » devient actif s'il reste un emplacement. **Décocher** n'est possible que si la section ne contient aucun implant : tant qu'elle en contient, la case est désactivée (infobulle « Retirez d'abord les implants de cette section »).
* **« + »** ouvre une pop-up modale « Ajouter un implant — <pièce mère> » (`ImplantDialog`) : « Nom : » (`QLineEdit`, obligatoire), « Perte d'humanité : » (`ArrowSpinBox` 0–100), « Description : » (`QPlainTextEdit` multiligne, facultative), puis OK / Annuler. OK est désactivé tant que le nom est vide ou blanc. À la validation, l'implant est ajouté dans le premier emplacement libre (nom sans espaces aux extrémités, description sans espaces ni lignes vides finales) ; si la pop-up est annulée, **rien n'est créé**. « + » est désactivé quand tous les emplacements sont occupés (infobulle « Tous les emplacements sont occupés »). La pop-up est injectable via `setImplantEditor` pour les tests.
* **« − »** demande toujours confirmation : « Retirer l'implant Lance-grappin de Cyberbras droit ? » (même fonction injectable, `setConfirmHandler`). Après retrait, les autres implants gardent leur ordre.
* Toute modification est enregistrée. Les implants ne sont pas modifiables après création (les retirer puis les recréer).

#### Onglet Histoires

* **En haut de page**, un bouton **« Ajouter une histoire »** (`QPushButton`, `addStory`) ouvre une pop-up modale **« Ajouter une histoire »** (`StoryDialog`) :
  * « Titre : » `QLineEdit` et « Description : » `QPlainTextEdit` multiligne, **tous deux obligatoires**, puis OK / Annuler ;
  * **OK** est désactivé tant que le titre ou la description est vide ou blanc ;
  * si le titre est déjà utilisé par une autre histoire du personnage (même règle que le modèle : sans les espaces aux extrémités, sans tenir compte de la casse), valider affiche « Le titre « X » est déjà utilisé par une autre histoire. » et **la pop-up reste ouverte** ;
  * sinon l'histoire est ajoutée en fin de liste (titre sans espaces aux extrémités, description sans espaces ni lignes vides finales) et la sauvegarde se déclenche ; si la pop-up est annulée ou fermée, **rien n'est créé** ;
  * la pop-up est injectable via `setStoryEditor` pour les tests (la fiche revérifie l'unicité et avertit si besoin).
* **Liste** : une histoire par bloc encadré (`StoryWidget`), dans l'ordre d'ajout, empilés verticalement. Une page vide affiche « Aucune histoire » en gris (rôle `PlaceholderText`). Chaque bloc contient :
  * une ligne d'en-tête, de gauche à droite : une **flèche** (`QToolButton`, `storyToggle`), le **titre** en gras (prend la largeur restante), puis un bouton **« − »** (`storyRemove`) tout à droite ;
  * en dessous, la **description**, en texte brut avec retour à la ligne, en retrait sous le titre.
* **Flèche** : deux états. Par défaut la flèche pointe **vers le haut** et la description est affichée (infobulle « Masquer la description ») ; un clic masque la description et la flèche pointe **vers le bas** (infobulle « Afficher la description ») ; un nouveau clic revient à l'état initial. L'état est conservé quand la liste est reconstruite (ajout ou suppression d'une autre histoire) mais **n'est pas sauvegardé** : toutes les histoires sont dépliées à l'ouverture de la fiche.
* **Édition en place** (contrôle `EditableLabel`) : le titre et la description s'affichent comme des libellés ; **un clic** les transforme en champ d'édition (`QLineEdit` pour le titre, texte sélectionné ; `QTextEdit` en texte brut pour la description, qui grandit avec son contenu, curseur à la fin). La modification est validée par Entrée (titre) ou Ctrl+Entrée (description), ou quand le champ perd le focus (sauf ouverture d'un menu contextuel ou passage à une autre application) ; Échap annule et restaure le texte. Une fois validée :
  * **titre** : enregistré s'il est non vide et unique (la casse de son propre titre peut changer) ; un titre déjà utilisé par une autre histoire est refusé avec le message « Le titre « X » est déjà utilisé par une autre histoire. » et l'ancien titre est réaffiché ; un titre vide est refusé sans message ;
  * **description** : enregistrée si elle n'est pas vide, sinon l'ancienne est réaffichée ;
  * le message d'avertissement est injectable via `setWarningHandler`.
* **Suppression (« − »)** : une confirmation est toujours demandée : « Supprimer l'histoire Enfance ? » (`setConfirmHandler`). Après suppression, les autres histoires gardent leur ordre et la sauvegarde se déclenche.
* À la fermeture de la fiche, un titre ou une description en cours d'édition est validé puis enregistré.

#### Champs numériques (`ArrowSpinBox`)

* Tous les champs numériques de l'application (rang, caractéristiques, valeurs actuelle et initiale de LUCK / EMP, niveaux de compétence et de sous-compétence, eddies, loyer, perte d'humanité d'un implant) sont des `ArrowSpinBox`, une sous-classe de `QSpinBox`. On ne crée jamais de `QSpinBox` nu.
* Les boutons du style sont masqués (`NoButtons`). À droite du champ, deux boutons flèche (`QToolButton`, ▲ au-dessus de ▼) sont **superposés verticalement** et occupent toute la hauteur. Chacun fait ±1, se répète si on le maintient enfoncé et ne prend pas le focus. Une flèche est désactivée quand le pas correspondant est impossible (borne atteinte, champ en lecture seule).
* Les flèches sont des enfants du champ : la molette au-dessus d'elles remonte au champ et reste bloquée par `WheelGuard`.

#### Molette de la souris

* La molette ne modifie **jamais** la valeur d'un `QSpinBox` (caractéristiques, rang, niveaux de compétence et de sous-compétence, eddies, loyer), ni la sélection d'une `QComboBox` (classe, liste d'ajout d'arme, mode de tir), que le champ ait le focus ou non.
* La mise en œuvre est un seul filtre d'événements réutilisable, `WheelGuard`. Il est installé sur chaque `QSpinBox` et chaque `QComboBox` à leur création (y compris pour les sous-compétences et les armes ajoutées), qui passent en `Qt::StrongFocus`. Il intercepte `QEvent::Wheel` et l'envoie au viewport de la `QScrollArea` parente s'il y en a une : la liste des compétences ou des armes défile normalement au-dessus d'un champ. Dans les blocs fixes, l'événement est ignoré.
* Le clavier (flèches, saisie) et les boutons flèche des `ArrowSpinBox` restent actifs.

#### Perte de focus au clic dans le vide

* Un clic dans un espace vide de la fiche (fond, marges, titres de section, libellés) retire le focus du `QLineEdit` actif (nom du personnage ou d'une sous-compétence). Cela déclenche les mêmes traitements qu'un `editingFinished` : validation du renommage, enregistrement du nom de la sous-compétence.
* La mise en œuvre passe par le widget central et le contenu des deux `QScrollArea`, qui sont en `Qt::ClickFocus`. Les `QLabel` ne prennent jamais le focus. Les boutons et les `QSpinBox` fonctionnent normalement.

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

Total = 1d10 (avec critiques) + valeur actuelle de la caractéristique de la **compétence mère** (INT pour Langue, Science et Expert local ; TECH pour Instrument) + niveau de la sous-compétence.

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

### Jets d'armes

Tous les jets de 1d10 suivent la règle commune des critiques ; les critiques apparaissent comme pour les compétences (`10(1d10) + 4(1d10) + …`, `1(1d10) - 7(1d10) + …`). La caractéristique et le niveau de compétence sont lus dans le personnage au moment du clic. Tout le calcul est dans `WeaponAttack` et tout le texte dans `RollFormatter::weaponAttack` / `weaponDamage`. Le titre de la pop-up est « Attaque » ou « Dégâts ».

Les lignes suivant la ligne de résultat sont des lignes de détail (`RollText::details`), dans l'ordre indiqué.

#### Viser

Si « Viser » est coché (mode Normal uniquement), le total reçoit **−8**, affiché `- 8(Visée)` à la fin du détail, et la ligne « Tir visé : une seule attaque ce tour (tête, objet tenu ou jambe). » est ajoutée.

#### Attaque de mêlée

Total = 1d10 + DEX + niveau en Arme de mêlée [− 8 si Viser].

```
Attaque avec Batte de baseball : 6(1d10) + 5(DEX) + 3(Arme de mêlée) = 14
Le défenseur oppose DEX + Esquive + 1d10 (l'attaque touche si 14 est strictement supérieur).
```
Avec Viser : `Attaque avec Batte de baseball : 6(1d10) + 5(DEX) + 3(Arme de mêlée) - 8(Visée) = 6`, puis la ligne du défenseur, puis la ligne « Tir visé ».

#### Attaque à distance

**Mode Normal** : total = 1d10 + REF + niveau dans la compétence de l'arme [− 8 si Viser]. Les tranches viennent de la table de portée de l'arme.
```
Attaque avec Fusil d'assaut : 7(1d10) + 6(REF) + 3(Armes d'épaule) = 16
Portées touchées : 13–25 m (DV 15), 26–50 m (DV 13), 51–100 m (DV 15)
Portées manquées : 0–6 m (DV 17), 7–12 m (DV 16), 101–200 m (DV 20), 201–400 m (DV 25), 401–800 m (DV 30)
Un défenseur avec REF 8 ou plus peut esquiver (DEX + Esquive + 1d10) au lieu du DV.
```
* Les tranches sont dans l'ordre croissant de distance ; elles peuvent ne pas être contiguës (tables du fusil d'assaut, du fusil de précision).
* Les tranches hors de portée ne sont listées nulle part. Si la table en contient, on ajoute `Hors de portée au-delà de 200 m.`, avec la borne haute de la dernière tranche à portée (200 m pour un pistolet).
* Aucune tranche touchée : `Portées touchées : aucune` (de même `Portées manquées : aucune`).
* Lance-grenades et lance-roquettes : ligne « Explosion : zone de 10 m × 10 m autour du point d'impact. ».
* Ordre des lignes : touchées, manquées, hors de portée, explosion, tir visé, puis le rappel d'esquive en dernier.

**Mode Tir automatique** (PM, PM lourd, fusil d'assaut) : total = 1d10 + REF + niveau en **Tir automatique**. Pas de visée, pas de rappel d'esquive. Le multiplicateur de chaque tranche touchée vaut `min(total − DV, plafond)` (×3 pour les PM, ×4 pour le fusil d'assaut).
```
Tir automatique avec Pistolet-mitrailleur : 8(1d10) + 6(REF) + 4(Tir automatique) = 18
Portées touchées : 7–12 m (DV 17, multiplicateur ×1)
Portées manquées : 0–6 m (DV 20), 13–25 m (DV 20), 26–50 m (DV 25), 51–100 m (DV 30)
Hors de portée au-delà de 100 m.
```

**Mode Tir de suppression** (mêmes armes) : total = 1d10 + REF + niveau en Tir automatique. Pas de visée, pas de dégâts.
```
Tir de suppression avec Fusil d'assaut : 5(1d10) + 6(REF) + 4(Tir automatique) = 15
Chaque cible à pied, à découvert, à 25 m ou moins et en ligne de vue fait WILL + Concentration + 1d10 contre 15.
En cas d'échec, elle doit utiliser sa prochaine action de mouvement pour se mettre à couvert.
```
(La caractéristique est affichée avec son code, `WILL`, comme partout dans l'application.)

**Mode Cartouche de chevrotine** (fusil à pompe) : total = 1d10 + REF + niveau en Armes d'épaule. Pas de visée.
```
Cartouche de chevrotine avec Fusil à pompe : 6(1d10) + 5(REF) + 4(Armes d'épaule) = 15
Touche (DV 13) : toutes les cibles visibles à 6 m ou moins devant vous subissent 3d6 (un seul jet pour toutes).
```
Si le total est inférieur ou égal à 13 : `Manqué (DV 13).`

#### Dégâts

`DiceRoller::rollD6(count)` renvoie la liste des dés. Le bouton « Dégâts » lance les dés du mode sélectionné et affiche chaque dé :

* **Mode Normal** (mêlée et distance) : `Nd6` de l'arme. `Dégâts de Pistolet lourd : 4 + 6 + 2 (3d6) = 12`
* **Tir automatique** : `2d6`, puis le résultat pour chaque multiplicateur jusqu'au plafond :
  ```
  Dégâts de Fusil d'assaut (tir automatique) : 3 + 5 (2d6) = 8
  ×1 = 8, ×2 = 16, ×3 = 24, ×4 = 32 (utilisez le multiplicateur indiqué par l'attaque)
  ```
* **Cartouche de chevrotine** : `3d6`, même format que le mode Normal : `Dégâts de Fusil à pompe (cartouche de chevrotine) : 1 + 2 + 3 (3d6) = 6`
* **Tir de suppression** : pas de dégâts (bouton désactivé).
* **Blessure critique** : si au moins **deux dés** font 6 (y compris 6 + 6 en tir automatique), ligne « Blessure critique ! +5 dégâts bonus (appliqués directement aux PV, sans tenir compte de l'armure). »
* **Armes de mêlée** : dernière ligne « Les armes de mêlée ignorent la moitié de la protection (SP) de l'armure. »

### Affichage

* Chaque jet ouvre une pop-up modale (`QMessageBox::information`) avec en titre le type de jet et, en corps, la ligne détaillée ci-dessus, suivie des éventuelles lignes de détail (séparées par `<br>`). Le total est mis en évidence (gras). La fonction d'affichage est injectable (`setRollHandler`) pour les tests.
* Les chaînes de résultat sont produites uniquement par `RollFormatter` (testable sans UI).

## Tests attendus (Qt Test)

* **Dés** (avec source aléatoire simulée) :

  * jet normal (ex. 6) → pas de second dé ;
  * 10 puis 3 → valeur 13 ;
  * 1 puis 5 → valeur -4 ;
  * 10 puis 10 → valeur 20, pas de troisième jet ;
  * 1 puis 1 → valeur 0, pas de troisième jet ;
  * la source par défaut ne renvoie que des valeurs entre 1 et 10 (échantillon de 10 000 tirages) ;
  * `rollD6` renvoie les dés de la source injectée, et la source par défaut reste entre 1 et 6.
* **Formatage** : les formats compétence, sous-compétence (`Langue (Japonais)` et `Langue (sans nom)`), capacité de rôle et initiative, chacun dans les trois cas (normal, 10, 1), produisent exactement les chaînes de la section « Jets de dés ». Un jet de sous-compétence utilise la caractéristique de la mère. Chaque format d'arme (mêlée avec et sans visée et critiques, distance normale, hors de portée, aucune portée touchée, explosion, tir automatique, tir de suppression, cartouche touchée et manquée, dégâts normaux, en tir automatique et en cartouche, blessure critique) produit exactement la chaîne attendue.
* **Armes** (`tst_weapons`) :
  * catalogue : 12 armes de mêlée et 11 armes à distance ; compétence, caractéristique et table de portée valides ; tables conformes à « Seuils de difficulté » ;
  * tranches : total 16 au fusil d'assaut → 13–25, 26–50, 51–100 ; total égal au DV → manqué ; tranches « — » exclues et limite « au-delà de » correcte ; aucune tranche touchée ;
  * tir automatique : multiplicateur `min(total − DV, plafond)`, plafonds ×3 et ×4, coût de 10, refus avec moins de 10 munitions ;
  * visée impossible hors du mode Normal ;
  * munitions : −1 par tir, Recharger remet au maximum, attaque impossible à 0, l'arc ne consomme rien, exemplaires indépendants ;
  * blessure critique avec deux 6 ou plus, absente avec un seul.
* **Personnage** :
  * bornes 0–10 appliquées ;
  * changement de classe → capacité de rôle mise à jour ;
  * chaque compétence du catalogue a une caractéristique associée ;
  * LUCK et EMP gardent deux valeurs bornées et indépendantes ;
  * un jet de Conversation utilise EMP actuelle ;
  * une compétence mère n'a pas de niveau ;
  * sous-compétences : ajout, ordre conservé, niveau borné, suppression ;
  * inventaire : ajout, ordre conservé, suppression, position invalide ignorée ;
  * eddies et loyer : 0 par défaut, bornés à \[0, `kMaxMoney`], conservés par l'aller-retour JSON au-delà de 1 000 000.
* **Cybermatériel** (`tst_cyberware`) :
  * catalogue : 12 sections, noms et nombres d'emplacements conformes, identifiants retrouvés ;
  * par défaut, aucune pièce mère et aucun implant ;
  * pas d'implant dans une section inactive ; pas plus d'implants que d'emplacements ;
  * perte d'humanité bornée à \[0, 100] et totalisée ;
  * désactivation refusée tant que la section n'est pas vide ; retrait en gardant l'ordre ; position invalide ignorée ;
  * aller-retour JSON (12 sections toujours écrites) ; chargement tolérant (implants dans une section inactive → active, implants en trop ignorés, valeurs hors bornes, entrées et sections inconnues ignorées, clé `cyberware` absente).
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
  * migration d'un fichier v1 (LUCK/EMP, anciennes valeurs des compétences mères) ;
  * aller-retour v3 des armes (munitions, plusieurs exemplaires, pas d'`ammo` sans chargeur) ; migration v2 (aucune arme) ; type inconnu ignoré ; `ammo` absent = plein ; `ammo` hors bornes ramené dans les bornes ;
  * aller-retour v4 de l'inventaire ; `inventory` toujours écrit ; migration v3 (inventaire vide) ; champs absents = `""` ; entrées non-objets ignorées ;
  * aller-retour des eddies et du loyer ; absents = 0 ; valeurs négatives, trop grandes, décimales ou non numériques corrigées ;
  * aller-retour v5 des histoires ; `stories` toujours écrit ; migration v4 (aucune histoire) ; entrées non-objets, champs vides et titres en doublon ignorés.
* **Histoires** (`tst_character`) : ajout avec nettoyage des champs ; refus des champs vides et des titres en doublon (espaces, casse) ; renommage refusé vers le titre d'une autre histoire, accepté pour un changement de casse de son propre titre ; description vide refusée ; suppression hors bornes sans effet.
* **Interface** (`tst_sheet`, `QTest` sur la fenêtre, plateforme `offscreen`) :
  * ordre identité / caractéristiques / onglets (« Compétences », « Armes », « Inventaire », « Cybermatériel » puis « Histoires », « Compétences » actif) et grille 2 × 5 ;
  * un `QWheelEvent` sur un `QSpinBox` ou sur la `QComboBox` ne change pas leur valeur ;
  * un clic sur le fond ou sur un libellé retire le focus du nom ;
  * « + » ajoute une ligne en retrait sous la bonne mère, avec les contrôles dans l'ordre nom, « − », niveau, jet ;
  * « − » supprime sans confirmation une sous-compétence vide, et demande confirmation (via `setConfirmHandler`) pour une sous-compétence renseignée ;
  * à la taille minimale, les 3 colonnes tiennent dans le viewport sans barre horizontale, et chaque `QLabel`, `QPushButton` et `QComboBox` de l'identité et des caractéristiques est entièrement visible et au moins à sa `minimumSizeHint()` ;
  * la fenêtre refuse un `resize()` plus petit que sa taille minimale ;
  * la liste d'ajout d'arme ne permet pas de sélectionner un titre de catégorie (ni au clavier, ni à la molette) ;
  * le bouton « Ajouter l'arme sélectionnée » ajoute la bonne arme dans la bonne section, avec un chargeur plein ;
  * « − » demande confirmation (via `setConfirmHandler`) puis supprime ;
  * « Recharger » est désactivé quand le chargeur est plein ; 8 tirs vident un pistolet lourd et désactivent « Attaquer » ; la visée ajoute `- 8(Visée)` ;
  * en tir automatique, « Viser » est désactivé et une attaque consomme 10 munitions ; en tir de suppression, « Dégâts » est désactivé ;
  * inventaire : « Aucun objet » au départ ; le bouton « Ajouter un objet dans l'inventaire » validé ajoute une ligne « − », titre, description et sauvegarde ; annulé, il n'ajoute rien ; « − » demande confirmation puis supprime en gardant l'ordre ; dans la pop-up, OK est désactivé tant que le titre est vide ou blanc ;
  * « Finances » est sous les objets, dans la page Inventaire, avec Eddies puis Loyer, tous deux suffixés « ED » ; une modification est enregistrée et la molette ne change pas les valeurs ;
  * cybermatériel : 12 sections dans l'ordre en grille de 3 colonnes, toutes inactives au départ (« + » désactivé, emplacements libres grisés) ; total d'humanité au-dessus ; cocher active « + » ; un implant ajouté s'affiche avec nom, « −7 HUM » et description, met à jour « 1/4 » et le total, est enregistré, et désactive la case ; pop-up annulée → rien ; section pleine → « + » désactivé ; « − » demande confirmation, retire en gardant l'ordre, et la case redevient décochable une fois la section vide ; dans la pop-up, OK désactivé tant que le nom est vide, perte d'humanité 0–100 ;
  * histoires : « Aucune histoire » au départ ; le bouton validé ajoute un bloc (flèche à gauche du titre, « − » à droite, description dessous) et sauvegarde ; annulé → rien ; titre en doublon → avertissement, rien n'est ajouté ; un clic sur le titre ouvre un `QLineEdit`, Entrée enregistre le titre nettoyé, un doublon est refusé avec avertissement, un titre vide est refusé, Échap annule ; la description s'édite de même (Ctrl+Entrée) et une description vide est refusée ; la flèche pointe vers le haut quand la description est affichée et vers le bas quand elle est masquée, et l'état survit à la suppression d'une autre histoire ; « − » demande confirmation puis supprime ; fermer la fiche enregistre une description en cours d'édition ; dans la pop-up, OK désactivé tant qu'un champ est vide, titre pris → avertissement et pop-up toujours ouverte ;
  * passer d'un onglet à l'autre ne change pas la taille de la fenêtre, et aucune des cinq zones n'a de barre horizontale.

## Critères de réussite de la v1

* `cmake -B build \\\&\\\& cmake --build build \\\&\\\& ctest --test-dir build` passe sans erreur ni avertissement (`-Wall -Wextra` / `/W4`).
* On peut créer un personnage, fermer l'application, la relancer, le retrouver avec toutes ses valeurs, et le supprimer.
* Chaque bouton de compétence et de sous-compétence, la capacité de rôle et l'initiative affichent un résultat au format exact décrit ci-dessus.
* En réduisant la fenêtre au maximum, l'identité et les caractéristiques restent lisibles sans texte coupé, les 3 colonnes de compétences restent visibles en largeur, et seule la zone des compétences défile verticalement. La molette ne modifie aucune valeur.
* On peut ajouter « Japonais » sous Langue, lui donner un niveau, lancer son jet, fermer l'application, le retrouver, puis le supprimer avec « − ». Un personnage enregistré au format v1 s'ouvre sans perte.
* On peut passer de l'onglet « Compétences » à l'onglet « Armes » et inversement ; l'identité et les caractéristiques restent visibles.
* On peut ajouter un pistolet lourd, tirer jusqu'à vider son chargeur (8 tirs), constater qu'« Attaquer » se désactive, recharger, puis le supprimer.
* Une attaque au fusil d'assaut affiche le détail du jet et les portées touchées et manquées, conformes à la table. Cocher « Viser » ajoute `- 8(Visée)` au détail. Le tir automatique consomme 10 munitions et indique un multiplicateur par tranche touchée.
* Les armes et leurs munitions sont retrouvées après redémarrage ; un personnage au format v2 s'ouvre sans perte.
* Dans l'onglet « Inventaire », on peut ajouter un objet avec un titre et une description multiligne, annuler un ajout sans rien créer, retrouver les objets après redémarrage, puis les supprimer avec « − ». On peut saisir ses eddies et son loyer en bas de page et les retrouver après redémarrage. Un personnage au format v3 s'ouvre sans perte.
* Dans l'onglet « Cybermatériel », on peut installer un cyberbras droit, y ajouter jusqu'à 4 implants avec leur perte d'humanité, voir le total se mettre à jour, retrouver le tout après redémarrage, retirer les implants puis désinstaller le cyberbras (impossible tant qu'il contient des implants).
* Dans l'onglet « Histoires », on peut ajouter une histoire avec un titre et une description multiligne (un titre déjà utilisé est refusé avec un message), modifier son titre et sa description en cliquant dessus, masquer et réafficher sa description avec la flèche, la retrouver après redémarrage, puis la supprimer avec « − ». Un personnage au format v4 s'ouvre sans perte.

## Hors périmètre (v1)

* Points de vie, humanité (au-delà du total de perte d'humanité des implants), armure. Catalogue d'implants, coût et règles d'installation du cybermatériel, cyberpsychose, modification des implants. Historique des transactions, paiement automatique du loyer, dettes. Inventaire structuré (quantités, poids, prix, catalogue d'équipement), modification et réordonnancement des objets. Application automatique des dégâts.
* Armes exotiques, armes des suppléments, variantes nommées (modèles de fabricants). Qualité des armes (médiocre, excellente) et accessoires (lunette, chargeur étendu, etc.). Types de munitions (perforantes, incendiaires, etc.), flèches et leur décompte. Grenades lancées à la main et explosifs. Réordonnancement des armes.
* Suivi des attaques par round (CdT) et de l'esquive. Arts martiaux et bagarre restent des compétences, pas des armes.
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

