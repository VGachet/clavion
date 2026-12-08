# Spécification de parité : Piano roll FL Studio

Source : le manuel en ligne d'Image-Line (`clavion.htm`, `clavion_menu.htm`, `basics_shortcuts.htm`, `automation_eventeditor.htm`, `clavion_riff.htm`, `clavion_chordprogression.htm`, `clavion_scripting_api.htm`), lu le 2026-12-08.

**Statuts** : `[ ]` à faire, `[~]` implémenté dans Clavion (tests unitaires et captures), reste à comparer à FL dans Live (voir [docs/tests/TESTS_MANUELS.md](docs/tests/TESTS_MANUELS.md)), `[x]` fait et validé contre FL, `[?]` à vérifier dans FL (manuel ambigu).

**Notation** : sur macOS, Ctrl = Cmd et Alt = Option. « L- » et « R- » distinguent les touches gauche et droite.

**Périmètre v1** : seul DAW visé, Ableton Live. Claviers QWERTY et AZERTY. Outils de traitement : Quantize, Chop, Arpeggiate, Strum, Flip (et Glue). Les items marqués **(v2)** sont hors périmètre.

**Sous-pages lues le 2026-12-08** : Quantizer, Chopper, Arpeggiator, Strum, Flip, Toolbar panels. **Le manuel ne donne ni plage ni valeur par défaut pour les potentiomètres** : à mesurer dans FL en M0.

**Sous-pages encore à extraire** : General settings (clic maintenu), MIDI import. Les sous-pages Flam, Claw, Limit, Randomizer, Scale levels, LFO et Articulate sont pour la v2.

---

## 1. Fenêtre et concepts (PR-WIN)

- [~] PR-WIN-1 La hauteur est sur l'axe vertical (grave en bas) et le temps sur l'axe horizontal, avec une règle de mesures en haut.
- [~] PR-WIN-2 Volet haut : grille de notes. Volet bas : Event Editor. Les deux sont séparés par un séparateur déplaçable.
- [~] PR-WIN-3 Clavier de prévisualisation à gauche. Un clic joue la note (sauf pendant la lecture).
- [~] PR-WIN-4 Barres de défilement avec un curseur de zoom horizontal et des cases de zoom vertical.
- [ ] PR-WIN-5 Mini-aperçu du piano roll dans la barre de défilement (option).
- [ ] PR-WIN-6 Liste déroulante « Target channel ». Les channels qui ont des notes sont cochés. La molette parcourt les channels qui ont des notes ; Ctrl+molette les parcourt tous.
- [ ] PR-WIN-7 Clic droit sur « Target channel » : ouvre l'interface de l'instrument (équivalent plugin : action configurable).
- [ ] PR-WIN-8 Auto locate : au changement de pattern, le premier channel qui a des notes est sélectionné.
- [ ] PR-WIN-9 Menu contextuel des outils : clic milieu + clic droit, n'importe où.
- [ ] PR-WIN-10 Signature rythmique par pattern. Elle n'affecte que la grille et le métronome.
- [ ] PR-WIN-11 Mode détaché (Detached).
- [~] PR-WIN-12 La longueur par défaut d'une nouvelle note est celle de la dernière note touchée.

## 2. Outils de la barre (PR-TOOL)

| ID | Outil | Touche |
|---|---|---|
| PR-TOOL-DRAW | Draw | P |
| PR-TOOL-PAINT | Paint | B |
| PR-TOOL-DRUM | Paint drum sequencer | N |
| PR-TOOL-DEL | Delete | D |
| PR-TOOL-MUTE | Mute | T |
| PR-TOOL-INTERP | Interpolate | I |
| PR-TOOL-SLICE | Slice | C |
| PR-TOOL-SEL | Select | E |
| PR-TOOL-ZOOM | Zoom | Z |
| PR-TOOL-PLAY | Playback (scrub) | Y |

