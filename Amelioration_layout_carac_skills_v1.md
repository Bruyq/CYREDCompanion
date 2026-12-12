# Amélioration : mise en page de la fiche, caractéristiques et compétences (v1)

> Complète `SPEC.md`. Une fois la fonctionnalité réalisée, intégrer ces règles dans `SPEC.md` (sections « Modèle de données », « Persistance », « Fiche de personnage » et « Tests attendus »).

## Objectif

Rendre la fiche de personnage plus proche d'une fiche papier et plus confortable à utiliser :
- disposition en trois blocs verticaux (identité, caractéristiques, compétences) ;
- compétences en 3 colonnes à remplissage indépendant ;
- pas de modification accidentelle des valeurs à la molette ;
- perte de focus des champs texte au clic dans le vide ;
- valeur actuelle et valeur initiale pour Chance et Empathie ;
- sous-compétences pour Langue, Science, Expert local et Jouer d'un instrument.

## 1. Disposition générale de la fiche

La fenêtre `CharacterSheetWindow` est organisée verticalement (`QVBoxLayout`), de haut en bas :

1. **Identité** : nom, classe, capacité de rôle, rang, bouton Initiative. Le contenu et le comportement ne changent pas par rapport à `SPEC.md`. Ce bloc est **fixe** et ne défile pas.
2. **Caractéristiques** (section 2). Ce bloc est **fixe** et ne défile pas.
3. **Compétences** (section 3), dans une `QScrollArea` (`widgetResizable = true`) qui prend toute la hauteur restante (facteur d'étirement 1). C'est la **seule** zone défilante de la fiche.

### 1.1 Taille minimale et redimensionnement

**Zone des compétences**
- Défilement **vertical uniquement** : `setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff)`, et barre verticale `Qt::ScrollBarAsNeeded`.
- Les **3 colonnes sont toujours entièrement visibles en largeur**. La largeur minimale de la `QScrollArea` vaut la largeur minimale de son contenu (`minimumSizeHint().width()` du widget des 3 colonnes), plus la largeur de la barre de défilement verticale (`style()->pixelMetric(QStyle::PM_ScrollBarExtent)`) et les marges. Aucune colonne ne peut être masquée, ni partiellement coupée.
- Cette largeur minimale est **recalculée** quand le contenu change de largeur minimale, par exemple quand une sous-compétence est ajoutée ou supprimée.
- La hauteur minimale de la zone permet d'afficher au moins quelques lignes de compétences (environ 5 lignes) ; au-delà, l'utilisateur fait défiler.

**Identité et caractéristiques**
- Ces deux blocs sont **toujours entièrement visibles** : aucun texte (libellés, nom de la capacité de rôle, contenu des listes déroulantes, libellés des boutons, valeurs des `QSpinBox`) ne doit être tronqué, ni masqué par un widget voisin.
- Les layouts de ces blocs utilisent `QLayout::SetMinimumSize` (ou l'équivalent), pour que leur taille minimale découle de la taille minimale réelle de leurs contrôles.
- Les contrôles peuvent **s'élargir** quand la fenêtre grandit (champ du nom, liste des classes, `QSpinBox`), avec une politique `QSizePolicy::Expanding` ou `Preferred` et une largeur maximale raisonnable, pour éviter des champs démesurés. Ils peuvent aussi **rétrécir** jusqu'à leur `minimumSizeHint()`, jamais en dessous.
- La largeur minimale de la capacité de rôle tient compte du **libellé le plus long** des 10 capacités, pour que changer de classe n'agrandisse pas la fenêtre et ne tronque rien.

**Fenêtre**
- La taille minimale de `CharacterSheetWindow` découle des layouts (`layout()->setSizeConstraint(QLayout::SetMinimumSize)` ou un `setMinimumSize` calculé depuis les `minimumSizeHint()`). Sa largeur minimale est le maximum entre la largeur de l'identité, celle des caractéristiques et celle de la zone des compétences. Sa hauteur minimale est la hauteur de l'identité, plus celle des caractéristiques, plus la hauteur minimale de la zone des compétences.
- Aucune taille n'est codée en dur en pixels : tout dérive des `sizeHint` et des `QFontMetrics`, pour rester correct avec d'autres polices, mises à l'échelle (HiDPI) ou longueurs de traduction.
- Taille initiale à l'ouverture : la taille minimale, agrandie si possible pour montrer toutes les compétences sans défilement, dans la limite de l'écran disponible (`screen()->availableGeometry()`).

## 2. Caractéristiques

### 2.1 Grille 2 × 5

Les 10 caractéristiques sont placées dans une grille (`QGridLayout`) de 2 lignes et 5 colonnes, dans cet ordre :

| | Col. 1 | Col. 2 | Col. 3 | Col. 4 | Col. 5 |
|---|---|---|---|---|---|
| **Ligne 1** | INT | REF | DEX | TECH | COOL |
| **Ligne 2** | WILL | LUCK | MOVE | BODY | EMP |

Chaque cellule a la même largeur : libellé « Nom (CODE) », puis le ou les `QSpinBox` correspondants.

### 2.2 Exceptions : Chance (LUCK) et Empathie (EMP)

Ces deux caractéristiques ont **deux valeurs** au lieu d'une :
- **Actuelle** : `QSpinBox` 0–10 ;
- **Initiale** : `QSpinBox` 0–10.

Dans la cellule, les deux champs sont empilés verticalement, chacun précédé de son libellé court (« Actuelle », « Initiale »). Les autres caractéristiques gardent un seul `QSpinBox`, centré verticalement pour que la ligne reste alignée.

Règles :
- Les deux valeurs sont indépendantes et bornées à [0, 10]. Aucune contrainte entre elles en v1 : l'actuelle peut dépasser l'initiale.
- Tous les jets qui utilisent LUCK ou EMP (compétences Conversation et Perception humaine) prennent la **valeur actuelle**. L'affichage du jet reste `4(EMP)`.
- Nouveau personnage : les deux valeurs valent 0.

### 2.3 Modèle de données

`Character` stocke pour LUCK et EMP une paire `{ current, initial }`. L'API publique existante `stat(Stat)` renvoie la valeur actuelle. On ajoute `statInitial(Stat)` et `setStatInitial(Stat, int)`, qui ne sont significatifs que pour LUCK et EMP. Pour les autres caractéristiques, `statInitial` renvoie la même valeur que `stat`, et `setStatInitial` ne fait rien.

## 3. Compétences

### 3.1 Trois colonnes à remplissage indépendant

- Les compétences restent regroupées par section (Vigilance, Corps, Contrôle, Éducation, Combat, Représentation, Armes à distance, Social, Technique), dans l'ordre du catalogue.
- Les sections sont réparties dans **3 colonnes indépendantes** (trois `QVBoxLayout` côte à côte, chacun terminé par un `addStretch()`). Ce n'est **pas** une grille : quand une section se termine dans une colonne, la section suivante de cette colonne commence juste en dessous. Les sections ne sont pas alignées horizontalement d'une colonne à l'autre.
- **Répartition** : on parcourt les sections dans l'ordre du catalogue et on remplit la colonne 1, puis la 2, puis la 3. On passe à la colonne suivante dès que la hauteur cumulée de la colonne courante atteint environ un tiers de la hauteur totale. La hauteur est comptée en lignes : 1 pour le titre de section, 1 par compétence, 1 par sous-compétence existante. Une section n'est jamais coupée entre deux colonnes.
- La répartition est calculée **une fois, à l'ouverture de la fiche**. Ajouter une sous-compétence agrandit la section sur place sans redistribuer les sections, pour que rien ne bouge sous le curseur. Le prochain affichage de la fiche rééquilibre les colonnes.
- La fonction de répartition est une fonction pure dans `core/` (entrée : liste des hauteurs de sections ; sortie : indice de colonne pour chaque section), testable sans interface.

### 3.2 Compétences simples

Comportement inchangé : un bouton « Nom (CODE) » qui lance le jet, puis un `QSpinBox` 0–10 pour le niveau.

### 3.3 Exceptions : compétences mères à sous-compétences

Compétences concernées : **Langue**, **Science**, **Expert local**, **Jouer d'un instrument**.

**Ligne de la compétence mère**
- Libellé « Nom (CODE) » **non cliquable** : c'est un `QLabel`, ou un bouton désactivé au même style visuel. Il ne lance aucun jet.
- **Pas de `QSpinBox`** : la compétence mère n'a pas de niveau propre.
- À la place du `QSpinBox`, un bouton **« + »** (`QToolButton`, même largeur que les `QSpinBox` des autres lignes, pour garder l'alignement).

**Clic sur « + »**
Ajoute une sous-compétence vide **sous la compétence mère**, après ses sous-compétences existantes. La nouvelle ligne contient, de gauche à droite, **dans cet ordre exact** :
1. un **retrait** (tabulation légère, d'environ deux largeurs de caractère, calculée via `QFontMetrics`) ;
2. un **`QLineEdit`** pour le nom de la sous-compétence (ex. « Japonais », « Chimie », « Watson »), avec « Nom… » comme texte indicatif (`placeholderText`) ;
3. un bouton **« − »** (`QToolButton`) qui supprime la sous-compétence (voir ci-dessous) ;
4. un **`QSpinBox`** 0–10 pour le niveau, qui suit les mêmes règles que les autres (bornes, molette désactivée, sauvegarde automatique) ;
5. un **bouton de jet** (`QToolButton`, libellé « Jet » ou icône de dé, avec l'infobulle « Lancer le dé »).

Le `QLineEdit` prend l'espace horizontal disponible ; les trois autres contrôles gardent leur taille minimale.

**Clic sur « − »**
- Si la sous-compétence a un nom non vide ou un niveau supérieur à 0, une confirmation est demandée : « Supprimer la sous-compétence Langue (Japonais) ? » (`QMessageBox::question`, Oui / Non, Non par défaut).
- Si elle est vide (nom vide et niveau 0), elle est supprimée immédiatement, sans confirmation.
- Après suppression : la ligne disparaît, les autres sous-compétences gardent leur ordre, la sauvegarde automatique se déclenche et la largeur minimale de la zone des compétences est recalculée (section 1.1).
- Les sections ne sont pas redistribuées entre les colonnes (même règle que pour l'ajout).

Le focus clavier est donné au `QLineEdit` de la nouvelle ligne, pour pouvoir taper le nom directement.

**Caractéristique associée**
La sous-compétence utilise la caractéristique de sa mère : INT pour Langue, Science et Expert local ; TECH pour Jouer d'un instrument.

**Jet d'une sous-compétence**
Même calcul que pour une compétence simple : 1d10 avec critiques + caractéristique de la mère + niveau de la sous-compétence. Le nom affiché combine la mère et la fille :

- `Résultat pour la compétence Langue (Japonais) : 6(1d10) + 5(INT) + 3(Niveau compétence) = 14`
- Si le nom est vide : `Résultat pour la compétence Langue (sans nom) : …`

Les variantes de critiques (`+ X(1d10)` sur un 10, `- X(1d10)` sur un 1) s'appliquent comme partout.

**Modèle de données**
- Chaque compétence mère possède une liste ordonnée de sous-compétences `{ name: QString, level: int }`.
- Les noms ne sont ni obligatoires ni uniques en v1.
- Le nom est enregistré quand le champ perd le focus ou sur Entrée (`editingFinished`), puis la sauvegarde automatique se déclenche.

## 4. Molette de la souris sur les `QSpinBox`

- Tourner la molette au-dessus d'un `QSpinBox` (caractéristiques, rang, niveaux de compétence et de sous-compétence) **ne modifie jamais la valeur**, que le champ ait le focus ou non.
- Dans la zone des compétences, l'événement molette est transmis à la `QScrollArea` : la liste défile normalement même quand le curseur passe au-dessus d'un `QSpinBox`. Dans les blocs fixes (identité, caractéristiques), l'événement est simplement ignoré.
- Mise en œuvre attendue : un seul filtre d'événements réutilisable (`WheelGuard : QObject`, `eventFilter` qui intercepte `QEvent::Wheel` et, s'il y a une `QScrollArea` parente, l'envoie à son viewport), installé sur chaque `QSpinBox` à sa création, y compris pour les sous-compétences ajoutées dynamiquement. Les `QSpinBox` passent en `Qt::StrongFocus`.
- Le clavier (flèches haut et bas, saisie directe) et les flèches du `QSpinBox` restent actifs.
- La même règle s'applique à la `QComboBox` de classe : la molette ne change pas la classe.

## 5. Perte de focus au clic dans le vide

- Un clic dans un espace vide de la fiche (fond, marges, espaces entre sections, titres de section, libellés) retire le focus clavier du `QLineEdit` actif : nom du personnage ou nom d'une sous-compétence.
- Le champ ne retrouve le focus que si l'utilisateur clique de nouveau dessus (ou y arrive avec Tab).
- La perte de focus déclenche les mêmes traitements qu'un `editingFinished` : validation et éventuel refus du renommage du personnage (`SPEC.md`), enregistrement du nom de la sous-compétence.
- Cette règle vaut dans **toute** la fiche : blocs identité et caractéristiques, et zone des compétences.
- Mise en œuvre attendue : le widget central de la fenêtre et le widget de contenu de la `QScrollArea` reçoivent `setFocusPolicy(Qt::ClickFocus)`, pour qu'un clic dans le vide leur donne le focus et l'enlève au champ actif. Les `QLabel` de la fiche ne prennent jamais le focus.
- Cliquer sur un bouton (jet, « + », « − », Initiative) ou sur un `QSpinBox` fonctionne normalement.

## 6. Persistance

Le format JSON passe en `"version": 2` :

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

**Migration depuis la version 1** (lecture d'un ancien fichier) :
- Une valeur simple de `LUCK` ou `EMP` devient `{ "current": v, "initial": v }`.
- Une ancienne valeur dans `skills` pour `language`, `science`, `local_expert` ou `play_instrument`, si elle est supérieure à 0, devient une sous-compétence `{ "name": "", "level": v }`, puis la clé est retirée de `skills`.
- Le fichier est réécrit en version 2 à la prochaine sauvegarde.

Robustesse : une sous-compétence sans `name` vaut `""` ; un `level` absent vaut 0 ; un `level` hors bornes est ramené dans [0, 10].

## 7. Tests attendus (Qt Test)

- **Répartition en colonnes** (fonction pure) :
  - l'ordre du catalogue est respecté, colonne par colonne ;
  - une section n'est jamais coupée ;
  - aucune colonne vide quand il y a au moins 3 sections ;
  - les hauteurs des colonnes sont équilibrées : l'écart entre la plus haute et la plus basse est au plus la hauteur de la plus grande section.
- **Caractéristiques** : LUCK et EMP gardent deux valeurs bornées et indépendantes ; un jet de Conversation utilise EMP actuelle.
- **Sous-compétences** :
  - ajout, ordre conservé, niveau borné ;
  - un jet utilise la caractéristique de la mère ;
  - formatage exact `Langue (Japonais)` et `Langue (sans nom)`, avec les trois variantes de critiques.
- **Persistance** : aller-retour JSON en version 2 sans perte ; migration d'un fichier version 1 (LUCK et EMP, anciennes valeurs de compétences mères).
- **Interface** (`QTest` sur la fenêtre) :
  - un `QWheelEvent` sur un `QSpinBox` ne change pas sa valeur ;
  - un clic sur le fond retire le focus du `QLineEdit` du nom ;
  - un clic sur « + » ajoute une ligne avec retrait sous la bonne compétence mère, dont les contrôles sont dans l'ordre nom, « − », niveau, jet ;
  - un clic sur « − » d'une sous-compétence vide la supprime sans confirmation ; pour une sous-compétence renseignée, il demande confirmation (boîte de dialogue simulée ou mise en œuvre injectable) ;
  - après `resize()` de la fenêtre à sa taille minimale, les 3 colonnes de compétences tiennent entièrement dans le viewport (largeur du contenu ≤ largeur du viewport) et aucune barre horizontale n'est visible ;
  - à la taille minimale, chaque `QLabel`, `QPushButton` et `QComboBox` de l'identité et des caractéristiques a une largeur ≥ sa `minimumSizeHint().width()` et est entièrement visible dans la fenêtre ;
  - la fenêtre refuse un `resize()` plus petit que sa taille minimale.

## 8. Critères de réussite

- La fiche s'affiche dans l'ordre identité, caractéristiques (2 × 5), compétences (3 colonnes indépendantes).
- En réduisant la fenêtre au maximum : l'identité et les caractéristiques restent lisibles sans texte coupé, les 3 colonnes de compétences restent visibles en largeur, et seule la zone des compétences défile verticalement.
- Faire défiler les compétences à la molette ne modifie aucune valeur.
- Après avoir tapé un nom, un clic dans le vide fait disparaître le curseur du champ.
- LUCK et EMP affichent « Actuelle » et « Initiale ».
- On peut ajouter « Japonais » sous Langue, lui donner un niveau, lancer son jet, fermer l'application et le retrouver, puis le supprimer avec « − ».
- Un personnage créé avec la version précédente s'ouvre sans perte.
- `cmake --build build && ctest --test-dir build` passe sans erreur ni avertissement.

## Hors périmètre (v1 de cette amélioration)

- Réordonnancement des sous-compétences (glisser-déposer, flèches).
- Contrainte « actuelle ≤ initiale » pour LUCK et EMP, et calcul automatique de l'Empathie à partir de l'Humanité.
- Sous-compétences pour Arts martiaux (multiple dans le jeu, mais non demandé ici).
- Langue « Streetslang » gratuite à la création.
- Redistribution dynamique des colonnes pendant l'édition.
