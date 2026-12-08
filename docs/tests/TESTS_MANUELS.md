# Clavion : plan de tests manuels

Tests à faire à la main dans Ableton Live (et dans FL Studio pour comparer). Les tests automatiques (`ctest`, pluginval niveau 10, auval) sont déjà verts. Cette liste couvre ce qu'ils ne peuvent pas voir : le son, la souris, le clavier dans Live et l'écart avec FL.

**Comment l'utiliser** : coche `[x]` ce qui passe. Si un test échoue, note en dessous ce que tu as vu (capture si possible). Les ID entre parenthèses renvoient à [SPEC_PARITE.md](../../SPEC_PARITE.md). Sur Mac, « Ctrl » de FL = Cmd et « Alt » = Option.

Durée estimée : sections 0 à 5 environ 1 h 30 ; section 7 (comparaison avec FL) environ 2 h.

---

## 0. Préparation

- [ ] **P-1** Compiler : `cmake -S . -B build/dev -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build/dev`. Le VST3 et l'AU sont copiés dans `~/Library/Audio/Plug-Ins/`.
- [ ] **P-2** Dans Live : Préférences > Plug-ins > activer « Use VST3 Plug-in System Folders » et « Use Audio Units v2 », puis « Rescan ». Clavion apparaît sous Plug-ins > Temper Lab (VST3 et AU).
- [ ] **P-3** Montage de test (voir [docs/user/live-routing.md](../user/live-routing.md)) :
  - piste MIDI **A** : Clavion **VST3** (Plug-ins > VST3 ; la version AU ne sort pas de MIDI dans Live) ;
  - piste MIDI **B** : un synthé, par exemple Drift. « MIDI From » = A, « Clavion » ; Monitor = In ;
  - piste MIDI **C** : Wavetable en mode MPE (pour la section 8). « MIDI From » = A ; Monitor = In.
  - piste MIDI **D** : Simpler avec un one-shot (pour la section 8 bis). « MIDI From » = A ; Monitor = In.
- [ ] **P-4** Garde FL Studio ouvert à côté pour la section 7, avec les scripts `Clavion Fixture Input` et `Clavion Dump Notes` (Tools > Scripting > Clavion).

## 1. Chargement, état, routage

