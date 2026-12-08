# Clavion VST : plan de développement (v3)

Nom : **Clavion**, par **Temper Lab** (même éditeur que Temper, code fabricant `Tmpl`). Repo : https://github.com/VGachet/clavion. Le nom ne contient ni « FL » ni « FL Studio ».

But : un plugin gratuit et open source qui reproduit **le comportement** du Piano roll de FL Studio dans **Ableton Live** : outils, clics, modificateurs, raccourcis (claviers QWERTY **et AZERTY**), propriétés de note (velocity, pan, release, Mod X/Y, fine pitch) et Event Editor. Outils de traitement inclus : **Quantize, Chop, Arpeggiate, Strum, Flip**. Le résultat est envoyé en MIDI ou en MPE vers un instrument d'Ableton. Les améliorations viendront dans une deuxième phase.

Documents liés :
- [SPEC_PARITE.md](SPEC_PARITE.md) : checklist de parité. Chaque item a un ID et sera relié à un test. Les items marqués « v2 » sont hors périmètre.
- `docs/research/` : observations faites dans FL Studio et dans Live (créé en M0).
- `docs/adr/` : décisions d'architecture (créé en M0).

---

## 1. Décisions prises

| # | Sujet | Décision |
|---|---|---|
| D1 | DAW | **Ableton Live 12 uniquement** pour la v1. L'architecture garde des points d'extension pour d'autres DAW. |
| D2 | Distribution et licence | **Gratuite**, licence **GPL-3.0-or-later** avec une clause d'attribution (GPLv3 §7b) : fork et reproduction autorisés, citation de l'auteur obligatoire (§10). |
| D3 | Base de code | Projet neuf. On reprend seulement des données et des idées d'advanced_pianoroll (MIT), avec attribution. |
| D4 | Plateformes | **macOS d'abord** (Apple Silicon et Intel). **Windows** est compilé et testé en CI dès M0, puis validé dans Live pour Windows en M8. Le compte **Apple Developer** est disponible (signature et notarisation). |
| D5 | Sortie des propriétés par note | **MIDI simple** et **MPE** (Live 11+ gère le MPE). CLAP et VST3 Note Expression sont reportés en v2 : Live ne les gère pas. |
| D6 | Claviers d'ordinateur | **QWERTY et AZERTY** (détection automatique ou choix manuel). QWERTZ est gratuit avec la même architecture (§5.6). Le Mac de développement est en **AZERTY**. |
| D7 | Outils de traitement v1 | **Quantize** (Quick quantize, Quick quantize start times, dialogue Quantizer), **Chop** (Quick chop et dialogue), **Arpeggiate**, **Strum**, **Flip**. **Glue** est aussi gardé : il est lié aux outils Slice et au clic maintenu. Tout le reste passe en v2. |

### Hors périmètre v1 (reporté en v2)
- **Outils** : Quick legato et Articulate, Flam, Claw machine, Limit, Randomize, Scale levels, LFO.
- **Générateurs** : Stamp, Chord progression, Riff machine.
- **Autres** : scripting Python, formats CLAP et AU MIDI FX, VST3 Note Expression, autres DAW que Live.

---

## 2. Cadre légal et méthode de référence (« REA »)

