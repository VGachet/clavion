# ADR 0005 : interface et thème

**Statut** : accepté (2026-12-08)

## Décision
- La disposition et l'ergonomie sont celles du piano roll FL : barre d'outils, clavier à gauche, règle, grille, Event Editor en bas avec séparateur, mini-aperçu.
- **Icônes, couleurs et presets sont originaux** et centralisés dans `ThemeTokens`. Aucune ressource de FL n'est extraite ni copiée.
- Composants JUCE dessinés à la main. La grille ne dessine que les notes visibles, grâce à un index par intervalle de temps. Objectif : 60 fps avec 20 000 notes. `OpenGLContext` seulement si les mesures l'exigent.
- Interface en anglais (termes FL : Draw, Paint, Slice…). Une traduction française est possible plus tard.