- [ ] **T-1.1** Charger Clavion en VST3 puis en AU : l'interface s'ouvre (1280×780), redimensionnable, sans erreur. En AU dans Live, un avertissement rouge en haut de la grille demande la version VST3, et « MIDI From » ne propose pas « Clavion » : c'est une limite de Live, le routage se teste uniquement en VST3.
- [ ] **T-1.2** Menu Clavion > File > Load demo pattern : 4 mesures (accords en turquoise, mélodie en rose). Lancer la lecture de Live : la piste B joue en boucle sur 4 mesures, calée sur le tempo.
- [ ] **T-1.3** Sauver le set, fermer Live, rouvrir : notes, couleurs, propriétés, longueur du pattern, snap, gamme, mode de sortie, disposition clavier et marqueurs sont identiques.
- [ ] **T-1.4** Undo de Live (Cmd+Z avec le focus hors du plugin) : ne casse pas l'état de Clavion.
- [ ] **T-1.5** Deux instances de Clavion sur deux pistes : chacune a son propre pattern et sa propre sortie. Copier dans l'une (Cmd+C) puis coller dans l'autre (Cmd+V) fonctionne.
- [ ] **T-1.6** Fermer l'éditeur pendant un glisser de note, ou pendant qu'un dialogue d'outil est ouvert : pas de crash ; le pattern revient à l'état d'avant le geste.
- [ ] **T-1.7** Un set sauvé avec la version M0 (si tu en as un) se recharge : notes conservées, réglages par défaut pour le reste (migration d'état v1 vers v2).
- [ ] **T-1.8** Style « chrome » : polices Chakra Petch (textes) et Pirata One (logo, titres de dialogue, onglet de l'Event lane) bien chargées, pas de police système de remplacement, en VST3 comme en AU.
- [ ] **T-1.9** Molettes des dialogues : glisser vers le haut ou la droite augmente, l'anneau blanc et l'étiquette de valeur suivent ; double clic = valeur par défaut. Panning, Fine pitch et Time du Strum partent du haut (centre).
- [ ] **T-1.10** Réduire la fenêtre à sa largeur minimale : les boutons de droite (OUT, KEYS, DRAG MIDI…) disparaissent proprement, rien ne se chevauche. Les menus déroulants (combo, menu Clavion) restent lisibles.

## 2. Lecture et synchronisation

- [ ] **T-2.1** Boucle Live de 4 mesures, pattern de 4 mesures : aucune note doublée ni sautée au point de boucle, pendant 5 minutes.
- [ ] **T-2.2** Changer le tempo pendant la lecture (60 → 180 BPM) : les notes restent calées.
- [ ] **T-2.3** Cliquer ailleurs dans l'arrangement pendant la lecture (saut) : aucune note bloquée.
- [ ] **T-2.4** Stop pendant une note longue : la note s'arrête aussitôt.
- [ ] **T-2.5** Pendant la lecture, supprimer une note en cours : elle s'arrête (pas de note bloquée). La modifier ou la déplacer : le changement s'entend au tour suivant.
- [ ] **T-2.6** Tête de lecture : une ligne blanche suit la lecture dans la grille et la règle, modulo la longueur du pattern.
- [ ] **T-2.7** Taille de buffer audio 32, puis 2048 : timing identique.
- [ ] **T-2.8** Jouer sur un clavier MIDI branché à la piste A (Monitor = In) : les notes passent vers B (MIDI thru).

## 3. Souris : outils et modificateurs

Prépare le pattern de démo. Teste chaque outil avec sa touche (P, B, N, D, T, C, E, Z, Y) et avec son bouton dans la barre.

### Draw (P)
- [ ] **T-3.1** (D-1) Clic sur le fond : une note apparaît, copie exacte de la dernière note touchée (PR-WIN-12) : longueur, vélocité, pan, release, Mod X/Y, fine pitch, repeats, couleur, slide et porta. Après un clic sur une note, le bouton COL et les boutons SLIDE / PORTA prennent ses valeurs. Après Accept dans Note properties (couleur changée par exemple), la note suivante reprend ces valeurs. Glisser avant de relâcher : elle se déplace. La note s'entend (audition).
- [ ] **T-3.2** (D-2) Shift gauche + glisser sur le fond : la note s'étire pendant le glisser.
- [ ] **T-3.3** (D-3, M-1, K-5) Alt maintenu : ajout et déplacement sans snap.
- [ ] **T-3.4** (M-1) Glisser une note : elle suit le snap. Déplacer une sélection de plusieurs notes : elles bougent ensemble.
- [ ] **T-3.5** (M-2) Clic sur une note, puis Shift pendant le glisser : la hauteur est verrouillée. Puis Cmd : le temps est verrouillé.
- [ ] **T-3.6** (M-3) Bord droit d'une note : curseur ↔, redimensionne (toutes les notes sélectionnées si la note en fait partie). Bord gauche : seulement après Cmd+Opt+Home (Allow resizing from left).
- [ ] **T-3.7** (M-4) Shift + glisser une note : la copie (clone), l'original reste.
- [ ] **T-3.8** (M-5) Shift **droit** + glisser le bord droit d'une sélection : étire toute la sélection. Avec Alt : par pas de 25 %.
- [ ] **T-3.9** (D-5) Clic droit sur une note : supprimée. Glisser droit : supprime tout ce qu'on survole.
- [ ] **T-3.10** (D-7, M-6) Alt + clic droit sur une note : elle s'entend, rien ne change.
- [ ] **T-3.11** (PROP-8) Double clic sur une note : dialogue Note properties. Les changements s'entendent en direct. Cancel annule tout ; Accept crée une seule entrée d'undo.

### Paint (B), Paint drum (N)
- [ ] **T-3.12** (PA-1) Glisser : peint une ligne de notes au pas du snap. Monophonique : les notes chevauchées sont remplacées.
- [ ] **T-3.13** (PA-2) Shift + glisser : peint sans remplacer (accords possibles).
- [ ] **T-3.14** (DR-1, DR-2, DR-3) Paint drum : glisser peint des notes de la longueur du snap sur une seule touche ; clic sur une note existante = muet/actif ; Alt = moitié du snap.

### Delete (D), Mute (T), Slice (C)
- [ ] **T-3.15** (DE-1) Clic ou glisser : supprime.
- [ ] **T-3.16** (MU-1) Clic : bascule muet (note grise, ne joue plus). Glisser : rend muettes toutes les notes survolées.
- [ ] **T-3.17** (SL-1) Slice : glisser verticalement découpe les notes de toutes les touches traversées, à la position du snap.
- [ ] **T-3.18** (SL-2) Slice + Shift + clic : coupe la note sous la souris sans glisser.
- [ ] **T-3.19** (SL-4) **Dans n'importe quel outil**, Shift **droit** + clic gauche : coupe. Shift droit + clic droit : coupe et supprime la plus petite partie.

### Select (E), Zoom (Z), Playback (Y)
- [ ] **T-3.20** (SE-1, M-12) Select : clic = sélection ; glisser = rectangle ; Shift = ajoute ou retire. Dans Draw, Cmd + glisser = rectangle ; Cmd + clic dans le vide ou clic droit dans le vide = tout désélectionner.
- [ ] **T-3.21** Les notes sélectionnées sont rouges (reflet chromé). Le menu Group regroupe : cliquer un membre sélectionne tout le groupe.
- [ ] **T-3.22** (ZO-1) Zoom : glisser = zoom sur la zone ; clic = dézoom. (ZO-2) Dans les autres outils, Cmd + glisser droit = zoom sur la zone.
- [ ] **T-3.23** (PL-1) Playback : glisser horizontalement joue les notes sous la souris (scrub).

### Vue
- [ ] **T-3.24** (M-7) Glisser avec le bouton du milieu : déplace la vue. Sur le clavier de gauche : zoom vertical centré.
- [ ] **T-3.25** (M-8) Shift gauche + glisser droit : déplace la vue.
- [ ] **T-3.26** Molette : défilement vertical. Shift + molette ou geste horizontal du trackpad : défilement horizontal. Cmd + molette ou pincement : zoom horizontal à la souris.
- [ ] **T-3.27** (M-13) Cmd + glisser sur la règle, ou double clic : sélection temporelle (bande rouge) et sélection des notes. Cmd + glisser sur le clavier : sélection d'une plage de hauteurs.
- [ ] **T-3.28** Glisser le losange chromé de la règle : change la longueur du pattern (et de la boucle jouée).
- [ ] **T-3.29** Clic droit sur la règle : ajouter un marqueur, fixer la fin du pattern, insérer ou supprimer l'espace de la sélection temporelle.
- [ ] **T-3.30** Le séparateur entre la grille et l'Event lane se déplace à la souris.

## 4. Event lane et propriétés de note

- [ ] **T-4.1** (PROP-1, PROP-2) La liste en bas à gauche propose Velocity, Panning, Release, Mod X, Mod Y, Fine pitch, Repeats. F = suivante ; Shift+F = précédente.
- [ ] **T-4.2** (PROP-3) Tiges à tête en losange : Pan et Fine pitch partent du centre ; les autres partent du bas. Avec une sélection, seules les notes sélectionnées changent.
- [ ] **T-4.3** Glisser gauche : tracé libre. Glisser droit : ligne droite (EV-1). Shift + glisser : même valeur pour toutes les notes traversées (PROP-4). Alt + clic : valeur par défaut (PROP-5).
- [ ] **T-4.4** (PROP-6) Alt + molette sur une note dans la grille : change la propriété affichée ; Cmd+Alt + molette : réglage fin.
- [ ] **T-4.5** (PROP-9) La barre d'état affiche par exemple « Velocity - 92% », « Panning - 30% left », « Fine pitch - +540 cents ».
- [ ] **T-4.6** (PROP-7) Déplacer une note : ses propriétés la suivent.
- [ ] **T-4.7** Velocity : la piste B joue plus fort ou plus faible. En sortie Plain, le pan, Mod X/Y et le fine pitch ne sont pas envoyés (voir sections 8 et 8 bis). Release : la note-off porte la release velocity (visible dans un moniteur MIDI).
- [ ] **T-4.8** Repeats (1/16, etc.) : la note est rejouée à cette cadence ; des traits apparaissent dans la note.

## 5. Clavier : AZERTY et QWERTY dans Live

Teste avec le Mac en AZERTY, puis si possible avec la disposition « ABC » (QWERTY) dans les préférences macOS. Le bouton « KEYS AZERTY* » doit suivre (`*` = détection automatique). Clique d'abord dans la grille pour donner le focus au plugin.

- [ ] **T-5.1** (KBD-1) Le bouton Keys affiche AZERTY en français, QWERTY en ABC. Forcer une disposition dans son menu fonctionne.
- [ ] **T-5.2** (KBD-2) Outils par la **lettre imprimée** : sur AZERTY, la touche Z (à la place du W QWERTY) = Zoom ; A = rien ; P = Draw. Cmd+Z = Undo ; Cmd+A = Select all ; Opt+A = Arpeggiate.
- [ ] **T-5.3** (KBD-3) Zooms par **position** : Shift + touche « & / 1 » = Quick zoom 1, sans devoir faire Shift deux fois. Shift + « à / 0 » = Center.
- [ ] **T-5.4** (KBD-10) **Cmd+Q, Cmd+W, Cmd+S, Cmd+H, Cmd+,** ne sont jamais capturés : ils agissent sur Live.
- [ ] **T-5.5** La barre d'espace lance ou arrête la lecture de Live même quand le plugin a le focus.
- [ ] **T-5.6** Pour chaque ligne du tableau de l'annexe A : le raccourci agit dans Clavion **et** ne déclenche pas aussi l'action de Live. Note les conflits, en particulier : Cmd+T (nouvelle piste audio dans Live), Cmd+D, Cmd+G, Cmd+M, Cmd+B, Cmd+U, Cmd+L, Cmd+flèches, Suppr, Retour arrière, Pg.Préc/Pg.Suiv. (KBD-11)
- [ ] **T-5.7** (KBD-5, KBD-6) Cmd+T active le clavier de saisie (bouton « PIANO C4 » chromé, lettres dans des étiquettes chromées sur le clavier de gauche). Sur AZERTY : W S X D C V G B H N J , = do4 à si4 ; A é Z " E R ( T … = do5 et au-dessus. La forme est la même qu'en QWERTY (position physique).
- [ ] **T-5.8** (KBD-9) Accord de 3 touches maintenues puis relâchées une par une : chaque note s'arrête à son relâchement, aucune ne reste bloquée. Maintenir une touche longtemps (répétition auto) : une seule note.
- [ ] **T-5.9** Piano actif : P seul joue une note ; Shift+P = outil Draw. Cmd+Z marche toujours.
- [ ] **T-5.10** Boutons − et + : changent l'octave (C3 à C8) ; le libellé suit.
- [ ] **T-5.11** (KBD-8) Gamme réglée et « Snap typing keyboard to scale » coché : les touches hors gamme jouent la note de la gamme la plus proche.
- [ ] **T-5.12** (KBD-4) Shift droit + clic coupe (T-3.19), Shift gauche + clic non : les deux côtés sont bien distingués dans Live.

## 6. Menus, snap, gamme

- [ ] **T-6.1** Chaque entrée des menus Edit, Select, Group, View, Snap, Zoom fait ce que dit son nom, avec le bon raccourci affiché à droite (en AZERTY, les lettres imprimées).
- [ ] **T-6.2** (E-2) Cmd+B : duplique la sélection (ou tout) juste après elle ; les copies sont sélectionnées.
- [ ] **T-6.3** (E-3) Suppr sans sélection : efface toutes les notes (comme FL). Avec une sélection : seulement elle.
- [ ] **T-6.4** (E-4, E-5) Shift+←/→ : décale d'un pas de snap. Cmd+Shift+←/→ : rotation dans le pattern. Shift+↑/↓ : demi-ton. Cmd+↑/↓ : octave.
- [ ] **T-6.5** (E-11) Insert space / Delete space : agissent sur la sélection temporelle de la règle ; sans elle, message dans la barre d'état.
- [ ] **T-6.6** (S-1 à S-3) Snap : chaque mode du menu change la grille de placement. Line suit le zoom. Events colle aux débuts/fins de notes existantes. Markers colle aux marqueurs. Retour arrière : bascule snap / pas de snap.
- [ ] **T-6.7** (TB-3, V-4) Bouton gamme : tonique, type, ombrage (Default, Black notes, Auto). En Auto, les lignes hors gamme sont plus sombres. « Snap piano roll notes to scale » : les notes déplacées restent dans la gamme. « Detect scale from notes » sur la démo : do majeur ou la mineur.
- [ ] **T-6.8** (SL-1 à SL-4 de Select) Select by color, odd, overlapping, stacked, muted, invert, random, time around selection, previous/next time.
- [ ] **T-6.9** (Z-1) Pg.Préc/Pg.Suiv zooment ; Shift+1 à 3 = 1, 4, 16 mesures ; Shift+6 = ajuster aux notes.
- [ ] **T-6.10** Undo / Redo (Cmd+Z, Cmd+Shift+Z et les boutons) : 50 opérations de suite, puis tout annuler, puis tout refaire : état identique. L'infobulle des boutons donne le nom de l'opération.

## 7. Outils de traitement, comparés à FL

Pour chaque outil, le dialogue s'ouvre en haut à droite de la grille. Tout réglage se voit et s'entend en direct. Entrée = Accept, Échap = Cancel, Reset = valeurs par défaut, et Accept = une seule entrée d'undo (TC-1). Sans sélection, l'outil traite toutes les notes.

**Procédure de comparaison avec FL** (protocole complet : [docs/research/fl-fixtures.md](../research/fl-fixtures.md)) :
1. Dans FL, lance `Clavion Fixture Input` pour créer la même partition d'entrée que dans Clavion (ou importe le même `.mid`).
2. Applique l'outil dans FL avec des réglages notés, puis lance `Clavion Dump Notes` : copie le journal dans `docs/research/fixtures/<outil>-<cas>.txt`.
3. Dans Clavion, applique les mêmes réglages et compare : positions, longueurs, hauteurs, vélocités. Note chaque écart.

- [ ] **T-7.1** (Q-1) Quick quantize (Cmd+Opt+Q) et Quick quantize start times (Shift+Q) : la sélection ou tout, au snap global.
- [ ] **T-7.2** (Q-2 à Q-5) Quantize (Opt+Q) : grilles, groove templates, Start, Sensitivity, Duration, les 4 modes, niveau de vélocité du groove. Compare au moins : swing 16e à 50 %, sensitivity à 25 %, « Leave end time ».
- [ ] **T-7.3** (C-1) Quick chop (Cmd+U) : coupe au snap.
- [ ] **T-7.4** (C-2 à C-4) Chop (Opt+U) : chaque motif, Time (1/4x à 4x), Absolute activé et désactivé, Group notes, niveaux Velocity et Pitch.
- [ ] **T-7.5** (A-1 à A-6) Arpeggiate (Opt+A) sur l'accord de démo : chaque motif, Pattern mode, Time, Range 1 à 4, Range mode, Sync Time / Block / Chord, Gate, Velocity, Group. Le motif « Chord + 1/16 » garde l'accord tenu.
- [ ] **T-7.6** (SR-1 à SR-5) Strum (Opt+S) : Time positif (grave vers aigu) et négatif, Tension, Velocity, Preserve end, Trigger ahead, section End, Alternate, Chop chords. Une note seule n'est jamais décalée.
- [ ] **T-7.7** (FL-1, FL-2) Flip (Opt+Y) : horizontal, Preserve start times, vertical. Deux flips de suite = retour à l'état initial.
- [ ] **T-7.8** (GL-1) Glue (Cmd+G) : réunit les notes qui se touchent, de même hauteur et même couleur.
- [ ] **T-7.9** Pour chaque outil, mesure dans FL les plages et valeurs par défaut des potentiomètres (TC-4) et note-les dans `docs/research/fl-measures.md`. Ce sont elles qui fixeront les valeurs définitives de Clavion.

## 8. Sortie MPE

- [ ] **T-8.1** Bouton « Out » > MPE, plage de pitch bend 48. Piste C (Wavetable MPE) : la démo joue correctement.
- [ ] **T-8.2** Fine pitch d'une note à +500 cents : elle sonne une quarte plus haut ; les autres notes de l'accord ne bougent pas.
- [ ] **T-8.3** Pan par note : avec un synthé MPE tiers qui associe le CC10 au panoramique, chaque note de l'accord sort à sa place. Avec Wavetable et les autres instruments de Live, pas d'effet audible : c'est attendu, Live n'utilise pas le CC10 (voir [live-routing.md](../user/live-routing.md)). Vérifier au moins dans un moniteur MIDI que le CC10 part sur le canal de chaque note. Mod X : brillance (CC74). Mod Y : pression.
- [ ] **T-8.4** Slide (outil S, puis dessiner une note de même couleur qui chevauche) : la note en cours glisse vers la hauteur de la slide note. Porta (O) : glissement court depuis la note précédente.
- [ ] **T-8.5** Repasser en « Plain MIDI » canal 3 : la piste B ne reçoit plus que le canal 3 ; pas de note bloquée au changement.
- [ ] **T-8.6** Plus de 15 notes simultanées en MPE : les plus anciennes sont volées proprement, sans note bloquée.

## 8 bis. Sortie Mono bend (glide sur n'importe quel instrument)

Piste D : Simpler avec un one-shot (808 ou basse), « MIDI From » = la piste de Clavion, « Monitor » = In. Dans Simpler, régler la plage de pitch bend à 12 demi-tons. Le nom et l'emplacement exacts de ce réglage sont à vérifier dans ta version de Live ; si Simpler n'a pas 12, prendre la valeur qu'il propose et la même dans Clavion.

- [ ] **T-8b.1** Bouton « Out » > Mono bend > canal 1, puis « Pitch bend range » > 12. Le bouton affiche « OUT MONO CH 1 ».
- [ ] **T-8b.2** Note longue en do3 + slide note (S) de même couleur en sol3 qui démarre au milieu : le one-shot glisse d'une quinte pendant la longueur de la slide note, puis reste en sol.
- [ ] **T-8b.3** Deux slides enchaînées (sol3 puis mi3) : la seconde part de sol, pas de do.
- [ ] **T-8b.4** Slide de couleur différente de la note : aucun effet.
- [ ] **T-8b.5** Porta (O) sur une note qui suit une autre note : glissement court depuis la note précédente, sur Simpler.
- [ ] **T-8b.6** Note suivante après une slide : elle sonne juste, sans bend résiduel.
- [ ] **T-8b.7** Stop pendant un glissement, puis clic sur le clavier de gauche ou jeu au clavier MIDI : la note sonne juste.
- [ ] **T-8b.8** Mettre une plage différente dans Clavion (24) et dans Simpler (12) : le glide va trop loin. C'est normal : vérifier que le texte du menu dit bien de régler la même valeur.
- [ ] **T-8b.9** Repasser en Plain MIDI : plus de pitch bend, et la note suivante sonne juste.
- [ ] **T-8b.10** Même test avec un synthé tiers sans MPE (Serum 1, Massive, etc.), en réglant sa plage de bend comme Clavion.
- [ ] **T-8b.11** Accord + slide en Mono bend : tout l'accord glisse ensemble. C'est la limite connue du mode : un seul bend par canal.

## 9. Fichiers MIDI

- [ ] **T-9.1** (F-2) Export (Cmd+Shift+M) puis import (Cmd+M) : même notes, mêmes vélocités, couleur = canal.
- [ ] **T-9.2** Import d'un `.mid` exporté par FL et d'un autre exporté par Live : notes, tempo et signature reconnus.
- [ ] **T-9.3** Glisser le bouton « Drag MIDI » vers un slot de clip de Live : un clip MIDI identique au pattern est créé. Vers le Bureau : un fichier `Clavion pattern.mid`.
- [ ] **T-9.4** Importer un fichier corrompu (renommer un `.txt` en `.mid`) : message d'erreur dans la barre d'état, pas de crash.

## 10. Robustesse et performance

- [ ] **T-10.1** 5 000 notes (dupliquer la démo avec Cmd+B jusqu'à environ 5 000) : le défilement et le zoom restent fluides ; la lecture ne craque pas.
- [ ] **T-10.2** CPU de Live au repos avec Clavion ouvert : négligeable (moins de 1 %).
- [ ] **T-10.3** Ouvrir et fermer l'éditeur 20 fois pendant la lecture : pas de fuite ni de crash.
- [ ] **T-10.4** Enregistrer, puis Recall d'un set avec 8 instances : chargement rapide.

## 11. Windows (quand un PC est disponible)

- [ ] **T-11.1** Le VST3 produit par la CI (artefact GitHub Actions) se charge dans Live pour Windows.
- [ ] **T-11.2** Clavier AZERTY Windows : bouton Keys = AZERTY ; T-5.2, T-5.3 et T-5.7 passent. Ctrl remplace Cmd ; Quick quantize = Ctrl+Q.
- [ ] **T-11.3** Shift droit et Shift gauche distingués (T-5.12).
- [ ] **T-11.4** Sections 2, 3 et 4 rapidement.

## 12. Mesures `[?]` à faire dans FL

À reporter dans `docs/research/fl-measures.md`. Ces mesures remplaceront les valeurs provisoires du code.

- [ ] **M-1** Valeur par défaut de la release d'une note neuve (script `Clavion Dump Notes` : `getDefaultNoteProperties`).
- [ ] **M-2** Numérotation des octaves (C5 = 60 dans Clavion, comme FL ?).
- [ ] **M-3** Paliers exacts du Time multiplier (Chopper, Arpeggiator).
- [ ] **M-4** Strum : décalage maximal (Time = 100 %) en ticks ou en temps, et forme de la courbe de tension.
- [ ] **M-5** Flip : axe de symétrie (sélection, pattern ou mesure ?).
- [ ] **M-6** Arpeggiator Sync « Chord » quand les notes de l'accord finissent à des moments différents.
- [ ] **M-7** Select odd : définition exacte.
- [ ] **M-8** Paint : la sélection Shift est-elle « empiler » ou « remplacer » ? (PA-2)
- [ ] **M-9** Seuils de la souris : zone de redimensionnement du bord, durée du clic maintenu.

---

## Annexe A : raccourcis de Clavion

Générée depuis `defaultBindings()` (code). « Physique » = la même position sur toutes les dispositions ; les autres suivent la lettre imprimée.

| Action | Mac AZERTY | Mac QWERTY | Windows AZERTY |
|---|---|---|---|
| Draw | P | P | P |
| Paint | B | B | B |
| Paint drum | N | N | N |
| Delete tool | D | D | D |
| Mute tool | T | T | T |
| Slice | C | C | C |
| Select | E | E | E |
| Zoom | Z | Z | Z |
| Playback | Y | Y | Y |
| Portamento | O | O | O |
| Slide | S | S | S |
| Next / previous property | F / Shift+F | F / Shift+F | F / Shift+F |
| Keyboard labels | M | M | M |
| Toggle snap | Backspace | Backspace | Backspace |
| Show event editor | Shift+Enter | Shift+Enter | Shift+Enter |
| Typing keyboard to piano | Cmd+T | Cmd+T | Ctrl+T |
| Ghost channels (v2) | Opt+V | Opt+V | Alt+V |
| Scale shading | Opt+B | Opt+B | Alt+B |
| Allow resizing from left | Cmd+Opt+Home | Cmd+Opt+Home | Ctrl+Alt+Home |
| Undo / Redo | Cmd+Z / Cmd+Shift+Z | Cmd+Z / Cmd+Shift+Z | Ctrl+Z / Ctrl+Shift+Z |
| Cut / Copy / Paste | Cmd+X / C / V | Cmd+X / C / V | Ctrl+X / C / V |
| Delete | Del | Del | Del |
| Duplicate | Cmd+B | Cmd+B | Ctrl+B |
| Select all / Deselect | Cmd+A / Cmd+D | Cmd+A / Cmd+D | Ctrl+A / Ctrl+D |
| Shift left / right | Shift+← / → | Shift+← / → | Shift+← / → |
| Rotate left / right | Cmd+Shift+← / → | Cmd+Shift+← / → | Ctrl+Shift+← / → |
| Transpose semitone | Shift+↑ / ↓ | Shift+↑ / ↓ | Shift+↑ / ↓ |
| Transpose octave | Cmd+↑ / ↓ | Cmd+↑ / ↓ | Ctrl+↑ / ↓ |
| Discard lengths | Shift+D | Shift+D | Shift+D |
| Change color | Opt+C | Opt+C | Alt+C |
| Mute / Unmute | Opt+M / Opt+Shift+M | Opt+M / Opt+Shift+M | Alt+M / Alt+Shift+M |
| Insert space / Slice & insert / Delete space | Cmd+Ins / Cmd+Opt+Ins / Cmd+Del | idem | Ctrl+Ins / Ctrl+Alt+Ins / Ctrl+Del |
| Select one / more at random | Shift+R / Shift+M | Shift+R / Shift+M | Shift+R / Shift+M |
| Select by color / odd / invert | Shift+C / Shift+O / Shift+I | idem | idem |
| Select time around selection | Cmd+Enter | Cmd+Enter | Ctrl+Enter |
| Select previous / next time | Cmd+← / → | Cmd+← / → | Ctrl+← / → |
| Group / Ungroup | Shift+G / Opt+G | Shift+G / Opt+G | Shift+G / Alt+G |
| Quick quantize | Cmd+Opt+Q | Cmd+Opt+Q | Ctrl+Q |
| Quick quantize start times | Shift+Q | Shift+Q | Shift+Q |
| Quantize... | Opt+Q | Opt+Q | Alt+Q |
| Quick chop / Chop... | Cmd+U / Opt+U | Cmd+U / Opt+U | Ctrl+U / Alt+U |
| Glue | Cmd+G | Cmd+G | Ctrl+G |
| Arpeggiate... | Opt+A | Opt+A | Alt+A |
| Strum... | Opt+S | Opt+S | Alt+S |
| Flip... | Opt+Y | Opt+Y | Alt+Y |
| Zoom in / out | PgUp / PgDn | PgUp / PgDn | PgUp / PgDn |
| Quick zoom 1 / 2 / 3 (physique) | Shift+1 / 2 / 3 | Shift+1 / 2 / 3 | Shift+1 / 2 / 3 |
| Zoom out far / selection / fit (physique) | Shift+4 / 5 / 6 | idem | idem |
| Center (physique) | Shift+0 | Shift+0 | Shift+0 |
| Import / Export MIDI | Cmd+M / Cmd+Shift+M | Cmd+M / Cmd+Shift+M | Ctrl+M / Ctrl+Shift+M |
| Add marker / auto marker | Opt+T / Cmd+Opt+T | Opt+T / Cmd+Opt+T | Alt+T / Ctrl+Alt+T |
| Réservé v2 (Quick legato) | Cmd+L | Cmd+L | Ctrl+L |
| Annuler un geste, fermer un dialogue, désélectionner | Esc | Esc | Esc |

Jamais capturés (laissés à Live) : Cmd+Q, Cmd+W, Cmd+S, Cmd+H, Cmd+, et la barre d'espace.
