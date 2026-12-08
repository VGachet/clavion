# ADR 0001 : modèle de données

**Statut** : accepté (2026-12-08)

## Contexte
Le plugin doit reproduire les propriétés de note de FL Studio, et ses outils (quantize, chop…) doivent donner les mêmes résultats que FL au tick près.

## Décision
- Temps en **ticks entiers** (`int64`), avec une résolution interne de **960 PPQ**, le maximum de FL. Pas de `double` dans le modèle.
- `Note` reprend les champs et plages de l'API de scripting FL : key 0..131, velocity, release, pan, modX, modY entre 0 et 1, fineTune de -120 à 120 (dixièmes de demi-ton), color 0..15, repeats 0..14, group, slide, porta, muted.
- `Pattern` garde ses notes triées par (start, key, id) dans un `std::vector`, sans limite fixe. Chaque note a un identifiant stable.
- Toute valeur entrante est assainie (`sanitized`).

## Conséquences
- Les fixtures FL (PPQ 96 à 960) se convertissent sans perte.
- Les touches 128 à 131 existent dans le modèle mais ne sont pas émises en MIDI.
- Les valeurs par défaut marquées `[?]` (velocity, release) seront mesurées dans FL.
