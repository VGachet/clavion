# Live : touches reçues par le plugin

But : savoir quels raccourcis FL arrivent jusqu'au plugin dans Live et lesquels Live intercepte (SPEC KBD-10 et KBD-11).

**Procédure**
1. Ouvrir Clavion dans Live, cliquer dans le cadre « Keyboard audit » (il devient vert).
2. Appuyer sur chaque touche ou combinaison de la liste.
3. Noter « oui » si elle s'affiche dans le journal, « non » si Live la prend, et ce que Live fait alors.
4. Refaire le test avec le **clavier MIDI d'ordinateur de Live** activé (touche M de Live), puis désactivé.

Colonnes : MQ = Mac QWERTY, MA = Mac AZERTY, WQ = Windows QWERTY, WA = Windows AZERTY.

| Raccourci FL | Action | MA | MQ | WA | WQ | Notes |
|---|---|---|---|---|---|---|
| P B N D T I C E Z Y | outils | | | | | |
| O / S | porta / slide | | | | | |
| F / Shift+F | propriété suivante | | | | | |
| G H J K | channels | | | | | |
| M | mode clavier | | | | | |
| Retour arrière | snap global | | | | | |
| Suppr | supprimer | | | | | |
| Page Up / Page Down | zoom | | | | | |
| Shift+1..6, Shift+0 | zooms, centrer | | | | | |
| Shift+Entrée | Event Editor | | | | | |
| Espace | lecture | | | | | Live le prend sûrement |
| Tab | | | | | | |
| Flèches, Shift+flèches | déplacer, transposer | | | | | |
| Cmd/Ctrl+↑/↓ | octave | | | | | |
| Cmd/Ctrl+Z / Y | annuler / rétablir | | | | | |
| Cmd/Ctrl+X C V A D B | édition | | | | | |
| Cmd/Ctrl+G U L Q | glue, chop, legato, quantize | | | | | |
| Cmd+Opt+Q | quick quantize (Mac) | | | | | |
| Cmd/Ctrl+M, Shift+Cmd/Ctrl+M | import / export MIDI | | | | | Cmd+M = réduire la fenêtre (macOS) |
| Cmd/Ctrl+T | clavier-piano | | | | | Cmd+T = nouvelle piste audio (Live) |
| Alt+Q U A S Y | dialogues | | | | | |
| Alt+C, Alt+M, Alt+Shift+M | couleur, muet | | | | | |
| Shift+G, Alt+G | groupe | | | | | |
| Shift+R M C O I D Q | sélection, discard, quantize | | | | | |
| Cmd/Ctrl+Ins / Suppr | insérer / supprimer de l'espace | | | | | |
| Alt+pavé num. 2..6 | octave clavier-piano | | | | | |
| lettres du clavier-piano | notes | | | | | |