- Les **fonctionnalités**, **raccourcis**, **flux d'interaction** et **formats de données** ne sont pas protégeables (CJUE, SAS Institute, C‑406/10). On peut les reproduire 1:1.
- Le **code**, les **icônes**, les **graphismes**, les **textes**, les **presets** (y compris les `.fsc` d'arpège, de chop et de groove fournis avec FL) et les **marques** (« FL Studio », « Image-Line ») sont protégés. On ne copie rien de tout cela. Interface : même disposition et même ergonomie, mais icônes, thème et **presets originaux**.
- Le contrat de licence de FL interdit l'ingénierie inverse. Le droit français (CPI L122‑6‑1) n'autorise la décompilation que pour l'**interopérabilité**, ici la lecture des `.fsc`.
- **Règle du projet : pas de décompilation des algorithmes pour en recopier le code.** Le comportement se reproduit par observation en boîte noire et par tests différentiels.
- Le README contiendra une mention : « projet indépendant, non affilié à Image-Line ni à Ableton ».
- Ceci n'est pas un avis juridique.

### Sources, par ordre de priorité
1. **Le manuel officiel** : pages du Piano roll, des menus, des raccourcis, de l'Event Editor, et des dialogues Quantizer, Chopper, Arpeggiator, Strum et Flip (extraits le 2026-12-08). **Le manuel ne donne aucune plage ni valeur par défaut pour les potentiomètres** : elles seront mesurées dans FL.
2. **L'API de scripting** et le fichier `Piano roll script reference.txt` de l'installation FL : le modèle de données exact (§5.1).
3. **Observation en boîte noire dans FL Studio 2026** (installé sur ce Mac) :
   - Un script `.pyscript` crée une entrée déterministe ; on applique l'outil avec des paramètres notés ; on exporte en `.fsc` ou `.mid`.
   - Ces exports deviennent des **fixtures golden**.
   - On mesure aussi les plages des potentiomètres (valeurs affichées dans la barre de hint), les seuils (clic maintenu, distance de drag, zones de bord) et les pas de zoom.
   - On teste le comportement de FL **avec un clavier AZERTY** (§5.6).
4. **REA, outils dynamiques** (`capture_native_ui_scenario`, `observe_native_ui`, `trace_native_ui_action`) : menus, hints, enchaînement des dialogues, captures pour les métriques de disposition.
5. **REA, outils statiques, en inventaire seulement** (`list_strings` et `search_strings`) : vérifier qu'aucun item de menu ni hint n'est oublié.
6. **Format `.fsc`** : documenté à partir de fichiers que l'on produit soi-même (interopérabilité). On en a besoin pour les fixtures **et** pour importer les motifs `.fsc` que l'utilisateur possède (Quantizer, Chopper, Arpeggiator).

Chaque observation est notée dans `docs/research/<sujet>.md` avec date, version de FL et de Live, procédure et résultat.

---

## 3. Ce qu'apporte advanced_pianoroll

Repo `xxnoodl/advanced_pianoroll` : JUCE 8, VST3 et Standalone, Windows uniquement, licence MIT, version 0.4.2.

- **On reprend** (avec attribution dans `NOTICE`) : l'idée du comptage de références des notes jouées au clavier d'ordinateur, le principe des tests du scheduler, leurs indications de PPQ (960).
- **On ne reprend pas** :
  - le modèle de notes (tableau fixe de 2048 notes, temps en `double`) ;
  - le `SpinLock` entre l'interface et l'audio ;
  - leur table de clavier : elle est indexée par caractère QWERTY, alors qu'il nous faut des positions physiques (§5.6) ;
  - l'historique d'annulation perdu à la fermeture de l'éditeur.

---

## 4. Stack technique

- **JUCE 8** en sous-module git, CMake, Xcode (macOS), Visual Studio 2022 (Windows).
- **Formats** : **VST3** (macOS et Windows) et **AU** (macOS), en instrument générateur MIDI (`IS_SYNTH`, `NEEDS_MIDI_OUTPUT`). Plus **Standalone** pour le développement.
- **Tests** : Catch2 pour le cœur, pluginval pour les binaires.
- **CI** : GitHub Actions avec **deux runners, macOS et Windows**, dès M0 : build, tests, pluginval, artefacts.
- **C++20**. Pas d'allocation, de verrou, d'exception ni de RTTI dans le chemin audio.
- **Code natif isolé** dans `platform/mac/` (Objective-C++) et `platform/win/`. Il sert au clavier (codes physiques, Shift et Alt gauche/droite, disposition) et à la capture des touches dans Live (§5.7).

---

## 5. Architecture

```
Clavion/
  CMakeLists.txt
  LICENSE  NOTICE  THIRD_PARTY.md  CONTRIBUTING.md  CHANGELOG.md
  libs/            JUCE, Catch2 (sous-modules)
  core/            C++ pur, AUCUNE dépendance JUCE
    model/         Note, Pattern, Channel, Marker, AutomationLane, Scale, Project
    edit/          Commands, UndoStack, Selection, Clipboard, Groups
    tools/         quantize, chop, arpeggiate, strum, flip, glue
    templates/     format des motifs (groove, chop, arp) + presets originaux
    snap/          SnapEngine, ScaleSnap
    render/        RenderList, Scheduler, OutputMappers (MIDI, MPE)
    io/            MIDI, FSC (import), état binaire versionné + migrations
    keys/          KeyLayout (tables QWERTY/AZERTY/QWERTZ), TypingPiano
  platform/
    mac/           NSEvent : keyCode physique, Shift/Alt G/D, disposition (TIS), moniteur local
    win/           scan codes, GetKeyState G/D, disposition (HKL), hook clavier de thread
  plugin/          AudioProcessor, transport Live, état, preview synth, registre de ghosts, préférences
  ui/
    actions/       ActionRegistry, Keymap (FL par défaut, liaison par caractère OU par position)
    input/         MouseRouter, GestureStateMachine, ModifierState
    tools/         Draw, Paint, PaintDrum, Delete, Mute, Slice, Select, Zoom, Playback, Interpolate
    components/    Toolbar, Keyboard, Ruler, NoteGrid, EventEditor, Splitter, ScrollBars,
                   MiniPreview, GhostPanel, menus, dialogues (Quantizer, Chopper, Arp, Strum, Flip)
    theme/         ThemeTokens (thème original)
  tests/           core/, keys/, gestures/, golden/fl-2026/, render/
  docs/            research/, adr/, user/ (guide utilisateur et routage Live)
```

### 5.1 Modèle de données (aligné sur l'API de scripting FL)

```cpp
struct Note {
  NoteId   id;
  int64_t  start, length;   // ticks, PPQ interne = 960 (entiers : pas de dérive)
  uint8_t  key;             // 0..131 (FL a 132 touches ; 128..131 non émises en MIDI)
  float    velocity = 0.8f; // 0..1
  float    release  = 0.5f; // 0..1  (défaut à mesurer dans FL)
  float    pan      = 0.5f; // 0..1
  float    modX     = 0.5f; // 0..1  (fcut)
  float    modY     = 0.5f; // 0..1  (fres)
  int16_t  fineTune = 0;    // -120..120, en dixièmes de demi-ton
  uint8_t  color    = 0;    // 0..15
  uint8_t  repeats  = 0;    // 0..14
  uint32_t group    = 0;
  bool slide=false, porta=false, muted=false;
};
```

- **Pattern** : notes triées par `(start, key)`, longueur, marqueurs (temps, signature, tonalité) et voies d'automation.
- **Channel** : équivalent du « Target channel » de FL. Une instance contient plusieurs channels, chacun avec son canal MIDI de sortie. Les autres channels servent de ghosts éditables.
- **Project** : patterns, pattern actif, mode de lecture.

### 5.2 Édition et annulation
- Chaque modification est une **Command** (un diff). Un geste donne une seule entrée d'annulation.
- L'**UndoStack vit dans le processor** : il survit à la fermeture de la fenêtre du plugin.
- L'annulation de Live ne voit pas les éditions internes. C'est documenté pour l'utilisateur.

### 5.3 Moteur temps réel
- **RenderList** immuable, construite hors du thread audio : événements triés, répétitions (repeats) développées, rampes de slide et de porta, canaux MPE alloués. Elle est publiée par pointeur atomique (RCU). **Aucun verrou ni allocation côté audio.**
- **Scheduler** synchronisé sur la position de Live (ppq, boucle, lecture). Modes :
  - « Pattern en boucle » (défaut) ;
  - « Linéaire » (comme un clip d'arrangement).
- Note-off de toutes les notes actives lors d'un saut, d'un arrêt ou d'une boucle.
- **Preview synth** interne, désactivable.

### 5.4 Sortie des propriétés par note (Live)

| Propriété FL | MIDI simple | MPE (Live 11+) |
|---|---|---|
| velocity | vélocité du note-on | idem |
| release | vélocité du note-off | idem |
| pan | CC10 sur le canal (approximation en polyphonie) | CC10 sur le canal de la note `[?]` à vérifier dans Live |
| fine pitch | pitch bend du canal (approximation) | pitch bend par note (plage 48 demi-tons, configurable) |
| Mod X | CC74 (configurable) | CC74 (Slide / timbre) |
| Mod Y | CC71 (configurable) | channel pressure |
| slide | legato avec chevauchement, CC65 et CC5 | rampe de pitch bend par note |
| porta | CC65 et CC5 | rampe courte |
| repeats | notes répétées générées | idem |
| muted | rien n'est émis | idem |

Le MPE est le mode recommandé, avec les instruments MPE de Live (Wavetable, Drift, Meld, Sampler) ou un VST tiers compatible MPE.

### 5.5 Interface et saisie souris
- Composants JUCE dessinés à la main, dessin limité aux notes visibles grâce à un index par intervalle de temps. Objectif : **60 fps avec 20 000 notes**.
- **ActionRegistry** : chaque action a un ID, un nom, des raccourcis par défaut (ceux de FL) et un handler. Les menus, la barre d'outils et le clavier passent tous par ce registre.
- **Machine à états des gestes**, déterminée par le bouton, les modifieurs, la zone touchée (note, bord droit, bord gauche, fond, clavier, règle, Event lane, séparateur) et l'outil actif. Elle gère aussi le clic maintenu, la molette avec bouton droit enfoncé et milieu + clic droit.
- **Shift et Alt gauche/droite** (Right-Shift + clic = slice) : JUCE ne les distingue pas.
  - macOS : bits dépendants du périphérique de `NSEvent.modifierFlags`.
  - Windows : `GetKeyState(VK_LSHIFT/VK_RSHIFT/VK_LMENU/VK_RMENU)`.
- **Équivalences** : Ctrl de FL = Cmd sur macOS ; Alt = Option. Le clic milieu a une alternative au trackpad (configurable).

### 5.6 Claviers QWERTY et AZERTY

**Principe : deux types de liaison**, choisis action par action dans la keymap.

1. **Liaison par caractère** : la touche qui *porte* la lettre.
   - Exemples : outils (P, B, D, E, T, C, Z, Y, I, N), O, S, F, G/H/J/K, M, et les combinaisons Ctrl/Cmd+lettre (Z, X, C, V, A, D, B, G, U, Q, M).
   - Sur AZERTY, « Z » (outil Zoom) est la touche marquée Z, et Ctrl+Z annule toujours.
2. **Liaison par position physique** (scan code), indépendante de la disposition.
   - Le **clavier de saisie vers piano** : la forme du piano reste la même sur toutes les dispositions. Sur AZERTY, la rangée du bas commence par W au lieu de Z, et la rangée du haut par A au lieu de Q.
   - La **rangée de chiffres** (Shift+1 à 6, Shift+0) : sur AZERTY, les chiffres demandent Shift. Une liaison par position évite le conflit.

**Implémentation**
- JUCE ne donne pas le code physique de la touche : le code natif est nécessaire.
  - macOS : `NSEvent.keyCode` (codes `kVK_ANSI_*`, qui désignent une position) ; disposition via `TISCopyCurrentKeyboardLayoutInputSource` et `UCKeyTranslate`.
  - Windows : scan code (lParam de `WM_KEYDOWN`) ; disposition via `GetKeyboardLayout`, `MapVirtualKeyEx` et `ToUnicodeEx`.
- **Préférence** : Auto (détection), QWERTY, AZERTY, QWERTZ. On prévoit les variantes AZERTY Mac « Français », Mac « Français – PC » et Windows « Français », plus AZERTY belge si possible.
- **Clavier de saisie vers piano**, comme dans FL :
  - Ctrl/Cmd+T l'active ou le désactive.
  - Quand il est actif, les touches seules jouent des notes, et **Shift+touche** déclenche le raccourci d'outil (Shift+P = Draw).
  - Alt + pavé numérique 2 à 6 change l'octave. Les Mac portables n'ont pas de pavé numérique : une alternative configurable est nécessaire.
  - Contrainte à la gamme en option.
  - **Superposition** des lettres sur les touches du clavier à l'écran, adaptée à la disposition détectée.
- `[?]` **À observer dans FL avec un clavier AZERTY** (M0) : FL suit-il les lettres imprimées ou les positions physiques, pour les outils et pour le clavier de saisie ? On aligne les valeurs par défaut sur ce que fait FL, et l'autre choix reste en option.
- **Tests** : tables de correspondance enregistrées (code physique, disposition, caractère) pour chaque disposition. Tests de keymap sans matériel. Test manuel sur Mac AZERTY (le tien) et sur un Windows en AZERTY.

### 5.7 Intégration Ableton Live (seul DAW de la v1)

**Routage**
- Le plugin est un **instrument** sur sa propre piste MIDI : Live n'accepte pas de VST comme effet MIDI.
- Une piste d'instrument reçoit ses notes via **« MIDI From : <piste Clavion> → Clavion »**.
- `[?]` En M0, vérifier la sortie MIDI depuis un **AU** dans Live (sinon, VST3 recommandé), et le passage du **MPE** par ce routage.
- Le preview synth permet au plugin de sonner tout seul.

**Clavier : risque n°1**
- Live intercepte certaines touches avant le plugin : Espace, Tab, Cmd+T (nouvelle piste audio !), Cmd+M, flèches, et les lettres quand son clavier MIDI d'ordinateur est activé.
- En M0 : **audit** de chaque raccourci FL dans Live sur macOS et Windows, en QWERTY et en AZERTY. Résultat consigné dans `docs/research/live-keys.md`.
- Parade : **mode de capture clavier** quand la fenêtre du plugin a le focus.
  - macOS : moniteur local `NSEvent addLocalMonitorForEventsMatchingMask`, qui voit les événements avant Live, dans le même processus.
  - Windows : hook `WH_KEYBOARD` sur le thread de l'interface.
  - Les touches sont rendues à Live quand le plugin n'a pas le focus.
- Indicateur visuel de focus et de capture dans la barre.
- **Raccourcis jamais pris** : Cmd+Q, Cmd+W, Cmd+S (Live). FL utilise déjà Cmd+Opt+Q pour le Quick quantize sur Mac.

**Autres points**
- **Transport** : position, boucle et tempo de Live. On vérifie le timing des événements à l'intérieur d'un bloc (gigue) et le comportement avec la compensation de latence.
- **Glisser des notes vers un clip Live** (export par drag & drop de `.mid`), sur macOS et sur Windows.
- **Paramètres exposés à Live** (automation, Configure) : lecture on/off, pattern actif, transposition. Le reste est dans l'état interne.
- **Ghosts entre instances** : Live charge les plugins dans son propre processus, donc un registre statique partagé fonctionne.
- **Fenêtre** : redimensionnement VST3 et AU ; sur Windows, réglage HiDPI « Auto-Scale Plugin Window » de Live.
- **État** : sauvegardé dans le set Live, avec un format versionné et des **migrations testées**. Des utilisateurs gratuits feront des mises à jour : un ancien set doit toujours s'ouvrir.

---

## 6. Étapes (milestones)

Durées indicatives, pour une personne seule aidée de Claude. Le total est de **5 à 6 mois** environ, soit environ 2 mois de moins qu'avec l'ancien périmètre.

### M0 : Fondations, spec et audits (2 semaines)
- Repo git, CMake, JUCE, Catch2, CI macOS et Windows, pluginval.
- `LICENSE`, `NOTICE`, `THIRD_PARTY.md`, `CONTRIBUTING.md`, mention de non-affiliation (§10).
- Lire `Piano roll script reference.txt`.
- **Mesures FL** :
  - plages et valeurs par défaut des potentiomètres de Quantizer, Chopper, Arpeggiator et Strum ;
  - axes de Flip ;
  - règle sélection / partition entière pour chaque outil (le manuel ne la donne que pour Flip) ;
  - comportement de FL en AZERTY.
- **Audits Live** : touches (§5.7), routage MIDI depuis VST3 et AU, MPE à travers « MIDI From ».
- Script `.pyscript` générateur et parseur `.fsc` minimal (pour les fixtures).
- ADR : modèle, temps réel, sortie, saisie et clavier, thème.
- **Critère de fin** : un plugin vide se charge dans Live (macOS et Windows) et produit un note-on en boucle reçu par une autre piste ; la CI est verte sur les deux systèmes.

### M1 : Moteur cœur (2 semaines)
- Modèle, Commands et UndoStack, sélection, RenderList et RCU, Scheduler synchronisé sur Live, état versionné, preview synth, sortie MIDI simple.
- **Critère de fin** : tests du scheduler (frontières de bloc, boucle, saut, changement de tempo) ; aucune allocation audio (hook de test) ; rechargement d'un set Live identique.

### M2 : Grille, outil Draw, socle clavier (3 semaines) → **alpha**
- Fenêtre complète : clavier, règle, grille, défilement, zoom, séparateur, mini-aperçu.
- SnapEngine complet. Outil Draw complet. Sélection avec Ctrl.
- **Socle clavier** : `platform/` (codes physiques, Shift et Alt gauche/droite), KeyLayout (QWERTY, AZERTY, QWERTZ, Auto), ActionRegistry avec ses deux types de liaison, mode de capture dans Live.
- **Critère de fin** : items PR‑DRAW‑*, PR‑SNAP‑*, PR‑VIEW‑ZOOM‑* et PR‑KBD‑1 à 4 cochés ; raccourcis de base vérifiés dans Live en QWERTY et en AZERTY.

### M3 : Tous les outils de note et la matrice souris (3 semaines)
- Outils : Paint, Paint drum, Delete, Mute, Slice (y compris Right-Shift), Select, Zoom, Playback, Interpolate.
- Clic maintenu (copier, cycle slide/porta, glue), molette avec bouton droit, menu contextuel, clonage, étirement, verrouillage d'axe.
- Glue (Ctrl+G).
- **Clavier de saisie vers piano** (Ctrl/Cmd+T, Shift+touche, octaves, superposition des lettres, QWERTY et AZERTY).
- **Critère de fin** : section « Souris » de la spec couverte par des tests de gestes ; clavier de saisie testé sur les deux dispositions.

### M4 : Propriétés de note, Event Editor et MPE (3 semaines)
- Volet inférieur : velocity, pan, release, Mod X, Mod Y, fine pitch, repeats. Dialogue « Note properties ».
- Voies d'automation : Draw, Paint, Erase, Interpolate, lissage.
- Slide (S) et porta (O).
- Sortie **MIDI simple** et **MPE**.
- **Critère de fin** : pan et fine pitch par note audibles en MPE dans Live (Wavetable ou Drift).

### M5 : Menus Edit, Select, Group, View et aides (3 semaines)
- Edit, Select, Group, couleurs, time markers, signature rythmique, gammes (snap et surlignage), styles et étiquettes du clavier, grille, ghost notes, Center, Auto locate.
- **Critère de fin** : items PR‑EDIT‑*, PR‑SEL‑*, PR‑GRP‑*, PR‑VIEW‑* et PR‑MRK‑* cochés.

### M6 : Les 5 outils de traitement (4 semaines)
- **Format de motifs** (`core/templates/`) : partition interne avec conventions de couleur (vert = bornes et transposition, bleu = non découpé, rose = hors plage d'octaves, jaune = longueur du motif). **Import des `.fsc` de l'utilisateur.**
- **Presets originaux** (créés pour le projet) : grooves (swing 8e et 16e à plusieurs taux, shuffle…), motifs de chop et d'arpège.
- **Quantize** :
  - Quick quantize (Ctrl+Q ; Cmd+Opt+Q sur Mac), Quick quantize start times (Shift+Q).
  - Dialogue Quantizer (Alt+Q) : groove template, Start time, Sensitivity, Duration, 4 modes, niveaux, Reset, Accept. La grille du template s'affiche en rouge.
- **Chop** :
  - Quick chop (Ctrl+U).
  - Dialogue Chopper (Alt+U) : motif, Time multiplier, niveaux, Absolute pattern, Group notes, aperçu en direct.
- **Arpeggiate** (Alt+A) : motif, Normal / Flip / Alternate, Time mul (1× à 4× plus lent, 1× à 8× plus rapide), Range en octaves, Range pattern, Sync (Time / Block / Chord), Gate, Levels, Group notes. Les notes qui couvrent tout le motif restent tenues.
- **Strum** (Alt+S) : sections Start (temps : start et tension ; velocity : start et tension) et End (temps : start et tension), Preserve end, Trigger ahead, Chop chords, Alternate direction.
- **Flip** (Alt+Y) : horizontal, Preserve start times, vertical. Agit sur la sélection, ou sur toute la partition s'il n'y en a pas.
- Tous les dialogues ont un **aperçu en direct**, Reset, Accept et Annuler (Échap). L'aperçu en direct est une amélioration là où FL n'en a pas.
- **Critère de fin** : tests golden contre les fixtures FL. Les sorties doivent être identiques à paramètres égaux, avec la tolérance d'arrondi des ticks documentée.

### M7 : Entrées/sorties et jeu live (2 semaines)
- Import et export `.mid`, glisser vers un clip Live, presse-papiers MIDI, ouverture et sauvegarde de partitions, import `.fsc`.
- Enregistrement depuis l'entrée MIDI (quantisé par le snap global).
- **Critère de fin** : aller-retour MIDI sans perte (dans la limite de ce que le MIDI peut porter) ; glisser vers Live fonctionne sur macOS et Windows.

### M8 : Durcissement et release 1.0 (2 semaines)
- pluginval au niveau strict, stress (20 000 notes, édition pendant la lecture), profilage, HiDPI.
- **Validation Live sur Windows** (QWERTY et AZERTY).
- Signature et distribution (§10). Guide utilisateur : installation, routage Live, MPE, clavier, capture des touches.
- **Critère de fin** : checklist côte à côte FL / plugin validée pour tout le périmètre v1.

### Phase 2 (après la 1.0)
- Outils et générateurs reportés (§1).
- Autres DAW et formats CLAP / VST3 Note Expression.
- Keymap éditable dans l'interface, déclenchement de patterns par MIDI, arrangeur de patterns, scripting Python.

---

## 7. Matrice de test Ableton (seul hôte de la v1)

| Configuration | Format | Points vérifiés |
|---|---|---|
| Live 12, macOS Apple Silicon, AZERTY | VST3 et AU | routage, MPE, capture des touches, glisser vers un clip, état |
| Live 12, macOS, QWERTY (disposition changée) | VST3 | raccourcis et clavier de saisie |
| Live 12, Windows 11, AZERTY | VST3 | idem, plus HiDPI et Auto-Scale |
| Live 12, Windows 11, QWERTY | VST3 | idem |
| Live 11 (si disponible) | VST3 | MPE minimum, rétrocompatibilité |

---

## 8. Stratégie de test et de parité

1. **SPEC_PARITE.md** : ID, statut et référence de test pour chaque item.
2. **Tests unitaires du cœur** : modèle, snap, commandes, les 5 outils, scheduler, mappers.
3. **Tests de clavier** : correspondances code physique → action pour chaque disposition, en mode caractère et en mode position.
4. **Tests de gestes** : souris et clavier synthétiques envoyés aux composants, puis vérification du modèle.
5. **Tests golden** contre FL (`tests/golden/fl-2026/`).
6. **Rendu MIDI hors ligne** : faux hôte avec des blocs de tailles variables, des boucles et des sauts.
7. **pluginval** en CI sur macOS et Windows.
8. **Côte à côte manuel** dans Live : une checklist par milestone.

---

## 9. Risques principaux

| Risque | Parade |
|---|---|
| Live intercepte des raccourcis (Cmd+T, Espace, clavier MIDI d'ordinateur) | audit en M0, mode de capture natif, actions disponibles aussi dans les menus |
| Comportement AZERTY de FL inconnu | observation en M0 ; liaison configurable action par action |
| JUCE ne distingue ni Shift/Alt gauche-droite ni les codes physiques | couche `platform/` native (macOS et Windows) |
| Le MPE ne passe pas par « MIDI From » dans Live | vérification en M0 ; sinon MIDI simple multicanal et documentation |
| Plages et défauts des dialogues absents du manuel | mesures dans FL, et fixtures golden |
| Presets `.fsc` de FL non redistribuables | presets originaux et import des `.fsc` de l'utilisateur |
| Windows moins testé | CI dès M0 et validation réelle en M8 |
| Anciens sets Live cassés par une mise à jour | état versionné et tests de migration |

---

## 10. Licence, attribution et distribution (gratuit)

**Licence : GPL-3.0-or-later**, avec une condition additionnelle d'attribution, autorisée par la GPLv3 §7(b). Les fichiers sont dans le repo : `LICENSE`, `NOTICE`, `THIRD_PARTY.md`.
- Tout le monde peut utiliser, étudier, modifier, forker et redistribuer le plugin, y compris le vendre. Mais toute version dérivée **doit rester sous GPL**, avec son code source.
- **Attribution obligatoire** : « Based on Clavion by <auteur> – <URL> » dans la fenêtre About et dans le README de toute copie ou version dérivée. Les versions modifiées doivent être marquées comme telles (GPLv3 §5a).
- En-tête de chaque fichier source : `SPDX-License-Identifier: GPL-3.0-or-later`.
- Les contributions sont reçues sous la même licence (`CONTRIBUTING.md`).
- **Code GPL réutilisable** : celui de LibreArp-Plus (GPLv3) peut désormais servir, avec mention de son copyright.

**Dépendances**
- **JUCE 8.0.15**, utilisé sous **AGPLv3**. La GPLv3 §13 permet de combiner du code GPLv3 et du code AGPLv3. Aucun compte JUCE n'est nécessaire.
- VST3 SDK : option GPLv3. Pas de logo VST.
- Catch2 (BSL-1.0) : sert uniquement aux tests, n'est pas distribué.

**Distribution**
- **macOS** : signature Developer ID et **notarisation** avec ton compte Apple Developer (M8), installeur `.pkg` signé.
- **Windows** : SignPath Foundation (signature gratuite pour l'open source) à demander, sinon avertissement SmartScreen. Installeur Inno Setup.
- Releases GitHub, `CHANGELOG.md`, versions SemVer. Pas de télémétrie.

---

## 11. Avancement

### M0 : fait le 2026-12-08
- [x] Projet CMake + JUCE 8.0.15 + Catch2 v3.16.1 ; VST3, AU, Standalone (C++20).
- [x] Cœur `core/` (sans JUCE) :
  - modèle `Note` / `Pattern` aligné sur l'API FL ;
  - `RenderList` (MIDI simple) et `Scheduler` synchronisé sur l'hôte (sans verrou ni allocation) ;
  - `RcuBox` (publication RCU) ;
  - état versionné (`StateCodec` v1).
- [x] 24 tests (1 170 assertions) : invariance à la taille de bloc, bouclage, saut, arrêt, gigue, notes orphelines, état. Verts aussi sous ThreadSanitizer et ASan/UBSan.
- [x] Plugin M0 : motif de test, canal MIDI de sortie, état transport, **journal des touches reçues** (pour l'audit dans Live). `auval` PASS, **pluginval niveau 10 SUCCESS**.
- [x] CI GitHub Actions (macOS + Windows, tests, pluginval, auval, sanitizers). Elle tournera au premier push.
- [x] LICENSE (GPLv3), NOTICE (attribution §7b), THIRD_PARTY, CONTRIBUTING, CHANGELOG, README.
- [x] ADR 0001 à 0005.
- [x] Protocoles de recherche dans `docs/research/`.
- [x] Scripts FL `Clavion Fixture Input` et `Clavion Dump Notes`, installés dans FL (Tools > Scripting > Clavion). Testés sur une API simulée.
- [x] Lu `Piano roll script reference.txt` : velocity par défaut 0.8 confirmée ; `getDefaultNoteProperties()` donnera la release par défaut.

### M1 à M6 : code écrit le 2026-12-08 (à valider dans Live)
- [x] Cœur : historique par diff (undo/redo), sélection, snap (tous les modes), gammes (16 types, détection), opérations d'édition (Edit, Select, Group, Slice, espaces), Glue, Quick chop, Quick quantize.
- [x] Outils de traitement : Quantize (grilles, grooves, Start, Sensitivity, Duration, 4 modes, niveaux), Chop (motifs, Time, Absolute, Group, niveaux), Arpeggiate (motifs, Pattern/Range mode, Range, Sync, Gate, notes tenues), Strum (Start/End, tensions, vélocité, Preserve end, Trigger ahead, Alternate), Flip (horizontal, Preserve start times, vertical). Presets originaux.
- [x] Clavier : dispositions QWERTY, AZERTY Mac et Windows, QWERTZ ; raccourcis par caractère ou par position ; clavier de saisie vers piano ; touches réservées à Live. Couche native macOS (moniteur NSEvent, Shift gauche/droit, détection TIS) et Windows (scan codes, non testée sur machine).
- [x] Sortie MPE (bend par note, CC74, CC10, pression, slides, porta) et messages de configuration MPE ; MIDI thru ; audition.
- [x] Fichiers MIDI (import type 0/1, export type 0) et glisser du pattern vers Live.
- [x] État v2 avec migration v1.
- [x] Interface complète : barre d'outils, clavier, règle (marqueurs, longueur, sélection temporelle), grille avec tous les outils et modificateurs, Event lane, dialogues avec aperçu en direct, menus, barre d'état.
- [x] 62 tests (environ 2 000 assertions), verts sous ASan/UBSan. pluginval niveau 10 (avec l'éditeur) SUCCESS, auval PASS.
- [x] Captures dans `docs/screenshots/` (générées par la version Standalone).
- [x] Plan de tests manuels : [docs/tests/TESTS_MANUELS.md](docs/tests/TESTS_MANUELS.md).
- [ ] Tests manuels dans Live et comparaison avec FL (fixtures), puis ajustement des valeurs `[?]`.
- [ ] Non fait en v1 à ce stade : ghost notes, outil Interpolate de l'Event lane, mini-aperçu, styles de clavier, clic maintenu (M-15), enregistrement du MIDI entrant, fichiers `.fsc`.

### M0 : reste à faire (de ton côté, dans Live et FL)
- [ ] `docs/research/live-routing.md` : routage VST3 et AU dans Live.
- [ ] `docs/research/live-keys.md` : audit des touches avec le journal du plugin (Mac AZERTY).
- [ ] `docs/research/fl-azerty.md` : comportement de FL en AZERTY.
- [ ] `docs/research/fl-measures.md` : plages des dialogues, seuils souris.
- [ ] Premières fixtures (`docs/research/fl-fixtures.md`).
- [x] Renseigner l'auteur (Temper Lab) et l'URL du repo.
- [x] Créer le repo GitHub et pousser (lance la CI Windows).