### Draw (P)
- [~] D-1 Clic gauche sur le fond : ajoute une note. Glisser avant de relâcher : la repositionne.
- [~] D-2 L-Shift + glisser gauche : ajoute une note et règle sa longueur (mode étirement).
- [~] D-3 Alt : ajoute sans snap.
- [~] D-4 Ctrl : sélection.
- [~] D-5 Clic droit sur une note : la supprime. Glisser droit : supprime plusieurs notes.
- [ ] D-6 Clic droit maintenu sur le fond : outil Slice (si l'option clic maintenu est active).
- [~] D-7 Alt + clic droit : scrub ou audition.

### Paint (B)
- [~] PA-1 Glisser gauche : peint une ligne de notes. Les nouvelles notes sont monophoniques par défaut : elles remplacent les notes qui se chevauchent.
- [~] PA-2 Shift : désactive le remplacement monophonique (permet d'empiler des accords). `[?]` Le manuel est contradictoire sur ce point.
- [~] PA-3 Clic droit : supprime. Ctrl : sélection.

### Paint drum (N)
- [~] DR-1 Clic ou glisser : ajoute ou peint des notes de la longueur du snap.
- [~] DR-2 Clic gauche sur une note existante : bascule muet/actif.
- [~] DR-3 Alt : peint à la moitié du snap.
- [~] DR-4 Clic droit ou glisser droit : supprime. Clic droit maintenu : Slice. Ctrl : sélection.

### Delete (D), Mute (T)
- [~] DE-1 Clic ou glisser : supprime. Ctrl+glisser : sélectionne, puis la touche Suppr efface.
- [~] MU-1 Clic : bascule muet. Glisser : rend muettes plusieurs notes. Clic droit : supprime. Ctrl : sélection.

### Slice (C)
- [~] SL-1 Glisser verticalement : coupe les notes le long de la ligne tracée.
- [~] SL-2 Shift : coupe sans glisser. Shift+Alt : idem, sans snap.
- [ ] SL-3 L-Shift sur un point de coupe ou le côté droit d'un accord : redimensionne l'accord et ses coupes.
- [~] SL-4 R-Shift + clic gauche (dans tout outil) : coupe. R-Shift + clic droit : coupe et supprime la plus petite partie.

### Select (E), Zoom (Z), Playback (Y), Interpolate (I)
- [~] SE-1 Clic : sélectionne. Glisser : rectangle. Shift : ajoute ou retire de la sélection.
- [~] ZO-1 Glisser gauche : zoom sur la zone. Clic sur le fond : dézoom. Clic droit : bascule zoom/dézoom. Clic droit sur l'icône : menu de zoom rapide.
- [~] ZO-2 Dans les autres outils, Ctrl + glisser droit zoome.
- [~] PL-1 Clic sur des notes : les joue. Glisser : scrub.
- [ ] IN-1 Glisser horizontalement : interpole les données d'événements réelles (pas les propriétés de note).

### Divers
- [ ] TOOL-X1 Molette avec le bouton droit enfoncé : change d'outil.
- [ ] TOOL-X2 Bouton Play/Pause du piano roll : clic droit pendant la lecture = stop et retour à la position de départ ; à l'arrêt = retour au début.

## 3. Contrôles de la barre d'outils (PR-TB)

- [~] TB-1 Icône Tools : clic gauche = menu Tools. Clic droit = Chord progression **(v2)**. Clic milieu = Riff machine **(v2)**.
- [~] TB-2 Icône Snap : clic gauche = menu Snap ; clic droit = longueur de note par défaut.
- [~] TB-3 Snap to scale : clic gauche = activer/désactiver ; clic droit = choix de la tonique et de la gamme. Options : snap des notes du piano roll, snap du MIDI entrant (« All devices » et « Typing keyboard to piano »), ombrage (Default, Black notes, Auto). Les notes ne sont snappées que quand on les déplace.
- [ ] TB-4 Stamp (§9) **(v2)**.
- [~] TB-5 Toggle Portamento (O). Toggle Slide (S).
- [~] TB-6 Sélecteur de couleur de note : clic gauche = choix de la couleur courante ; clic droit = couleur personnalisée ou palette.
- [ ] TB-7 Sélecteur de ghosts : clic gauche = panneau des ghost channels ; clic droit = Show all / Show none (Alt+V), ghost tracks, ghost pattern clips.
- [~] TB-8 Cible de l'Event Editor (Target control).
- [ ] TB-9 Interrupteur de groupement des notes et des patterns.
- [ ] TB-10 Bouton de mode sélection (agit comme Ctrl maintenu).

## 4. Propriétés de note et Event Editor (PR-PROP, PR-EV)

**Plages** (API de scripting FL) :

| Propriété | Plage | Défaut | Remarque |
|---|---|---|---|
| key | 0..131 | – | `[?]` 48 = C4 ou 60 = C5 |
| velocity | 0..1 | 0.8 | |
| release | 0..1 | `[?]` | |
| pan | 0..1 | 0.5 | |
| fcut (Mod X) | 0..1 | 0.5 | |
| fres (Mod Y) | 0..1 | 0.5 | |
| pitchofs | -120..120 | 0 | en dixièmes de demi-ton (hint observé : « +540 cents ») |
| color | 0..15 | 0 | |
| repeats | 0..14 | 0 | 0 aucun, 1 1/4, 2 1/8 pointée, 3 1/4 triolet, 4 1/8, 5 1/16 pointée, 6 1/8 triolet, 7 1/16, 8 1/32 pointée, 9 1/16 triolet, 10 1/32, 11 1/64 pointée, 12 1/32 triolet, 13 1/64, 14 1/64 triolet |
| group | entier | 0 | 0 = sans groupe |

Booléens : slide, porta, muted, selected.

- [~] PROP-1 Cibles du volet bas : Velocity, Pan, Release, Mod X, Mod Y, Pitch (fine), Repeats `[?]`, puis les automations (CC, etc.).
- [~] PROP-2 Changement de cible : menu, molette sur le sélecteur, F (propriété suivante), Shift+F.
- [~] PROP-3 Affichage en « sucettes » (ligne verticale surmontée d'un cercle). Les notes qui commencent en même temps ont des valeurs indépendantes : sélectionner une note pour éditer la sienne. Pan et pitch sont centrés sur zéro ; velocity et release partent du bas.
- [~] PROP-4 Shift + glisser gauche dans le volet : met toutes les notes traversées à la même valeur.
- [~] PROP-5 Alt + clic : réinitialise la valeur.
- [~] PROP-6 Alt+molette sur une note : modifie la propriété courante (velocity par défaut). Ctrl+Alt+molette : réglage fin.
- [~] PROP-7 La propriété suit la note quand on la déplace.
- [~] PROP-8 Double clic sur une note : dialogue « Note properties » (toutes les propriétés, plus la barre de longueur en option).
- [~] PROP-9 Hint dans la barre d'état pendant l'édition (par exemple « Velocity - 92% »).

### Outils de l'Event Editor
- [~] EV-1 Draw (P) : glisser gauche = tracé libre ; glisser droit = ligne droite ; Shift = verrouillage vertical ; Ctrl = sélection temporelle ; Alt = sans snap.
- [ ] EV-2 Paint (B) : sans snap ; glisser droit = ligne ou interpolation.
- [~] EV-3 Erase (D) : glisser = événements marqués en rouge puis supprimés ; remise à la valeur du début de la plage.
- [ ] EV-4 Interpolate (I) : glisser gauche = interpolation linéaire ; glisser droit = spline.
- [ ] EV-5 Select et Zoom (Z), clic droit pour dézoomer.
- [ ] EV-6 Sélection temporelle : double clic ou Ctrl + clic sur la règle, puis glisser.
- [ ] EV-7 Auto smoothing au relâchement de la souris.
- [ ] EV-8 Menu de l'Event Editor : Open/Save automation, Import MIDI (CC), Edit (Cut, Copy, Paste, Delete, Select all, Select prev/next Ctrl+←/→, Insert/Delete space, Insert current value Ctrl+I, Turn into automation clip avec sensibilité), Tools (Scale levels Alt+X, LFO Alt+O), View, Snap (s'applique au seul Draw), Zoom.

## 5. Souris et modifieurs, vue d'ensemble (PR-MOUSE)

- [~] M-1 Glisser gauche une note : la déplacer (avec snap ; Alt = sans snap).
- [~] M-2 Clic puis Shift en glissant horizontalement : hauteur verrouillée. Clic puis Ctrl en glissant verticalement : temps verrouillé.
- [~] M-3 Bord droit : redimensionner. Bord gauche : seulement si « Allow resizing from left » est actif (Ctrl+Alt+Home).
- [~] M-4 Shift + glisser une sélection : la cloner.
- [~] M-5 R-Shift + glisser le bord droit (ou la poignée) : étirer la sélection. Alt+R-Shift : par pas de 25 %.
- [~] M-6 L-Alt + clic droit : audition.
- [~] M-7 Glisser milieu : déplacer la vue sur les deux axes. Glisser milieu sur le clavier : zoom vertical centré sur la note.
- [~] M-8 L-Shift + glisser droit : déplacer la vue.
- [ ] M-9 Double clic droit sur un ghost : passer sur son channel.
- [ ] M-10 Clic droit sur le séparateur : inverser (flip) l'Event Editor.
- [ ] M-11 Clic droit sur une touche du clavier : menu des étiquettes (style List : renommer).
- [~] M-12 Ctrl + clic sur une note : la sélectionner. Ctrl + glisser : rectangle. Ctrl+Shift : ajouter ou retirer. Ctrl + clic dans le vide : désélectionner. Clic droit dans le vide : désélectionner.
- [~] M-13 Ctrl + clic ou double clic sur la règle, puis glisser : sélection temporelle. Ctrl + clic sur le clavier, puis glisser : sélection d'une plage de hauteurs.
- [~] M-14 Shift+molette sur des notes : les décaler, si « Nudge with wheel » est actif ; sinon Shift+Alt+molette. Le pas dépend du PPQ.
- [ ] M-15 Clic maintenu (General settings) : sur une note = la copier ; à l'ajout = cycle slide/porta ; entre deux notes voisines = les coller. `[?]` Durée du maintien à mesurer.

## 6. Raccourcis clavier (PR-KEY)

- [~] K-1 Outils : B, C, D, E, I, N, P, T, Y, Z. Toggles : O (porta), S (slide).
- [~] K-2 F : propriété suivante de l'Event lane. M : mode d'affichage du clavier.
- [~] K-3 G et K : channel au-dessus ou en dessous. H et J : channel au-dessus ou en dessous qui a des notes.
- [~] K-4 Retour arrière : bascule du snap global. Suppr : supprimer. Page Up/Down : zoom centré sur le curseur.
- [~] K-5 Alt maintenu : sans snap.
- [~] K-6 Shift+Entrée : afficher ou masquer l'Event Editor. Shift+0 : centrer sur la tête de lecture (rangée de chiffres, pas le pavé numérique).
- [ ] K-7 Clavier de saisie vers piano : voir PR-KBD ci-dessous.
- Les raccourcis des menus sont dans §7.

### Claviers QWERTY et AZERTY (PR-KBD)
- [~] KBD-1 Détection automatique de la disposition (macOS : TIS/UCKeyTranslate ; Windows : HKL/ToUnicodeEx). Choix manuel : Auto, QWERTY, AZERTY, QWERTZ.
- [~] KBD-2 Raccourcis liés **par caractère** : lettres d'outils, O, S, F, G/H/J/K, M, et Ctrl/Cmd+lettre. Sur AZERTY, c'est la touche qui porte la lettre.
- [~] KBD-3 Raccourcis liés **par position physique** : rangée de chiffres (Shift+0 à 6 ; sur AZERTY, les chiffres demandent Shift).
- [~] KBD-4 Shift et Alt gauche/droite distingués (code natif, macOS et Windows).
- [~] KBD-5 Clavier de saisie vers piano : Ctrl/Cmd+T l'active ou le désactive ; une fois actif, les touches seules jouent des notes et Shift+touche déclenche le raccourci d'outil (Shift+P = Draw).
- [~] KBD-6 Disposition du piano liée **par position physique**. Rangées de référence en QWERTY : Z X C V… (48 et plus), S D G H J… (dièses), Q W E R… (60 et plus), 2 3 5 6 7… (dièses). La forme est identique en AZERTY : W X C V… / Q S… pour les dièses, etc. `[?]` À confirmer : FL suit-il la position ou la lettre imprimée ?
- [ ] KBD-7 Octave : Alt + pavé numérique 2 à 6, avec une alternative pour les claviers sans pavé numérique.
- [~] KBD-8 Option de contrainte à la gamme. Lettres de la disposition détectée affichées sur les touches du clavier à l'écran.
- [~] KBD-9 Pas de note-off en double quand on appuie sur plusieurs touches ; la répétition automatique du système est ignorée ; toutes les notes sont relâchées à la perte du focus.
- [~] KBD-10 Dans Live : mode de capture des touches quand le plugin a le focus (moniteur NSEvent ou hook Windows) ; Cmd+Q, Cmd+W et Cmd+S ne sont jamais capturés ; indicateur de focus.
- [ ] KBD-11 `[?]` Audit de chaque raccourci de cette spec dans Live (macOS et Windows, QWERTY et AZERTY), consigné dans `docs/research/live-keys.md`.

## 7. Menus (PR-MENU)

### File
- [ ] F-1 Open score / Save score as (`.fsc`), drag & drop depuis le menu.
- [~] F-2 Import MIDI (Ctrl+M) : notes seulement. Export MIDI (Shift+Ctrl+M).
- [ ] F-3 Paste from MIDI clipboard (Shift+Ctrl+V), Copy to MIDI clipboard.

### Edit (PR-EDIT)
- [~] E-1 Cut, Copy, Paste (Ctrl+X/C/V). Le collage commence à la première mesure visible.
- [~] E-2 Duplicate (Ctrl+B) : copie la sélection (ou tout) à droite. Une sélection temporelle fixe l'intervalle.
- [~] E-3 Delete (Suppr) : sans sélection, efface tout (notes, slides et événements).
- [~] E-4 Shift left/right (Shift+←/→) : un pas de grille. Rotate (Shift+Ctrl+←/→) : idem, avec bouclage dans la ou les mesures.
- [~] E-5 Transposer d'un demi-ton (Shift+↑/↓) ou d'une octave (Ctrl+↑/↓).
- [~] E-6 Discard lengths (Shift+D).
- [~] E-7 Allow resizing from left (Ctrl+Alt+Home).
- [ ] E-8 Nudge notes with mouse wheel (toggle).
- [~] E-9 Change color (Alt+C) : la sélection ou tout.
- [~] E-10 Mute (Alt+M) / Unmute (Alt+Shift+M).
- [~] E-11 Insert space (Ctrl+Ins), Slice & insert space (Ctrl+Alt+Ins), Delete space (Ctrl+Suppr), Trim selection.
- [ ] E-12 Insert current controller value (Ctrl+I), Turn into automation clip (équivalent plugin : export de la voie).

### Tools (PR-TOOLS)

**Règles communes aux dialogues v1**
- [~] TC-1 Boutons Reset (valeurs par défaut) et Accept (applique puis ferme ; une seule entrée d'annulation, Ctrl+Z). Ajout du projet : Annuler/Échap et aperçu en direct dans tous les dialogues.
- [ ] TC-2 Clic sur un contrôle : sa valeur s'affiche dans la barre de hint. Clic droit : copier la valeur.
- [ ] TC-3 `[?]` Règle sélection / partition entière : documentée seulement pour Flip (la sélection, sinon toute la partition). À mesurer pour les autres outils.
- [ ] TC-4 `[?]` Plages, valeurs par défaut et unités de chaque potentiomètre : à mesurer dans FL.
- [~] TC-5 Motifs (Quantizer, Chopper, Arpeggiator) :
  - format interne et presets **originaux** ; import des `.fsc` de l'utilisateur ;
  - conventions de couleur des motifs : vert (1) = bornes et transposition, avec C5 = aucune transposition ; bleu (5) = non découpé ; rose (9) = hors plage d'octaves ; jaune (13) = longueur du motif.

**Quantize**
- [~] Q-1 Quick quantize (Ctrl+Q ; Cmd+Opt+Q sur Mac) : la sélection ou tout, notes et slides, au snap global. Quick quantize start times (Shift+Q).
- [~] Q-2 Dialogue Quantizer (Alt+Q) : Groove template (parcourir, partition dont seuls la position et la longueur des notes comptent). La grille du template s'affiche en lignes rouges.
- [~] Q-3 Start time (de l'original vers le quantisé), Sensitivity (distance à la grille avant de quantiser), Duration (de l'original vers le quantisé ; en mode « Quantize end time », mélange la position de fin).
- [~] Q-4 Modes : Quantize duration, Quantize end time, Leave duration, Leave end time. Le début est toujours quantisé.
- [~] Q-5 Niveaux : mélange des propriétés de note (pan, velocity, pitch…) avec celles du template. `[?]` Nombre de potentiomètres à confirmer.
- [ ] Q-6 `[?]` Une note de template avec velocity 0 supprime la note : s'applique-t-il aux notes quantisées ?

**Chop**
- [~] C-1 Quick chop (Ctrl+U) : découpe les notes longues selon le snap ; la sélection, sinon tout.
- [~] C-2 Dialogue Chopper (Alt+U) : motif (parcourir) avec aperçu en direct, Time multiplier (à gauche plus rapide, à droite plus lent), niveaux (mélange original / motif).
- [~] C-3 Absolute pattern : activé, le découpage suit la grille ; désactivé, il part du début de chaque note.
- [~] C-4 Group notes : groupe les morceaux issus d'une même note.

**Arpeggiate**
- [~] A-1 Dialogue (Alt+A) : motif (parcourir). Les notes du motif sont relatives à la note arpégée (C5 = la note elle-même).
- [~] A-2 Pattern : Normal, Flip vertical, Alternate. Time multiplication par paliers : 1×, 2×, 3×, 4× plus lent ; 1×, 2×, 4×, 8× plus rapide.
- [~] A-3 Range (en octaves) ; Range pattern : Normal (bas-haut), Flip (haut-bas), Alternate (bas-haut-haut-bas).
- [~] A-4 Sync : Time (pas de répétition), Block (fin quand toutes les notes sont relâchées), Chord (fin quand une note de l'accord est relâchée).
- [~] A-5 Gate (raccourcit les notes), Levels, Group notes.
- [~] A-6 Les notes qui couvrent tout le motif restent tenues (non arpégées).
- [ ] A-7 `[?]` Note de référence dans un accord et règle « Chord » quand les notes finissent à des moments différents : à observer.

**Strum**
- [~] SR-1 Dialogue (Alt+S). Un accord est un ensemble de notes qui se chevauchent et commencent au même moment. `[?]` Le début commun est-il obligatoire ?
- [~] SR-2 Section Start (avec un voyant d'activation) :
  - Time : Start (bipolaire ; positif = du grave à l'aigu, négatif = de l'aigu au grave) et Tension (accélération).
  - Velocity : Start (positif = la velocity diminue à chaque note) et Tension.
- [~] SR-3 Preserve end (garde la fin des notes), Trigger ahead (le strum peut commencer avant le temps de l'accord).
- [~] SR-4 Section End (avec un voyant) : Time Start (négatif possible) et Tension.
- [~] SR-5 Chop chords (découpe automatique là où un accord en chevauche un autre), Alternate direction (alterne le sens ; les notes seules ne comptent pas).

**Flip**
- [~] FL-1 Dialogue (Alt+Y) : Flip horizontally, Preserve start times, Flip vertically.
- [~] FL-2 Agit sur la sélection, sinon sur toute la partition.
- [ ] FL-3 `[?]` Axes de symétrie (bornes de la sélection, de la partition ou de la mesure ?) et algorithme de « Preserve start times » : à observer.

**Glue**
- [~] GL-1 Glue (Ctrl+G) : réunit les notes qui se touchent.

**Hors périmètre (v2)**
- [ ] T-v2 Riff machine (Alt+E), Chord progression (Alt+P), Quick legato (Ctrl+L) et Articulate (Alt+L), Flam (Alt+F), Claw machine (Alt+W), Limit (Alt+K), Randomize (Alt+R), Scale levels (Alt+X), LFO (Alt+O), Script… (Ctrl+Alt+Y).
- En v1, leurs raccourcis sont réservés, sans action et sans conflit.

### View (PR-VIEW)
- [ ] V-1 Grille : couleur, contraste (High, Medium, Low), inversion, segments de temps (4 mesures par défaut).
- [ ] V-2 Contenu : étiquettes qui restent à l'écran, ombre, coins arrondis, palette de couleurs (éditer, réinitialiser, presets).
- [ ] V-3 Temps : défilement incrémental, indicateur de temps précis, mini-aperçu.
- [~] V-4 Aides : surlignage de la grille (Alt+B) ; surlignage de la gamme (tonique, type, Default, Black notes, Automatic avec nom affiché dans le hint) ; gammes personnalisées ; longueur dans les propriétés.
- [ ] V-5 Ghost channels (Alt+V), ghosts éditables (Ctrl+Alt+V), forme d'onde en fond (Alt+N).
- [ ] V-6 Clavier : styles (Classic, Modern, Flat, List, renommage) ; étiquettes (None, All, Root, Highlighted, blanches seulement, presets).
- [ ] V-7 Échanger les volets, Flip separator (Shift+Entrée).

### Snap (PR-SNAP)
- [~] S-1 Main (snap global), Line (dépend du zoom), Cell, (none, limité par le PPQ).
- [~] S-2 Pas : 1/6, 1/4, 1/3, 1/2, 1 pas. Temps : 1/6, 1/4, 1/3, 1/2, 1 temps. Mesure.
- [~] S-3 Events (relatif aux événements existants, ghosts compris). Markers.
- [ ] S-4 Le snap global quantise aussi le MIDI entrant (sauf none, Line et Cell).

### Select (PR-SEL)
- [~] SL-1 Deselect (Ctrl+D), Select all (Ctrl+A).
- [~] SL-2 Aléatoire (Shift+R), aléatoire par groupes (Shift+M). `[?]` Le manuel inverse les deux.
- [~] SL-3 Par couleur (Shift+C), notes « odd » (Shift+O), muettes, chevauchées, empilées, inversion (Shift+I).
- [~] SL-4 Temps autour de la sélection (Ctrl+Entrée), temps précédent/suivant (Ctrl+←/→).
- [ ] SL-5 Magic lasso (boucle de la souris, sans clic).

### Group (PR-GRP)
- [~] G-1 Group (Shift+G), Ungroup (Alt+G). Sélectionner, déplacer ou supprimer un membre agit sur tout le groupe. Interrupteur dans la barre.

### Zoom (PR-VIEW-ZOOM)
- [~] Z-1 Page Up/Down. Zoom rapide 1 à 3 (Shift+1 à 3). Zoom out far (Shift+4). Zoom sur la sélection (Shift+5). Zoom « step sequencer » (Shift+6).

### Time markers (PR-MRK)
- [~] MK-1 Add one (Alt+T, nommé), Add auto (Ctrl+T), Add two (début et fin de la sélection), Add one every (1, 2, 4 ou 8 mesures).
- [ ] MK-2 Changement de signature (Shift+Alt+T), marqueur de tonalité, Delete (dans la sélection, ou tout).
- [ ] MK-3 Clic droit sur un marqueur : type. Le type « Pattern length » fixe la longueur du pattern.

### Autres entrées
- [ ] O-1 Target channel, Target control, Auto locate, Auto smoothing, Preview notes during playback, Center (Shift+0), Detached.

## 8. Slide, porta, ghosts (PR-SLIDE, PR-GHOST)

- [~] SLD-1 Une slide note s'affiche avec un triangle au début. Les notes au-dessus ou en dessous glissent vers sa hauteur. La durée du glissement est la longueur de la slide note.
- [~] SLD-2 Porta : glissement court depuis la fin de la note précédente.
- [~] SLD-4 (Clavion, pas dans FL) Rendu des glides dans Live, qui ne peut passer que par le MIDI. Trois modes de sortie :
  - Plain : slides muettes ;
  - MPE : pitch bend par note ;
  - Mono bend : pitch bend du canal, pour tout instrument qui suit le pitch bend (Simpler, one-shots, synthés sans MPE). La dernière note jouée possède le bend, chaque note-on le remet à sa hauteur, et des slides enchaînées repartent de la hauteur atteinte.
- [ ] SLD-3 `[?]` La fin de la section du manuel sur le slide et le porta n'a pas été lue mot à mot : vérifier dans FL.
- [ ] GH-1 Ghosts dans le pattern : pleins, éditables par double clic droit. Ghosts hors pattern : vides, en lecture seule.
- [ ] GH-2 Affichage ou masquage des ghosts par piste et par pattern clip (équivalent plugin : par instance ou channel).

## 9. Stamp et Chord progression (PR-STAMP, PR-CHORD) **(v2, hors périmètre)**

- [ ] ST-1 Menu Stamp : accords mélodiques (+ Advanced), gammes, percussions, Special (Slide up). Les stamps suivent le snap et la gamme.
- [ ] ST-2 « Only one » : retour au mode note seule après une utilisation.
- [ ] ST-3 Accord automatique top-down (la note cliquée est en haut) et bottom-up.
- [ ] ST-4 Clic droit sur l'icône Stamp : progression instantanée à partir des notes existantes, ou accord aléatoire (limité par la sélection temporelle).
- [ ] ST-5 `[?]` Définitions exactes des accords : capturer chaque stamp sur C5 dans FL.
- [ ] CP-1 Panneau du haut : Play, Solo, options de notes (Main, Bass ; notes hors accord : Replace all, Replace clashing, Keep, Snap), Generate (Rework, Start over, Analyze), Count, Octave (+ Transpose), Length (+ Rescale), curseur Conventional ↔ Adventurous.
- [ ] CP-2 Visionneuse : glisser, échanger, redimensionner, ajouter ou retirer des accords. Double clic = alternatives. Double clic dans le vide = nouvel accord. Shift+double clic = accord de passage. Ctrl+glisser = sélection. Suppr.
- [ ] CP-3 Menu clic droit sur un accord : Preview, Preview from, Lock, Main/Bass, Regenerate, Alternatives, Passing, Select, saisie du nom, Invert, Transpose, Fixed bass, Extra notes, Voicing (Block, Open, Octave, Stacked), Color, Snap existing, liens de notes (Replace, Link, Unlink), Copy, Paste, Swap, Delete.
- [ ] CP-4 Presets de progression et de rythme. Saisie de progression (séparateurs `, - espace [ | ]`, chiffres romains, `=`, `.`, `?`). Get current. Accept. Apprentissage par MIDI. Preview d'une seule note.
- [ ] CP-5 Performance : Arp, Chop, Humanize et Bassline, avec leurs paramètres ; Phrasing.
- [ ] CP-6 Avancé : seed fixe, extensions, notes non diatoniques, température, répétitions, contexte, looping bias, longueur par boucle.
- [ ] CP-7 Raccourcis internes : molette, Ctrl+molette, Shift+molette (inversion), Alt+molette (transposition), Espace, Retour arrière, Alt+S, Shift+Z, Ctrl+A/D/C/V/Z, Ctrl+Alt+Z, Ctrl+G, Suppr.

## 10. Riff machine (PR-RIFF) **(v2, hors périmètre)**

- [ ] R-1 Huit étapes, chacune activable :
  1. Note progression
  2. Chord progression
  3. Arpeggiation : pattern, mode Normal/Flip/Alternate, time mul, range, range mode, sync Time/Block/Chord, gate
  4. Mirroring : flip H et V, préserver les départs
  5. Levels & panning : PAN, VEL, REL, MODX, MODY, PITCH, reset, bipolar, seed
  6. Articulation : multiply, variation, seed, use lengths
  7. Groove : pattern, start, sensitivity, duration, quantize mode, levels
  8. Fit : key, scale, Above/Under/Alternate, wrap, plage
- [ ] R-2 Pour chaque étape : Reset, Random, Show details. En bas : Preview up to step, Work on existing score, Length, Start over, Dice, Accept.
- [ ] R-3 Length et Variation sont sans effet quand le snap est (none).
