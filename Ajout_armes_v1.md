# Ajout des armes (v1)

> Complète `SPEC.md` et `Amelioration_layout_carac_skills_v1.md`. Une fois la fonctionnalité réalisée, intégrer ces règles dans `SPEC.md` (sections « Données du jeu », « Modèle de données », « Persistance », « Fiche de personnage », « Jets de dés » et « Tests attendus »).

## Objectif

Permettre de gérer les armes du personnage avec les règles classiques de Cyberpunk RED (livre de base) : ajout depuis un catalogue, suppression, attaque, dégâts, munitions et rechargement, modes de tir alternatifs, et portées touchées pour les armes à distance.

## 1. Onglets « Compétences » et « Armes »

- La zone des compétences de la fiche devient une zone **« Compétences et armes »** : un `QTabWidget` avec deux onglets, **« Compétences »** et **« Armes »**, dans cet ordre.
- L'onglet « Compétences » contient exactement la zone décrite dans `Amelioration_layout_carac_skills_v1.md` (3 colonnes, défilement vertical seul).
- L'onglet « Armes » contient la page décrite en section 3, elle aussi dans une `QScrollArea` à défilement **vertical uniquement**.
- Le `QTabWidget` occupe toute la hauteur restante sous les caractéristiques (facteur d'étirement 1). Les blocs identité et caractéristiques restent fixes et toujours visibles.
- **Taille minimale** : la largeur minimale du `QTabWidget` est le maximum entre la largeur minimale des 3 colonnes de compétences et celle de la table des armes, plus la barre de défilement verticale et les marges. Changer d'onglet ne doit jamais redimensionner la fenêtre, ni faire apparaître de défilement horizontal. Toutes les règles de la section 1.1 de `Amelioration_layout_carac_skills_v1.md` s'appliquent aux deux onglets.
- Onglet actif à l'ouverture de la fiche : « Compétences ». L'onglet actif n'est pas sauvegardé.
- Les règles de molette (aucun changement de valeur, défilement transmis) et de perte de focus au clic dans le vide s'appliquent aussi à l'onglet « Armes », y compris aux `QComboBox` qu'il contient.

## 2. Catalogue des armes

### 2.1 Contenu

Le catalogue reprend **tous les types d'armes non exotiques du livre de base** de Cyberpunk RED. Dans le jeu, les statistiques d'une arme sont celles de son type : le nom affiché est donc le nom du type.

**Armes de mêlée** (compétence : Arme de mêlée, caractéristique : DEX)

| Id | Nom affiché | Mains | Dégâts | Attaques/round (CdT) | Dissimulable |
|---|---|---|---|---|---|
| `light_melee` | Arme de mêlée légère | 1 | 1d6 | 2 | Oui |
| `medium_melee` | Arme de mêlée moyenne | 1 | 2d6 | 2 | Non |
| `heavy_melee` | Arme de mêlée lourde | 2 | 3d6 | 2 | Non |
| `very_heavy_melee` | Arme de mêlée très lourde | 2 | 4d6 | 1 | Non |

**Armes à distance** (caractéristique : REF)

| Id | Nom affiché | Compétence | Mains | Dégâts | CdT | Dissimulable | Chargeur | Modes alternatifs | Table de portée |
|---|---|---|---|---|---|---|---|---|---|
| `medium_pistol` | Pistolet moyen | Arme de poing | 1 | 2d6 | 2 | Oui | 12 | — | Pistolet |
| `heavy_pistol` | Pistolet lourd | Arme de poing | 1 | 3d6 | 2 | Oui | 8 | — | Pistolet |
| `very_heavy_pistol` | Pistolet très lourd | Arme de poing | 1 | 4d6 | 1 | Non | 8 | — | Pistolet |
| `smg` | Pistolet-mitrailleur | Arme de poing | 1 | 2d6 | 1 | Oui | 30 | Tir automatique (×3), Tir de suppression | PM |
| `heavy_smg` | Pistolet-mitrailleur lourd | Arme de poing | 1 | 3d6 | 1 | Non | 40 | Tir automatique (×3), Tir de suppression | PM |
| `shotgun` | Fusil à pompe | Arme d'épaule | 2 | 5d6 | 1 | Non | 4 | Cartouche de chevrotine | Fusil à pompe (balle) |
| `assault_rifle` | Fusil d'assaut | Arme d'épaule | 2 | 5d6 | 1 | Non | 25 | Tir automatique (×4), Tir de suppression | Fusil d'assaut |
| `sniper_rifle` | Fusil de précision | Arme d'épaule | 2 | 5d6 | 1 | Non | 4 | — | Fusil de précision |
| `bow` | Arc / Arbalète | Archerie | 2 | 4d6 | 1 | Non | — (flèches) | — | Arc |
| `grenade_launcher` | Lance-grenades | Armes lourdes | 2 | 6d6 | 1 | Non | 2 | — (zone d'explosion 10 m × 10 m) | Lance-grenades |
| `rocket_launcher` | Lance-roquettes | Armes lourdes | 2 | 8d6 | 1 | Non | 1 | — (zone d'explosion 10 m × 10 m) | Lance-roquettes |

> Les libellés français sont à aligner sur l'édition française officielle. Ils sont définis à un seul endroit (catalogue `WeaponCatalog`).

### 2.2 Seuils de difficulté (DV) selon la portée

Tranches de portée (en mètres) : 0–6, 7–12, 13–25, 26–50, 51–100, 101–200, 201–400, 401–800. « — » signifie hors de portée (impossible de toucher).

**Tir normal**

| Table | 0–6 | 7–12 | 13–25 | 26–50 | 51–100 | 101–200 | 201–400 | 401–800 |
|---|---|---|---|---|---|---|---|---|
| Pistolet | 13 | 15 | 20 | 25 | 30 | 30 | — | — |
| PM | 15 | 13 | 15 | 20 | 25 | 25 | 30 | — |
| Fusil à pompe (balle) | 13 | 15 | 20 | 25 | 30 | 35 | — | — |
| Fusil d'assaut | 17 | 16 | 15 | 13 | 15 | 20 | 25 | 30 |
| Fusil de précision | 30 | 25 | 25 | 20 | 15 | 16 | 17 | 20 |
| Arc | 15 | 13 | 15 | 17 | 20 | 22 | — | — |
| Lance-grenades | 16 | 15 | 15 | 17 | 20 | 22 | 25 | — |
| Lance-roquettes | 17 | 16 | 15 | 15 | 20 | 20 | 25 | 30 |

**Tir automatique**

| Table | 0–6 | 7–12 | 13–25 | 26–50 | 51–100 | au-delà |
|---|---|---|---|---|---|---|
| PM / PM lourd | 20 | 17 | 20 | 25 | 30 | — |
| Fusil d'assaut | 22 | 20 | 17 | 20 | 25 | — |

**Cartouche de chevrotine** : DV 13, uniquement dans la tranche 0–6 m.

### 2.3 Règle de réussite

Une attaque à distance touche une tranche de portée si le **total est strictement supérieur** au DV de cette tranche (en cas d'égalité, le défenseur l'emporte, donc l'attaque échoue).

## 3. Page « Armes »

### 3.1 Barre d'ajout (en haut de page)

- Une `QComboBox` liste toutes les armes du catalogue, **groupées par catégorie** dans cet ordre :
  - « Mêlée » : légère, moyenne, lourde, très lourde ;
  - « Distance » : pistolets, pistolets-mitrailleurs, fusil à pompe, fusil d'assaut, fusil de précision, arc / arbalète, lance-grenades, lance-roquettes.
  Les titres de catégorie sont des éléments **non sélectionnables** (désactivés, en gras). Le premier élément sélectionnable est choisi par défaut.
- Un bouton **« + »** juste à côté ajoute au personnage l'arme sélectionnée dans la liste. Toutes ses statistiques viennent du catalogue. Une arme à distance est ajoutée avec un **chargeur plein**.
- On peut posséder plusieurs exemplaires de la même arme : chacun a son propre compteur de munitions.

### 3.2 Table des armes

Sous la barre d'ajout, deux sections, chacune avec une ligne d'en-tête (titres des colonnes) puis une ligne par arme, dans l'ordre d'ajout :
- **« Armes de mêlée »**
- **« Armes à distance »**

Une section vide affiche « Aucune arme » en gris. Les colonnes de chaque section sont alignées (`QGridLayout`).

Tous les champs « non éditables » sont des champs en lecture seule (`QLabel` encadré comme un champ, ou `QLineEdit` en `readOnly` avec `Qt::NoFocus`). Ils ne prennent jamais le focus clavier.

**Ligne d'une arme de mêlée**, de gauche à droite :
1. **Nom** (non éditable)
2. **Mains** (non éditable)
3. **Dégâts**, ex. « 2d6 » (non éditable)
4. **Attaques/round** (non éditable)
5. **Dissimulable** : « Oui » ou « Non » (non éditable)
6. Case à cocher **« Viser »**
7. Bouton **« Attaquer »**
8. Bouton **« Dégâts »**
9. Bouton **« − »** (suppression)

**Ligne d'une arme à distance**, de gauche à droite :
1. **Nom** (non éditable)
2. **Mains** (non éditable)
3. **Dégâts** (non éditable)
4. **Attaques/round** (non éditable)
5. **Dissimulable** (non éditable)
6. **Munitions actuelles** (non éditable)
7. **Munitions max** (non éditable)
8. Bouton **« Recharger »**
9. **Mode** : `QComboBox` avec « Normal » et les modes alternatifs de l'arme (section 4.3). Cette liste n'apparaît que si l'arme a au moins un mode alternatif ; sinon, la cellule reste vide pour garder l'alignement.
10. Case à cocher **« Viser »**
11. Bouton **« Attaquer »**
12. Bouton **« Dégâts »**
13. Bouton **« − »** (suppression)

Pour l'arc / arbalète, les deux champs de munitions affichent « — » et le bouton « Recharger » est masqué (cellule vide).

L'infobulle du nom de l'arme liste sa compétence, sa table de portée et ses modes alternatifs.

### 3.3 Suppression (« − »)

- Une confirmation est demandée : « Supprimer l'arme Pistolet lourd ? » (`QMessageBox::question`, Oui / Non, Non par défaut).
- Après suppression : la ligne disparaît, les autres armes gardent leur ordre et la sauvegarde automatique se déclenche.

### 3.4 Munitions et « Recharger »

- Le compteur de munitions actuelles n'est modifiable que par les attaques (section 4) et par « Recharger ».
- **« Recharger »** remet les munitions actuelles au maximum du chargeur. Le bouton est désactivé quand le chargeur est déjà plein.
- **Coût en munitions d'une attaque** : 1 munition en mode Normal et en Cartouche de chevrotine ; 10 munitions en Tir automatique et en Tir de suppression.
- Si le chargeur ne contient pas assez de munitions pour le mode choisi, « Attaquer » est désactivé, avec l'infobulle « Munitions insuffisantes — rechargez ».
- Les munitions sont décomptées au moment du clic sur « Attaquer », avant l'affichage du résultat. Le compteur affiché se met à jour aussitôt.
- L'arc / arbalète ne consomme pas de munitions en v1.

## 4. Jets d'armes

Tous les jets de 1d10 suivent la règle commune des critiques de `SPEC.md` (relance unique : ajoutée sur un 10, soustraite sur un 1). Les caractéristiques LUCK et EMP ne sont pas concernées ; DEX et REF ont une seule valeur.

### 4.1 Viser

- Si « Viser » est coché, le jet d'attaque reçoit un malus de **−8**, affiché dans le détail : `- 8(Visée)`.
- « Viser » est désactivé (et décoché) quand le mode choisi est Tir automatique, Tir de suppression ou Cartouche de chevrotine : ces modes ne peuvent pas viser.
- L'état de « Viser » n'est pas sauvegardé (décoché à l'ouverture).
- Pour rappel, le pop-up ajoute la ligne : « Tir visé : une seule attaque ce tour (tête, objet tenu ou jambe). »

### 4.2 Attaque de mêlée

Total = 1d10 + DEX + niveau en Arme de mêlée [− 8 si Viser].

Pop-up :
```
Attaque avec Arme de mêlée moyenne : 6(1d10) + 5(DEX) + 3(Arme de mêlée) = 14
Le défenseur oppose DEX + Esquive + 1d10 (l'attaque touche si 14 est strictement supérieur).
```
Avec Viser :
```
Attaque avec Arme de mêlée moyenne : 6(1d10) + 5(DEX) + 3(Arme de mêlée) - 8(Visée) = 6
```
Avec critiques : `10(1d10) + 4(1d10) + …` ou `1(1d10) - 7(1d10) + …`, comme pour les compétences.

### 4.3 Attaque à distance

**Mode Normal** (toutes les armes à distance)

Total = 1d10 + REF + niveau dans la compétence de l'arme [− 8 si Viser].

Le pop-up affiche la ligne de résultat puis, **en dessous**, les tranches de portée calculées avec la table de portée de l'arme (section 2.2). Format exact à respecter :
```
Attaque avec Fusil d'assaut : 7(1d10) + 6(REF) + 3(Arme d'épaule) = 16
Portées touchées : 13–25 m (DV 15), 26–50 m (DV 13), 51–100 m (DV 15)
Portées manquées : 0–6 m (DV 17), 7–12 m (DV 16), 101–200 m (DV 20), 201–400 m (DV 25), 401–800 m (DV 30)
```
- Les tranches apparaissent dans l'ordre croissant de distance. Elles peuvent ne pas être contiguës : la table du fusil d'assaut ou du fusil de précision n'est pas monotone.
- Les tranches hors de portée (« — ») ne sont listées ni dans les portées touchées, ni dans les portées manquées. Si la table de l'arme en contient, on ajoute la ligne `Hors de portée au-delà de 200 m.`, avec la dernière borne valable de la table (ex. 200 m pour un pistolet).
- S'il n'y a aucune portée touchée : `Portées touchées : aucune`.
- Une dernière ligne rappelle : « Un défenseur avec REF 8 ou plus peut esquiver (DEX + Esquive + 1d10) au lieu du DV. »

**Mode Tir automatique** (PM, PM lourd, fusil d'assaut)

Total = 1d10 + REF + niveau en **Tir automatique**. Coût : 10 munitions. Pas de visée.
```
Tir automatique avec Pistolet-mitrailleur : 8(1d10) + 6(REF) + 4(Tir automatique) = 18
Portées touchées : 7–12 m (DV 17, multiplicateur ×1)
Portées manquées : 0–6 m (DV 20), 13–25 m (DV 20), 26–50 m (DV 25), 51–100 m (DV 30)
Hors de portée au-delà de 100 m.
```
Le multiplicateur de chaque tranche touchée vaut `min(total − DV, plafond)`, avec un plafond de ×3 pour les PM et de ×4 pour le fusil d'assaut.

**Mode Tir de suppression** (PM, PM lourd, fusil d'assaut)

Total = 1d10 + REF + niveau en **Tir automatique**. Coût : 10 munitions. Pas de visée. Pas de dégâts.
```
Tir de suppression avec Fusil d'assaut : 5(1d10) + 6(REF) + 4(Tir automatique) = 15
Chaque cible à pied, à découvert, à 25 m ou moins et en ligne de vue fait VOL + Concentration + 1d10 contre 15.
En cas d'échec, elle doit utiliser sa prochaine action de mouvement pour se mettre à couvert.
```

**Mode Cartouche de chevrotine** (fusil à pompe)

Total = 1d10 + REF + niveau en Arme d'épaule. Coût : 1 munition. Pas de visée.
```
Cartouche de chevrotine avec Fusil à pompe : 6(1d10) + 5(REF) + 4(Arme d'épaule) = 15
Touche (DV 13) : toutes les cibles visibles à 6 m ou moins devant vous subissent 3d6 (un seul jet pour toutes).
```
Si le total est inférieur ou égal à 13 : `Manqué (DV 13).`

**Lance-grenades et lance-roquettes** : mode Normal uniquement. On ajoute la ligne « Explosion : zone de 10 m × 10 m autour du point d'impact. »

### 4.4 Dégâts

Le bouton « Dégâts » lance les dés de dégâts de l'arme **pour le mode sélectionné** et affiche le détail de chaque dé :

**Mode Normal (mêlée et distance)** : lancer `Nd6`.
```
Dégâts de Pistolet lourd : 4 + 6 + 2 (3d6) = 12
```

**Blessure critique** : si au moins **deux dés** de dégâts font 6, ajouter la ligne :
```
Blessure critique ! +5 dégâts bonus (appliqués directement aux PV, sans tenir compte de l'armure).
```

**Mode Tir automatique** : lancer `2d6` et afficher le résultat pour chaque multiplicateur possible, jusqu'au plafond de l'arme :
```
Dégâts de Fusil d'assaut (tir automatique) : 3 + 5 (2d6) = 8
×1 = 8, ×2 = 16, ×3 = 24, ×4 = 32 (utilisez le multiplicateur indiqué par l'attaque)
```
La règle de blessure critique s'applique aux deux dés (6 + 6).

**Mode Cartouche de chevrotine** : lancer `3d6`, même format que le mode Normal.

**Mode Tir de suppression** : bouton « Dégâts » désactivé, avec l'infobulle « Le tir de suppression n'inflige pas de dégâts ».

Le bouton « Dégâts » ne consomme pas de munitions. Il ne dépend pas d'une attaque précédente : il est toujours utilisable (sauf en tir de suppression).

Rappel informatif dans le pop-up des armes de mêlée : « Les armes de mêlée ignorent la moitié de la protection (SP) de l'armure. »

### 4.5 Implémentation

- `DiceRoller` fournit aussi `rollD6(int count)`, qui renvoie la liste des dés. La source d'aléatoire reste injectable (1..6), pour les tests.
- Tout le calcul (attaque, tranches touchées, multiplicateurs, dégâts, blessure critique) et tout le formatage des textes sont dans `core/` (`WeaponCatalog`, `WeaponAttack`, `RollFormatter`), sans dépendance aux widgets.
- La compétence et la caractéristique utilisées viennent du personnage au moment du clic.

## 5. Modèle de données

`Character` possède une liste ordonnée `weapons` de `WeaponInstance` :
- `typeId` : identifiant du catalogue (ex. `heavy_pistol`) ;
- `ammo` : munitions actuelles, bornées à [0, taille du chargeur] (ignoré pour l'arc / arbalète et les armes de mêlée).

Toutes les autres statistiques sont lues dans le catalogue à partir de `typeId` ; elles ne sont pas copiées dans le personnage.

## 6. Persistance

Le format JSON passe en `"version": 3` et ajoute :

```json
"weapons": [
  { "type": "heavy_pistol", "ammo": 6 },
  { "type": "assault_rifle", "ammo": 25 },
  { "type": "medium_melee" }
]
```

- **Migration depuis la version 2** : `weapons` absent → liste vide.
- Une arme au `type` inconnu est ignorée au chargement (et retirée à la prochaine sauvegarde).
- Un `ammo` absent vaut le chargeur plein ; une valeur hors bornes est ramenée dans [0, chargeur].
- Mode de tir sélectionné et état de « Viser » : non sauvegardés.
- Sauvegarde automatique après ajout, suppression, attaque (munitions) et rechargement.

## 7. Tests attendus (Qt Test)

- **Catalogue** : 4 armes de mêlée et 11 armes à distance ; chaque arme a une compétence, une caractéristique et (pour la distance) une table de portée valide ; les valeurs des tables correspondent à la section 2.2.
- **Tranches de portée** (fonction pure) :
  - total 16 avec le fusil d'assaut → portées touchées 13–25, 26–50, 51–100 ;
  - total égal au DV → la tranche est manquée ;
  - tranches « — » exclues et limite « au-delà de » correcte ;
  - aucune tranche touchée → « aucune ».
- **Tir automatique** : multiplicateur `min(total − DV, plafond)` ; plafond ×3 (PM) et ×4 (fusil d'assaut) ; coût de 10 munitions ; attaque refusée avec moins de 10 munitions.
- **Viser** : malus −8 présent dans le calcul et dans le texte ; impossible en tir automatique, tir de suppression et cartouche.
- **Munitions** : −1 par tir normal ; Recharger remet au maximum ; attaque impossible à 0 ; l'arc ne consomme rien.
- **Dégâts** (dés simulés) : format `4 + 6 + 2 (3d6) = 12` ; blessure critique avec deux 6 ou plus, absente avec un seul 6 ; tableau des multiplicateurs en tir automatique.
- **Formatage** : chaque format des sections 4.2 à 4.4, avec et sans critiques sur le d10, produit exactement la chaîne attendue.
- **Persistance** : aller-retour JSON en version 3 ; migration depuis la version 2 ; type inconnu ignoré ; munitions hors bornes ramenées dans les bornes.
- **Interface** :
  - la liste déroulante ne permet pas de sélectionner un titre de catégorie ;
  - « + » ajoute la bonne arme dans la bonne section, avec un chargeur plein ;
  - « − » demande confirmation puis supprime ;
  - « Recharger » est désactivé quand le chargeur est plein ;
  - passer d'un onglet à l'autre ne change pas la taille de la fenêtre.

## 8. Critères de réussite

- On peut passer de l'onglet « Compétences » à l'onglet « Armes » et inversement ; l'identité et les caractéristiques restent visibles.
- On peut ajouter un pistolet lourd, tirer jusqu'à vider son chargeur (8 tirs), constater qu'« Attaquer » se désactive, recharger, puis le supprimer.
- Une attaque au fusil d'assaut affiche le détail du jet et les portées touchées et manquées, conformes à la table.
- Cocher « Viser » ajoute `- 8(Visée)` au détail.
- Le tir automatique consomme 10 munitions et indique un multiplicateur par tranche touchée.
- Les armes et leurs munitions sont retrouvées après redémarrage ; un personnage de la version précédente s'ouvre sans perte.
- `cmake --build build && ctest --test-dir build` passe sans erreur ni avertissement.

## Hors périmètre (v1)

- Armes exotiques, armes des suppléments, variantes nommées (ex. modèles de fabricants).
- Qualité des armes (médiocre, excellente) et accessoires (lunette, chargeur étendu, etc.).
- Types de munitions (perforantes, incendiaires, etc.), flèches et leur décompte.
- Grenades lancées à la main et explosifs.
- Armure, PV et application automatique des dégâts.
- Suivi des attaques par round (CdT) et de l'esquive.
- Arts martiaux et bagarre : ce sont des compétences, pas des armes.
- Réordonnancement des armes.
