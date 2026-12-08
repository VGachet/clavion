# Captures d'écran

Générées automatiquement par la version Standalone, ce qui permet de les refaire après chaque changement d'interface :

```sh
CLAVION_SCREENSHOT_DIR="$PWD/docs/screenshots" \
  build/dev/plugin/Clavion_artefacts/Release/Standalone/Clavion.app/Contents/MacOS/Clavion
```

L'application charge le pattern de démo, joue les scènes ci-dessous, écrit les PNG (Retina, 2560×1560) puis se ferme. Le code est dans [plugin/src/ui/Screenshots.cpp](../../plugin/src/ui/Screenshots.cpp). Ce mode n'existe que dans la version Standalone, jamais dans Live.

Les dialogues sont capturés **avec l'aperçu en direct** : les notes de la grille montrent déjà le résultat de l'outil avec ses réglages par défaut.

| Fichier | Ce qu'on voit |
|---|---|
| [01-piano-roll.png](01-piano-roll.png) | Le piano roll avec le pattern de démo : 4 accords (couleur turquoise) et une mélodie (rose). Barre d'outils : menu, outils (Draw actif), snap, gamme, couleur, porta/slide, clavier de saisie, sortie, disposition clavier, glisser MIDI, undo/redo. En bas, l'Event lane en Velocity (tiges et têtes en losange). |
| [02-selection-pan-lane.png](02-selection-pan-lane.png) | La mélodie sélectionnée (notes rouges) ; l'Event lane affiche le panoramique de chaque note, centré sur zéro. |
| [03-quantize.png](03-quantize.png) | Dialogue Quantize : grille ou groove template, Start, Sensitivity, Duration, vélocité du groove, mode des durées. |
| [04-chop.png](04-chop.png) | Dialogue Chop sur les accords : motif (ici « Snap grid »), Absolute, Time, niveaux, Group notes. Les accords sont découpés en double croches. |
| [05-arpeggiator.png](05-arpeggiator.png) | Dialogue Arpeggiate sur les accords : motif 1/16, Pattern mode, Time, Range, Gate, Velocity, Range mode, Sync. Les accords sont devenus des arpèges montants. |
| [06-strum.png](06-strum.png) | Dialogue Strum : section Start (Time, Tension, Velocity, Preserve end, Trigger ahead, Alternate) et section End. Les notes des accords sont décalées du grave vers l'aigu. |
| [07-flip.png](07-flip.png) | Dialogue Flip sur la mélodie : horizontal, Preserve start times, vertical. La mélodie est retournée dans le temps. |
| [08-note-properties.png](08-note-properties.png) | Double clic sur une note : toutes ses propriétés (velocity, pan, release, Mod X/Y, fine pitch, repeats), hauteur, longueur, couleur, slide, porta, muet. |
| [09-typing-piano-azerty.png](09-typing-piano-azerty.png) | Clavier de saisie actif en AZERTY : la lettre de chaque touche du Mac est affichée sur le clavier de gauche (W S X D C… pour do4, A é Z… pour do5). Quand deux touches jouent la même note, les deux sont affichées (« A; »). |
| [10-scale-mpe-finepitch.png](10-scale-mpe-finepitch.png) | Gamme de do majeur avec ombrage (lignes hors gamme plus sombres), sortie MPE, Event lane en Fine pitch. |

Style « chrome Temper » : fonds presque noirs, dégradés chromés, boutons et étiquettes inclinés à −14°, notes avec reflet chromé, molettes chromées avec anneau de valeur, aiguille et étiquette de valeur. Polices embarquées : Chakra Petch pour tous les textes, Pirata One pour les titres seulement (SIL OFL 1.1).

Interface 100 % originale (palette, icônes vectorielles, mise en page) : aucun élément graphique de FL Studio n'est repris.
