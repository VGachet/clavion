# ADR 0003 : sortie vers Ableton Live

**Statut** : accepté (2026-12-08)

## Décision
- Le plugin est un **instrument** (VST3/AU) avec sortie MIDI, posé sur sa propre piste MIDI. Les autres pistes reçoivent ses notes via **MIDI From → piste Clavion → Clavion**. Live n'accepte pas de plugin comme effet MIDI.
- Deux modes de rendu : **MIDI simple** (M0) et **MPE** (M4). CLAP et VST3 Note Expression sont écartés en v1, car Live ne les gère pas.
- Correspondance des propriétés : voir PLAN.md §5.4.

## À vérifier (docs/research/live-routing.md)
- Sortie MIDI depuis la version **AU** dans Live.
- Passage du MPE par le routage MIDI From.
