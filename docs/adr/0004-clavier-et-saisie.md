# ADR 0004 : clavier (QWERTY et AZERTY) et saisie

**Statut** : accepté (2026-12-08). Implémentation en M2.

## Décision
- Chaque action a deux modes de liaison possibles :
  - **par caractère** : la touche qui porte la lettre (outils, Ctrl/Cmd+lettre) ;
  - **par position physique** : clavier-piano, rangée de chiffres.
- Une couche native `platform/` fournit le code physique de la touche, Shift et Alt gauche/droite, et la disposition active :
  - macOS : `NSEvent.keyCode`, `modifierFlags` dépendants du périphérique, TIS/UCKeyTranslate ;
  - Windows : scan code, `GetKeyState(VK_L*/VK_R*)`, HKL/ToUnicodeEx.
- Choix de disposition : Auto, QWERTY, AZERTY, QWERTZ.
- Dans Live, un **mode de capture** (moniteur local NSEvent / hook clavier de thread Windows) reçoit les touches quand le plugin a le focus. Cmd+Q, Cmd+W et Cmd+S ne sont jamais capturés.

## Entrées attendues de M0
- `docs/research/live-keys.md` : quelles touches arrivent au plugin dans Live (relevé fait avec le journal des touches de l'éditeur M0).
- `docs/research/fl-azerty.md` : FL suit-il les lettres ou les positions en AZERTY ?
